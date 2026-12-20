#include "EW/Frontier/EWCampaign.h"
#include "EWLevelLayout.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EW/Production/EWProductionRules.h"

namespace EW::Frontier
{
EEWResourceType FMatch::Currency(int32 I)
{
	static constexpr EEWResourceType Types[] = { EEWResourceType::Research, EEWResourceType::Miracle,
		EEWResourceType::Talisman, EEWResourceType::Relic };
	return I >= 0 && I < 4 ? Types[I] : EEWResourceType::Gold;
}

FString FMatch::SchoolName(int32 I)
{
	static const TCHAR* Names[] = {TEXT("마법"), TEXT("신앙"), TEXT("주술"), TEXT("고대")};
	return I >= 0 && I < 4 ? Names[I] : TEXT("미선택");
}

FString FMatch::ResourceName(int32 I)
{
	static const TCHAR* Names[] = {TEXT("연구"), TEXT("기적"), TEXT("부적"), TEXT("유물")};
	return I >= 0 && I < 4 ? Names[I] : TEXT("골드");
}

// EW: DP-FRONTIER
bool FMatch::Start(UEWRunStateSubsystem* Owner, const TArray<FVector2D>& Places,
	const TArray<FVector2D>& Sites, int32 Seed, ERules Rules, ELevelSource Source)
{
	if (!Owner) return false;
	const auto Layout=FLevelLayout::Build(Places,Sites,Seed,Source==ELevelSource::Generated);
	if (!Layout) return false;
	*this = FMatch();
	LevelSeed=Seed;
	Procedural=Source==ELevelSource::Generated;
	Mode=Rules;
	Run = Owner;
	Owner->ResetRunState();
	Owner->InitializeGold(150);
	Random.Initialize(Seed);
	City.Found(Layout->Cities);
	if (FrontEnabled()) Battlefront.Initialize(Towns()[0]);
	Land.Initialize(Layout->Cities.Num());
	Exploration.SeedSites(Layout->Camps,Random,Procedural ? TOptional<FVector2D>(Layout->Cities[0]) : TOptional<FVector2D>());
	Champion.Spawn(FGlobe::Canonical(Layout->Cities[0]+FVector2D(HeroOffset*FieldScale(),0)));
	if (Legions()) Champion.Prepare();
	Exploration.Explore(*this);
	Land.Connect(*this);
	Invasion.PlanWave(*this);
	return true;
}

int32 FMatch::Owned() const
{
	int32 N = 0;
	for (const auto& C : Towns()) N += C.Friendly;
	return N;
}

int32 FMatch::Stock(int32 Kind) const { return Run->GetResourceAmount(Currency(Kind)); }

int32 FMatch::Wave() const { return Run->GetCurrentWaveIndex(); }

float FMatch::UntilWave() const { return Run->GetWaveTimeRemaining(); }

int32 FMatch::Incoming() const { return 8 + 4 * Wave() - Disrupted(); }

int32 FMatch::Income() const { return 6 + Owned() * 2 + (Region(0) ? 4 : 0); }

bool FMatch::Region(int32 Side) const
{
	const int32 I = Side == 0 ? 0 : 3;
	return Towns()[I].Friendly && Towns()[I+1].Friendly && Towns()[I+2].Friendly;
}

int32 FMatch::Schools() const
{
	TSet<int32> Active;
	for (const auto& C : Towns()) if (C.Friendly && C.School >= 0) Active.Add(C.School);
	return Active.Num();
}

int32 FMatch::Defense(int32 Town) const
{
	const auto& C = Towns()[Town];
	const bool Nearby = !Legions() && FGlobe::Distance(C.At, Leader().At) < 620*RoadScale && Leader().Recovery <= 0 && Leader().Fighting < 0;
	return (C.Friendly ? C.Armor : 0) + C.Fort * 3 + (C.School == 1 ? 3 : 0) + (C.Friendly && Nearby ? Leader().Power()/2 : 0);
}

float FMatch::RecruitsPerSecond(int32 Town) const
{
	return Towns()[Town].RecruitRate(Legions());
}

float FCity::RecruitRate(bool Legion) const
{
	// One basic recruit every five world seconds before city and doctrine bonuses.
	const float Base = Legion ? 5.f*BasePeriod : BasePeriod;
	const float Period = Production::Cooldown(Base, Population, .42f) * (School == 2 ? .70f : 1.f);
	return (School==3 ? 2.f : 1.f)/Period;
}

int32 FMatch::Price(EOrder Action) const
{
	const auto& C = Towns()[Selected];
	switch (Action)
	{
	case EOrder::Grow: return 30 + 20*C.Population;
	case EOrder::Wall: return 35 + 25*C.Fort;
	case EOrder::Train: return 25;
	case EOrder::Watch: return 50;
	case EOrder::School: return 30;
	default: return 0;
	}
}

bool FMatch::Tell(FString Text, bool Failed)
{
	Message = MoveTemp(Text);
	bError = Failed;
	++Event;
	return !Failed;
}

bool FMatch::Spend(EOrder Action,int32 School)
{
	if (!Towns()[Selected].Friendly) return Tell(TEXT("아군 도시에서만 가능합니다"),true);
	return SpendGold(Price(Action),Action==EOrder::School ? School : -1);
}

bool FMatch::SpendGold(int32 Amount,int32 School)
{
	FEWResourceCost Gold;
	Gold.Amount=Amount;
	TArray<FEWResourceCost> Costs{Gold};
	if (School>=0)
	{
		FEWResourceCost Token;
		Token.ResourceType = Currency(School);
		Token.Amount = 1;
		if (!Stock(School)) return Tell(FString::Printf(TEXT("영웅으로 탐험해 %s 자원을 찾으세요"), *ResourceName(School)), true);
		Costs.Add(Token);
	}
	if (!Run->TrySpendResources(Costs)) return Tell(TEXT("공유 골드가 부족합니다"), true);
	return true;
}

// EW: DP-CONTINUOUS
void FMatch::Step(float Seconds)
{
	Elapsed += Seconds;
	if (FrontEnabled()) State=Battlefront.Step(Seconds,Towns());
	if (Production::Advance(IncomeTime,Seconds,5)>0) Run->AddResource(EEWResourceType::Gold,Income());
}
}
