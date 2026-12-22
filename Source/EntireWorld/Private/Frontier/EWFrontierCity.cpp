#include "EW/Frontier/EWRealmAtlas.h"
#include "EW/Frontier/EWRealmLineage.h"
#include "EWFrontierCombatRules.h"
#include "EW/Production/EWProductionRules.h"

namespace EW::Frontier
{
// EW: DP-UNIT-TIER
const FUnitDefinition& FCity::Unit(int32 Tier) const
{
	check(Tier>=1 && Tier<=Tiers);
	if (Atlas::HasArt(Family)) return Atlas::Line(Family).Grades[Tier-1];
	// Rows follow the city order. Each column holds HP, attack, range and milliseconds per strike.
	static const FUnitDefinition Units[][Tiers]={
		{
			{TEXT("민병대"),{22,3,82,1000}},
			{TEXT("경비병"),{40,5,86,980}},
			{TEXT("근위대"),{62,8,90,940}},
			{TEXT("왕실 기사"),{88,11,96,900}},
			{TEXT("태양 성기사"),{120,15,108,850}}
		},{
			{TEXT("견습 마법사"),{22,4,315,1000}},
			{TEXT("달빛 술사"),{32,7,333,980}},
			{TEXT("마도사"),{46,11,355,950}},
			{TEXT("월광 현자"),{61,16,380,930}},
			{TEXT("만월 대마법사"),{80,22,410,900}}
		},{
			{TEXT("채석공"),{28,3,82,1000}},
			{TEXT("바위 파수꾼"),{54,5,84,1000}},
			{TEXT("석갑병"),{86,7,88,990}},
			{TEXT("수정 수호자"),{124,10,93,970}},
			{TEXT("산맥의 방패"),{170,13,100,950}}
		},{
			{TEXT("기마 정찰병"),{22,3,82,667}},
			{TEXT("기마 창병"),{36,5,100,650}},
			{TEXT("적창 기사"),{53,7,115,620}},
			{TEXT("홍련 무장"),{73,10,130,590}},
			{TEXT("용창 대장군"),{96,13,145,560}}
		},{
			{TEXT("별 관측자"),{22,3,315,1000}},
			{TEXT("점성술사"),{34,5,350,900}},
			{TEXT("별빛 예언자"),{48,8,385,830}},
			{TEXT("천문 사제"),{65,11,425,760}},
			{TEXT("은하의 사도"),{86,15,470,680}}
		},{
			{TEXT("대장장이"),{22,6,82,1333}},
			{TEXT("철퇴병"),{47,11,86,1300}},
			{TEXT("청동 투사"),{70,17,92,1260}},
			{TEXT("화염 거신병"),{98,24,100,1220}},
			{TEXT("용광로 거신"),{132,33,112,1180}}
		},{
			{TEXT("검은 검사"),{26,4,88,950}},
			{TEXT("그림자 검객"),{46,7,92,910}},
			{TEXT("심연 기사"),{72,10,100,870}},
			{TEXT("흑염 기사"),{102,14,108,820}},
			{TEXT("심연의 군주"),{138,19,120,780}}
		}
	};
	static_assert(UE_ARRAY_COUNT(Units)==Families);
	check(Family>=0 && Family<Families && Tier>=1 && Tier<=Tiers);
	return Units[Family][Tier-1];
}

FUnitProfile FCity::Profile(int32 Tier,int32 Doctrine,int32 Rank) const
{
	auto Result=Unit(Tier).Base;
	Result.Health+=6*(Rank-1)+(Doctrine==1 ? 8 : 0);
	Result.Attack+=2*(Rank-1)+(Doctrine==0 ? 2 : 0);
	if (Doctrine==2) Result.ScaleInterval(75);
	return Result;
}

FUnitProfile FCity::RealmProfile(int32 Tier,int32 Branch) const
{
	const int Path=Lineage::Bound(Tier,Lineage::Valid(Branch) ? Branch : School);
	auto Result=Profile(Tier,Path,1);
	Result.School=Path;
	Result.Family=Family;
	if (Path==3) Result.Range+=40;
	if (Atlas::HasArt(Family)) Result.Skill=Atlas::Line(Family).Skill;
	switch (Family)
	{
	case 0: Result.Skill=ECitySkill::Hold; break;
	case 1:
		Result.Skill=ECitySkill::Moonfall;
		Result.IntervalMs=Result.IntervalMs*13/2;
		break;
	case 2: Result.Skill=ECitySkill::Crush; break;
	case 3: Result.Skill=ECitySkill::Flank; break;
	case 4: Result.Skill=ECitySkill::Echo; break;
	case 5: Result.Skill=ECitySkill::Rekindle; break;
	case 6: Result.Skill=ECitySkill::Sway; break;
	}
	return Result;
}

const TCHAR* FUnitProfile::Specialty() const
{
	switch (Skill)
	{
	case ECitySkill::Hold: return TEXT("전열 사수  ·  인접 아군 대신 근접 공격을 받음");
	case ECitySkill::Moonfall: return TEXT("달빛 낙하  ·  주문이 완성되면 원 안의 적을 함께 공격");
	case ECitySkill::Crush: return TEXT("분쇄  ·  상대 부대가 클수록 강한 일격");
	case ECitySkill::Flank: return Empowered ? TEXT("측면 돌파  ·  빈 측면으로 돌아 첫 표적을 2초 지연") : TEXT("측면 돌파  ·  빈 측면으로 돌아 첫 표적을 1초 지연");
	case ECitySkill::Echo: return Empowered ? TEXT("별의 잔광  ·  2초 뒤 같은 곳에 75%로 한 번 더") : TEXT("별의 잔광  ·  2초 뒤 같은 곳에 50%로 한 번 더");
	case ECitySkill::Rekindle: return Empowered ? TEXT("불씨  ·  전멸한 아군의 30%가 2초 뒤 복귀") : TEXT("불씨  ·  전멸한 아군의 30%가 3초 뒤 복귀");
	case ECitySkill::Sway: return Empowered ? TEXT("시선  ·  1.5초 뒤 적이 제 편을 한 번 공격") : TEXT("시선  ·  2초 뒤 적이 제 편을 한 번 공격");
	default: return Atlas::Specialty(Skill);
	}
}

void FCityState::Found(const TArray<FVector2D>& Places)
{
	static constexpr int32 Guard[] = {15, 5, 6, 13, 12, 14, 24};
	for (int32 I = 0; I < Places.Num(); ++I)
	{
		auto& Town = Cities.AddDefaulted_GetRef();
		Town.At = Places[I];
		Town.Name = Atlas::Origin(I).Name;
		Town.Family=I;
		Town.Role = Atlas::Origin(I).Role;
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
