#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
const FWonderDefinition& FRealm::WonderInfo(EWonder Kind)
{
	using P=EProvince;
	static constexpr FWonderDefinition Table[]={
		{P::March,TEXT("금빛뿔 샘"),TEXT("나뭇잎을 밟는 발소리에는 사슴이 고개를 들지 않는다."),
			TEXT("이동력 회복 · 매일 이동력 +1"),0,1},
		{P::Peaks,TEXT("거인의 빗장"),TEXT("돌문 너머로 두 성의 종소리가 한꺼번에 들린다."),
			TEXT("두 성을 잇는 고갯길 개방"),70,2},
		{P::Ocean,TEXT("고래뼈 항구"),TEXT("물결이 뒤집히기 전, 배를 띄우거나 선창의 금을 건져야 한다."),
			TEXT("건너편으로 항해 또는 보물 인양"),135,2},
		{P::Foundry,TEXT("검은알 둥지"),TEXT("용이 알을 품고 있다. 바깥 둥지의 재만 걷어도 금빛이 비친다."),
			TEXT("용의 심장 · 근접 공격 +2"),260,4},
		{P::Night,TEXT("초승달 관측소"),TEXT("두 별바위와 관측소에 빛을 모으면 안개 너머의 길을 읽을 수 있다."),
			TEXT("시야 +1,050 · 모든 원정지 발견"),0,3},
		{P::Crown,TEXT("묻힌 왕관"),TEXT("세 성의 주인을 알아본 근위대는 검을 거두고 보물고를 연다."),
			TEXT("왕의 군기 · 지휘 한도 +4명"),180,3},
		{P::Grove,TEXT("해질녘 등불길"),TEXT("이 등불은 아침 이슬을 맞으면 꺼진다. 해가 지기 전에 건너편 잎문에 불을 옮겨라."),
			TEXT("숲의 등불 · 숲 이동 비용 1.4 → 1"),0,3}
	};
	static_assert(UE_ARRAY_COUNT(Table)==int(EWonder::None));
	check(Kind<EWonder::None);
	return Table[int(Kind)];
}

FRealmArmy FRealm::WonderGuard(EWonder Kind,int Chamber) const
{
	FRealmArmy Guard;
	auto Add=[&](int Family,int Tier,int Count,ECompany Unit=ECompany::Regular)
	{
		const int Slot=Provinces.Origins.IndexOfByKey(Family);
		check(Slot>=0);
		Guard.Put(Guard.Groups(),NativeStack(Slot,Tier,Count,Unit));
	};
	switch (Kind)
	{
	case EWonder::Hart:
		Add(0,1,4,ECompany::BriarBoar);
		Add(0,1,3,ECompany::MistStag);
		break;
	case EWonder::Gate:
		Add(0,3,5,ECompany::QuartzGolem);
		Add(7,3,5);
		Add(9,4,3);
		break;
	case EWonder::Nest:
		if (Chamber==1)
		{
			Add(13,3,5);
			Add(14,3,4);
			Add(15,3,4);
		}
		else
		{
			Add(15,5,5);
			Add(14,4,5);
			Add(13,4,4);
			Add(0,3,3,ECompany::StormHawk);
		}
		break;
	case EWonder::Crown:
		Add(3,4,5);
		Add(4,4,5);
		Add(6,4,4);
		Add(0,3,4,ECompany::Vowguard);
		break;
	default: break;
	}
	return Guard;
}

int FRealm::ProvinceWonder(EProvince Area) const
{
	if (Area==EProvince::Grove && Sites.IsValidIndex(LanternGoal)) return LanternGoal;
	int First=INDEX_NONE;
	for (int I=0;I<Sites.Num();++I)
	{
		const auto& S=Sites[I];
		if (!S.ExpeditionSite() || WonderInfo(S.Wonder).Province!=Area) continue;
		if (!S.Stone) First=I;
		if (!S.Taken && Territory.Known(S.At)) return I;
	}
	return First;
}

void FRealm::HintWonder(EProvince Area)
{
	const int Id=ProvinceWonder(Area);
	if (Id!=INDEX_NONE) Territory.Reveal(Sites[Id].At,720);
}

int FRealm::LitStars() const
{
	int N=0;
	for (const auto& S:Sites) N+=int(S.Wonder==EWonder::Observatory && S.Taken);
	return N;
}

bool FRealm::CanParley(int Hero,int Site) const
{
	if (!HasHero(Hero) || !Sites.IsValidIndex(Site)) return false;
	const auto& S=Sites[Site];
	if (S.Taken || S.Reopens>Round) return false;
	const auto& H=Leaders[Hero];
	if (S.Wonder==EWonder::Crown) return Held(EProvince::Crown)==KeepsPerProvince;
	if (S.Wonder!=EWonder::Hart) return false;
	if (Terrain.Ground(H.At)==ERealmGround::Forest) return true;
	for (const auto& U:H.Army.Stacks) if (U.Count && U.Company==ECompany::MistStag) return true;
	return false;
}

FString FRealm::WonderGoal(const FRealmSite& S) const
{
	if (S.Wonder==EWonder::Lantern && !S.Taken)
	{
		if (LanternGoal==INDEX_NONE) return TEXT("한 영웅이 오늘 안에 두 잎문을 이으면 숲의 등불 획득");
		return Leaders[LanternHero].Name+TEXT("   ·   오늘 안에 ")+Sites[LanternGoal].Name+TEXT("에 등불 전달");
	}
	if (S.Wonder==EWonder::Observatory)
		return FString::Printf(TEXT("별빛 %d / 3   ·   %s"),LitStars(),WonderInfo(S.Wonder).Prize);
	if (S.Taken) return S.Benefit;
	if (S.Reopens>Round) return FString::Printf(TEXT("%d일 뒤 수호대 재도전"),S.Reopens-Round);
	switch (S.Wonder)
	{
	case EWonder::Hart: return TEXT("숲에서 접근하거나 안개사슴과 동행하면 교전 생략");
	case EWonder::Gate: return Cities[S.Ends.X].Name+TEXT(" ↔ ")+Cities[S.Ends.Y].Name+TEXT(" 고갯길");
	case EWonder::Ark: return Cities[EstateRegion(S.Landing)].Name+TEXT(" 쪽으로 항해하거나 금 인양");
	case EWonder::Nest: return FString::Printf(TEXT("바깥 둥지 %d골드 · 안쪽 둥지 %d골드와 용의 심장"),NestPurse,WonderInfo(S.Wonder).Gold);
	case EWonder::Crown: return TEXT("옛 왕도를 통일하면 수호대가 길을 연다");
	default: return {};
	}
}

bool FRealm::ChooseWonder(int Hero,int Site,int Option)
{
	if (Phase!=ERoundStage::Manage || Transition.Active() || !HasHero(Hero) || !Sites.IsValidIndex(Site) ||
		EncounterHero!=Hero || EncounterSite!=Site || Option<0 || Option>1) return false;
	const auto& S=Sites[Site];
	if (!S.ExpeditionSite() || S.Taken || S.Reopens>Round || FRealmGlobe::Distance(Leaders[Hero].At,S.At)>490.01) return false;
	if (S.Wonder==EWonder::Lantern)
	{
		if (Option || !Sites.IsValidIndex(S.Twin) || Sites[S.Twin].Taken) return false;
		if (LanternGoal==INDEX_NONE)
		{
			LanternHero=Hero;
			LanternGoal=S.Twin;
			Territory.Reveal(Sites[LanternGoal].At,920);
			Notify(WonderGoal(S));
			EncounterHero=EncounterSite=INDEX_NONE;
			return true;
		}
		if (LanternHero!=Hero || LanternGoal!=Site) return false;
	}
	else if (S.Wonder!=EWonder::Ark && (Option || (S.Wonder!=EWonder::Observatory && !CanParley(Hero,Site)))) return false;
	ClaimWonder(Hero,Site,Option==1);
	EncounterHero=EncounterSite=INDEX_NONE;
	return true;
}

// EW: DP-REALM
void FRealm::ClaimWonder(int Hero,int Site,bool Alternate)
{
	auto& S=Sites[Site];
	if (S.Taken) return;
	S.Taken=true;
	S.Guards=0;
	S.Guardians={};
	auto& H=Leaders[Hero];
	const auto& Def=WonderInfo(S.Wonder);
	int Gold=Def.Gold,XP=Def.Experience;
	S.Benefit=Def.Prize;
	auto Grant=[&](){ H.Gifts|=1u<<int(S.Wonder); };
	switch (S.Wonder)
	{
	case EWonder::Hart:
		Grant();
		H.RefreshMovement();
		break;
	case EWonder::Gate:
		Unbar(S);
		S.Benefit=Cities[S.Ends.X].Name+TEXT(" ↔ ")+Cities[S.Ends.Y].Name+TEXT(" 개통");
		break;
	case EWonder::Ark:
		S.Sailed=Alternate;
		if (Alternate)
		{
			Gold=0;
			H.At=S.Landing;
			H.Move(H.At,0);
			H.RecoverSteps(3);
			RevealField();
			S.Benefit=TEXT("항해 완료 · 이동력 3 회복");
		}
		else S.Benefit=TEXT("보물선 인양");
		break;
	case EWonder::Nest:
		if (S.Chamber==1)
		{
			Gold=NestPurse;
			XP=2;
			S.Benefit=TEXT("바깥 둥지 회수");
		}
		else Grant();
		break;
	case EWonder::Observatory:
	{
		const int N=LitStars();
		S.StarOrder=N;
		for (const auto& Other:Sites)
			if (Other.ExpeditionSite() && (N==3 || Other.Wonder==S.Wonder)) Territory.Reveal(Other.At,720);
		if (N<3)
		{
			XP=1;
			S.Benefit=FString::Printf(TEXT("별빛 %d / 3 · 다음 위치 발견"),N);
		}
		else { Grant(); RevealField(); }
		break;
	}
	case EWonder::Lantern:
		Grant();
		Sites[S.Twin].Taken=true;
		Sites[S.Twin].Benefit=S.Benefit;
		LanternHero=LanternGoal=INDEX_NONE;
		break;
	case EWonder::Crown: Grant(); break;
	default: checkNoEntry();
	}
	Wealth+=Gold;
	if (Gold) S.Benefit+=FString::Printf(TEXT(" · %d골드"),Gold);
	Award(Hero,Site,WonderIcon+int(S.Wonder),XP,S.Benefit);
}

void FRealm::SettleWonder(const FDefense& Fight)
{
	auto& S=Sites[Fight.Site];
	if (!Fight.Won)
	{
		// Keep the failed chamber and spoils visible until the player
		// closes the report. Re-entry always starts with the outer guard.
		S.Reopens=Round+DaysPerWeek-(Round-1)%DaysPerWeek;
		return;
	}
	S.Guardians={};
	S.Guards=0;
	if (!S.HasDepth()) ClaimWonder(Fight.Leader,Fight.Site);
}
}
