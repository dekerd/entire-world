#include "EW/Frontier/EWCampaign.h"
#include "EWFrontierCombatRules.h"
#include "EW/Production/EWProductionRules.h"

namespace EW::Frontier
{
FUnitProfile FCity::Profile(int32 Tier,int32 Doctrine,int32 Rank) const
{
	return {18+Armor*3+Tier*4+6*(Rank-1)+(Doctrine==1 ? 8 : 0),
		2+Tier+Assault+2*(Rank-1)+(Doctrine==0 ? 2 : 0),Range,
		(480.f/Speed)*(Doctrine==2 ? .75f : 1.f)};
}

void FCityState::Found(const TArray<FVector2D>& Places)
{
	static const TCHAR* Titles[] = {TEXT("브랜포드"),TEXT("달샘"),TEXT("돌마루"),TEXT("왕의 관문"),TEXT("별의 첨탑"),TEXT("잿빛 성소"),TEXT("심연의 눈")};
	static const TCHAR* Units[] = {TEXT("근위대"),TEXT("마도사"),TEXT("돌 수호자"),TEXT("창기병"),TEXT("별술사"),TEXT("거신병"),TEXT("심연 기사")};
	static const TCHAR* Roles[]={TEXT("근접 보병"),TEXT("원거리 화력"),TEXT("중장 보병"),TEXT("기동 돌격"),
		TEXT("원거리 지원"),TEXT("근접 강타"),TEXT("근접 기사")};
	static constexpr int32 Guard[] = {15, 5, 6, 13, 12, 14, 24};
	for (int32 I = 0; I < Places.Num(); ++I)
	{
		auto& Town = Cities.AddDefaulted_GetRef();
		Town.At = Places[I];
		Town.Name = Titles[I];
		Town.Unit = Units[I];
		Town.Role = Roles[I];
		if (I==1 || I==4) Town.Range=315;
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

// EW: DP-HUD-UNIT
bool FCityState::ImproveUnit(FMatch& Game,int32 Origin)
{
	if (!Game.Legions() || !Cities.IsValidIndex(Origin) || !Cities[Origin].Friendly) return false;
	auto& C=Cities[Origin];
	if (!C.UpgradeCost() || !Game.SpendGold(C.UpgradeCost())) return false;
	++C.UnitRank;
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

void FCityState::Capture(const FColumn& G)
{
	auto& C = Cities[G.To];
	C.Friendly = G.Friendly;
	C.Guard = G.Troops;
	C.Wounds = G.Wounds;
	C.Production = C.Volley = C.RecruitCredit = 0;
	C.Besieged = false;
	C.Health = C.MaxHealth()/2;
	C.Repeat.Reset();
	// A supply order must not silently turn into an attack after the destination falls.
	if (!C.Friendly)
		for (auto& Other : Cities)
			if (Other.Repeat.IsSet() && Other.Repeat->Destination==G.To) Other.Repeat.Reset();
}

void FCityState::Receive(const FColumn& G)
{
	auto& C = Cities[G.To];
	C.Guard += G.Troops;
	CombatRules::Hurt(C.Guard,C.Wounds,G.Wounds);
}

void FCityState::Defend(int32 Town,int32 Damage,bool Besieged,float Seconds,TFunctionRef<void()> Counter)
{
	auto& C = Cities[Town];
	C.Besieged=Besieged;
	if (!Besieged || !C.Guard) C.Volley=0;
	else if (CombatRules::Strike(C.Volley,Seconds)) Counter();
	// One layer per volley. The castle is vulnerable only after the garrison falls.
	if (C.Guard) CombatRules::Hurt(C.Guard,C.Wounds,Damage);
	else C.Health = FMath::Max(0,C.Health-Damage);
}

void FCityState::AfterSiege(int32 Index,int32 Count,int32 HP)
{
	auto& C=Cities[Index];
	C.Guard=Count;
	C.Health=HP;
}

void FCityState::Muster(FMatch& Game,float Seconds)
{
	for (int32 I = 0; I < Cities.Num(); ++I)
	{
		auto& C = Cities[I];
		if (Game.Legions())
		{
			const int Cycles=Production::Advance(C.Production,Seconds,C.Friendly ? 1.f : 6.f);
			if (Cycles && C.Health<C.MaxHealth()) ++C.Health;
			if (!C.Friendly)
			{
				C.Population=FMath::Clamp(FMath::Max(C.Population,1+Game.Wave()/4),1,FMatch::MaxPop);
				if (Cycles && C.Guard<20+Game.Wave()*3)
					C.Guard+=C.Population;
			}
			else
			{
				// Keep fractional progress when a population or doctrine upgrade changes the rate.
				C.RecruitCredit+=Seconds*Game.RecruitsPerSecond(I);
				const int Completed=FMath::FloorToInt(C.RecruitCredit+1.e-5f);
				C.RecruitCredit=FMath::Max(0.f,C.RecruitCredit-Completed);
				C.Guard+=Completed;
			}
			continue;
		}
		if (!C.Friendly) continue;
		if (Production::Advance(C.Production,Seconds,1.f)>0) Recruit(Game,I);
	}
}
}
