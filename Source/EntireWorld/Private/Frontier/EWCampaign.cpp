#include "EW/Frontier/EWCampaign.h"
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
	const TArray<FVector2D>& Sites, int32 Seed)
{
	if (!Owner || Places.Num() != 7 || Sites.Num() < 4) return false;
	for (const auto& Points : {&Places,&Sites})
		for (auto Point : *Points)
			if (Point.ContainsNaN() || !Point.Equals(FGlobe::Canonical(Point),1.e-6)) return false;
	TSet<int32> Connected{0};
	for (int32 Pass=0; Pass<Places.Num(); ++Pass)
		for (int A=0; A<Places.Num(); ++A)
			for (int B=0; B<Places.Num(); ++B)
			{
				if (A==B) continue;
				const double Distance = FGlobe::Distance(Places[A],Places[B]);
				if (!FMath::IsFinite(Distance) || Distance<1) return false;
				if (Connected.Contains(A) && Distance<=Reach) Connected.Add(B);
			}
	if (Connected.Num()!=Places.Num()) return false;
	*this = FMatch();
	Run = Owner;
	Owner->ResetRunState();
	Owner->InitializeGold(150);
	Random.Initialize(Seed);
	City.Found(Places);
	Land.Initialize(Places.Num());
	Exploration.SeedSites(Sites,Random);
	Champion.Spawn(FGlobe::Canonical(Places[0]+FVector2D(HeroOffset,0)));
	Exploration.Explore(*this);
	Land.Connect(*this);
	Invasion.PlanWave(*this);
	return true;
}

void FCityState::Found(const TArray<FVector2D>& Places)
{
	static const TCHAR* Titles[] = {TEXT("여명성"),TEXT("달샘"),TEXT("돌마루"),TEXT("왕의 관문"),TEXT("별의 첨탑"),TEXT("잿빛 성소"),TEXT("심연의 눈")};
	static const TCHAR* Units[] = {TEXT("근위대"),TEXT("마도사"),TEXT("돌 수호자"),TEXT("창기병"),TEXT("별술사"),TEXT("거신병"),TEXT("심연 기사")};
	static constexpr int32 Guard[] = {15, 5, 6, 13, 12, 14, 24};
	for (int32 I = 0; I < Places.Num(); ++I)
	{
		auto& Town = Cities.AddDefaulted_GetRef();
		Town.At = Places[I];
		Town.Name = Titles[I];
		Town.Unit = Units[I];
		Town.Guard = Guard[I];
		switch (I)
		{
		case 0: Town.BasePeriod = .9f; Town.Trait = TEXT("빠른 모집"); break;
		case 1: Town.Assault = 1; Town.Trait = TEXT("공격 +1"); break;
		case 2: Town.Armor = 2; Town.Trait = TEXT("방어 +2"); break;
		case 3: Town.Speed = 720; Town.Trait = TEXT("행군 +50%"); break;
		case 4: Town.BasePeriod = .8f; Town.Trait = TEXT("빠른 모집"); break;
		case 5: Town.Assault = 3; Town.Speed = 360; Town.Trait = TEXT("공격 +3, 감속"); break;
		case 6: Town.Trait = TEXT("통일"); break;
		}
		Town.Friendly = I == 0;
	}
}

void FExplorationState::SeedSites(const TArray<FVector2D>& Sites,FRandomStream& Random)
{
	TArray<int32> Kinds;
	for (int32 I = 0; I < Sites.Num(); ++I) Kinds.Add(I % 4);
	for (int32 I = Kinds.Num()-1; I > 0; --I) Kinds.Swap(I, Random.RandRange(0, I));
	for (int32 I = 0; I < Sites.Num(); ++I)
	{
		const int32 Danger = Sites[I].X < -1000 ? 2 : Sites[I].X < 1000 ? 6 : 10;
		Spots.Add(FSite{Sites[I], Kinds[I], Danger});
	}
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

bool FMatch::Adjacent(int32 A, int32 B) const
{
	return Links().Contains(FIntPoint(A,B)) || Links().Contains(FIntPoint(B,A));
}

int32 FMatch::Defense(int32 Town) const
{
	const auto& C = Towns()[Town];
	const bool Nearby = FGlobe::Distance(C.At, Leader().At) < 620 && Leader().Recovery <= 0 && Leader().Fighting < 0;
	return (C.Friendly ? C.Armor : 0) + C.Fort * 3 + (C.School == 1 ? 3 : 0) + (C.Friendly && Nearby ? Leader().Power()/2 : 0);
}

float FMatch::RecruitsPerSecond(int32 Town) const
{
	const auto& C = Towns()[Town];
	const float Period = Production::Cooldown(C.BasePeriod, C.Population, .42f) * (C.School == 2 ? .70f : 1.f);
	return (C.School==3 ? 2.f : 1.f)/Period;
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
	FEWResourceCost Gold;
	Gold.Amount = Price(Action);
	TArray<FEWResourceCost> Costs{Gold};
	if (Action == EOrder::School)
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

// EW: DP-IDEOLOGY
bool FCityState::Upgrade(FMatch& Game,EOrder Action,int32 School)
{
	auto& C = Cities[Game.Chosen()];
	if ((Action == EOrder::Grow && C.Population >= FMatch::MaxPop) || (Action == EOrder::Wall && C.Fort >= FMatch::MaxWall))
		return Game.Tell(TEXT("최고 단계에 도달했습니다"), true);
	if (Action == EOrder::School && (School < 0 || School >= 4 || C.School >= 0))
		return Game.Tell(TEXT("도시의 사상은 한 번만 선택할 수 있습니다"),true);
	if (Action!=EOrder::Grow && Action!=EOrder::Wall && Action!=EOrder::School) return false;
	if (!Game.Spend(Action,School)) return false;
	if (Action==EOrder::Grow) ++C.Population;
	else if (Action==EOrder::Wall) { ++C.Fort; C.Health += FCity::WallHP; }
	else C.School = School;
	return true;
}

bool FHeroState::Recruit(FMatch& Game)
{
	if (Hero.Busy() || Hero.Retinue >= FMatch::MaxRetinue)
		return Game.Tell(TEXT("전투·회복 중이거나 직속대가 가득 찼습니다"),true);
	if (!Game.Spend(EOrder::Train)) return false;
	Hero.Retinue = FMath::Min(FMatch::MaxRetinue,Hero.Retinue+3);
	return true;
}

// EW: DP-DEPLOY
bool FMatch::CanRoute(int32 From,int32 To) const
{
	if (!Towns().IsValidIndex(From) || !Towns()[From].Friendly || !Towns().IsValidIndex(To) || From==To) return false;
	if (Map().Known(Towns()[To].At)) return Adjacent(From,To);
	// A march can scout a single leg through fog. It does not create a visible front.
	return FGlobe::Distance(Towns()[From].At,Towns()[To].At)<=Reach;
}

// EW: DP-DEPLOY
FTransfer FCityState::Reserve(int32 From,int32 To,int32 Count)
{
	auto& C = Cities[From];
	if (Count<1 || Count>C.Guard) return {From,To,0,0};
	C.Guard -= Count;
	// Wounded soldiers leave last. Splitting a garrison cannot heal them.
	return {From,To,Count,C.Guard ? 0 : std::exchange(C.Wounds,0)};
}

void FCityState::Restore(FTransfer Group)
{
	auto& C = Cities[Group.From];
	C.Guard += Group.Count;
	C.Wounds += Group.Wounds;
}

// EW: DP-FRONTIERREPEAT
bool FCityState::SetRepeat(const FMatch& Game,int32 To,int32 Count)
{
	if (Count<1 || !Game.CanRoute(Game.Chosen(),To)) return false;
	auto& Order = Cities[Game.Chosen()].Repeat;
	if (Order.IsSet() && Order->Destination==To && Order->Count==Count) return false;
	Order = FRepeatOrder{To,Count};
	return true;
}

// EW: DP-FRONTIERREPEAT
bool FCityState::ClearRepeat(int32 From)
{
	auto& Order = Cities[From].Repeat;
	if (!Order.IsSet()) return false;
	Order.Reset();
	return true;
}

// EW: DP-FRONTIERREPEAT
FTransfer FCityState::SendReady(const FMatch& Game,int32 From)
{
	auto& C = Cities[From];
	if (!C.Repeat.IsSet()) return {From,From,0,0};
	const auto Order = C.Repeat.GetValue();
	if (!Game.CanRoute(From,Order.Destination)) { C.Repeat.Reset(); return {From,From,0,0}; }
	// At most one batch per muster, even if a large garrison was already waiting.
	return Reserve(From,Order.Destination,Order.Count);
}

// EW: DP-FRONTIERREPEAT
void FCityState::Recruit(FMatch& Game,int32 From)
{
	auto& C = Cities[From];
	C.RecruitCredit += Game.RecruitsPerSecond(From);
	const int32 Count = FMath::FloorToInt(C.RecruitCredit);
	C.RecruitCredit -= Count;
	C.Guard += Count;
	const auto Group = SendReady(Game,From);
	if (Group.Count) Game.Army.Launch(Game,Group,true);
}
}
