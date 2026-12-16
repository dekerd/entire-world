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
	const TArray<FIntPoint>& Routes, const TArray<FVector2D>& Sites, int32 Seed)
{
	if (!Owner || Places.Num() != 7 || Sites.Num() < 4) return false;
	TSet<int32> Connected{0};
	for (int32 Pass = 0; Pass < Places.Num(); ++Pass)
	{
		for (auto Link : Routes)
		{
			if (!Places.IsValidIndex(Link.X) || !Places.IsValidIndex(Link.Y) || Link.X == Link.Y) return false;
			if (Connected.Contains(Link.X)) Connected.Add(Link.Y);
			if (Connected.Contains(Link.Y)) Connected.Add(Link.X);
		}
	}
	if (Connected.Num() != Places.Num()) return false;
	static const TCHAR* Titles[] = {TEXT("여명성"),TEXT("달샘"),TEXT("돌마루"),TEXT("왕의 관문"),TEXT("별의 첨탑"),TEXT("잿빛 성소"),TEXT("심연의 눈")};
	static const TCHAR* Units[] = {TEXT("근위대"),TEXT("마도사"),TEXT("돌 수호자"),TEXT("창기병"),TEXT("별술사"),TEXT("거신병"),TEXT("심연 기사")};
	static constexpr int32 Guard[] = {15, 5, 6, 13, 12, 14, 24};
	*this = FMatch();
	Run = Owner;
	Owner->ResetRunState();
	Owner->InitializeGold(150);
	Random.Initialize(Seed);
	Roads = Routes;
	for (int32 I = 0; I < Places.Num(); ++I)
	{
		auto& Town = Cities.AddDefaulted_GetRef();
		Town.At = Places[I];
		Town.Name = Titles[I];
		Town.Unit = Units[I];
		Town.Guard = Guard[I];
		switch (I)
		{
		case 0: Town.BasePeriod = 3.1f; Town.Trait = TEXT("빠른 모집"); break;
		case 1: Town.Assault = 1; Town.Trait = TEXT("공격 +1"); break;
		case 2: Town.Armor = 2; Town.Trait = TEXT("방어 +2"); break;
		case 3: Town.Speed = 720; Town.Trait = TEXT("행군 +50%"); break;
		case 4: Town.BasePeriod = 2.8f; Town.Trait = TEXT("빠른 모집"); break;
		case 5: Town.Assault = 3; Town.Speed = 360; Town.Trait = TEXT("공격 +3, 감속"); break;
		case 6: Town.Trait = TEXT("통일"); break;
		}
		Town.Friendly = I == 0;
	}
	TArray<int32> Kinds;
	for (int32 I = 0; I < Sites.Num(); ++I) Kinds.Add(I % 4);
	for (int32 I = Kinds.Num()-1; I > 0; --I) Kinds.Swap(I, Random.RandRange(0, I));
	for (int32 I = 0; I < Sites.Num(); ++I)
	{
		const int32 Danger = Sites[I].X < -1000 ? 2 : Sites[I].X < 1000 ? 6 : 10;
		Spots.Add(FSite{Sites[I], Kinds[I], Danger});
	}
	Hero.At = Hero.Goal = Places[0] + FVector2D(720, 0);
	PlanWave();
	return Tell(TEXT("출정할 거점을 선택하세요"));
}

int32 FMatch::Owned() const
{
	int32 N = 0;
	for (const auto& C : Cities) N += C.Friendly;
	return N;
}

int32 FMatch::Stock(int32 Kind) const { return Run->GetResourceAmount(Currency(Kind)); }
int32 FMatch::Wave() const { return Run->GetCurrentWaveIndex(); }
float FMatch::UntilWave() const { return Run->GetWaveTimeRemaining(); }
int32 FMatch::Incoming() const { return 8 + 4 * Wave() + 2 * (Owned() - 1); }
int32 FMatch::Income() const { return 6 + Owned() * 2 + (Region(0) ? 4 : 0); }
bool FMatch::Region(int32 Side) const
{
	const int32 I = Side == 0 ? 0 : 3;
	return Cities[I].Friendly && Cities[I+1].Friendly && Cities[I+2].Friendly;
}

int32 FMatch::Schools() const
{
	TSet<int32> Active;
	for (const auto& C : Cities) if (C.Friendly && C.School >= 0) Active.Add(C.School);
	return Active.Num();
}

bool FMatch::Adjacent(int32 A, int32 B) const
{
	return Roads.Contains(FIntPoint(A,B)) || Roads.Contains(FIntPoint(B,A));
}

int32 FMatch::Defense(int32 Town) const
{
	const auto& C = Cities[Town];
	const bool Nearby = FVector2D::Distance(C.At, Hero.At) < 620 && Hero.Recovery <= 0 && Hero.Fighting < 0;
	return (C.Friendly ? C.Armor : 0) + C.Fort * 3 + (C.School == 1 ? 3 : 0) + (C.Friendly && Nearby ? Hero.Power()/2 : 0);
}

float FMatch::Period(int32 Town) const
{
	const auto& C = Cities[Town];
	return Production::Cooldown(C.BasePeriod, C.Population, .42f) * (C.School == 2 ? .70f : 1.f);
}

int32 FMatch::Price(EOrder Action) const
{
	const auto& C = Cities[Selected];
	switch (Action)
	{
	case EOrder::Grow: return 30 + 20*C.Population;
	case EOrder::Wall: return 35 + 25*C.Fort;
	case EOrder::Train: return 25;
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

// EW: DP-IDEOLOGY
bool FMatch::Buy(EOrder Action, int32 School)
{
	auto& C = Cities[Selected];
	if (!C.Friendly) return Tell(TEXT("아군 도시에서만 가능합니다"), true);
	if ((Action == EOrder::Grow && C.Population >= MaxPop) || (Action == EOrder::Wall && C.Fort >= MaxWall))
		return Tell(TEXT("최고 단계에 도달했습니다"), true);
	if (Action == EOrder::Train && (Hero.Recovery > 0 || Hero.Fighting >= 0 || Hero.Retinue >= MaxRetinue))
		return Tell(TEXT("전투·회복 중이거나 직속대가 가득 찼습니다"), true);
	FEWResourceCost Gold;
	Gold.Amount = Price(Action);
	TArray<FEWResourceCost> Costs{Gold};
	if (Action == EOrder::School)
	{
		if (School < 0 || School >= 4 || C.School >= 0) return Tell(TEXT("도시의 사상은 한 번만 선택할 수 있습니다"),true);
		FEWResourceCost Token;
		Token.ResourceType = Currency(School);
		Token.Amount = 1;
		if (!Stock(School)) return Tell(FString::Printf(TEXT("영웅으로 탐험해 %s 자원을 찾으세요"), *ResourceName(School)), true);
		Costs.Add(Token);
	}
	if (!Run->TrySpendResources(Costs)) return Tell(TEXT("공유 골드가 부족합니다"), true);
	switch (Action)
	{
	case EOrder::Grow: ++C.Population; return Tell(C.Name + TEXT("  ·  인구 증가, 생산 가속"));
	case EOrder::Wall: ++C.Fort; return Tell(C.Name + TEXT("  ·  방어력 +3"));
	case EOrder::Train: Hero.Retinue = FMath::Min(MaxRetinue, Hero.Retinue+3); return Tell(TEXT("직속대 충원 완료"));
	case EOrder::School: C.School = School; return Tell(C.Name + TEXT("  ·  ") + SchoolName(School) + TEXT(" 채택"));
	default: return false;
	}
}

// EW: DP-AUTODEPLOY
bool FMatch::Order(EOrder Action, int32 Index, FVector2D Point)
{
	if (!Run.IsValid() || State == EPhase::Won || State == EPhase::Lost) return false;
	if (Action == EOrder::Pace)
	{
		if (Index < 0 || Index > 2) return false;
		if (Index > 0) Rate = Index;
		State = Index ? EPhase::Playing : EPhase::Paused;
		return true;
	}
	if (Action == EOrder::Pick)
	{
		if (!Cities.IsValidIndex(Index) || !Cities[Index].Friendly) return false;
		Selected = Index;
		return true;
	}
	if (State == EPhase::Paused) return Tell(TEXT("일시정지를 해제하세요"), true);
	auto& C = Cities[Selected];
	if (Action == EOrder::Travel)
	{
		if (Hero.Fighting >= 0 || Hero.Recovery > 0 || Point.ContainsNaN()) return Tell(TEXT("영웅이 전투 또는 회복 중입니다"), true);
		Hero.Goal = FVector2D(FMath::Clamp(Point.X,-5400.,5400.), FMath::Clamp(Point.Y,-2500.,2500.));
	}
	else if (Action == EOrder::Dispatch)
	{
		if (!C.Friendly || !Cities.IsValidIndex(Index) || !Adjacent(Selected,Index))
			return Tell(TEXT("선택한 도시와 길이 연결된 거점만 지정하세요"),true);
		for (int32 Next=Index; Next>=0; Next=Cities[Next].Route)
			if (Next==Selected) return Tell(TEXT("병력이 순환합니다. 상대 도시를 먼저 주둔으로 바꾸세요"),true);
		C.Route = Index;
		const int32 Send = FMath::Max(C.Guard - 2, 0);
		if (Send) { C.Guard -= Send; Launch(Selected,Index,Send,true); }
		Tell(C.Name + TEXT("  →  ") + Cities[Index].Name + TEXT("  ·  자동 출정"));
	}
	else if (Action == EOrder::Hold) { C.Route = -1; Tell(C.Name + TEXT("  ·  새 병력 주둔")); }
	else if (Action == EOrder::Grow || Action == EOrder::Wall || Action == EOrder::Train || Action == EOrder::School)
	{
		if (!Buy(Action,Index)) return false;
	}
	else return false;
	State = EPhase::Playing;
	return true;
}
}
