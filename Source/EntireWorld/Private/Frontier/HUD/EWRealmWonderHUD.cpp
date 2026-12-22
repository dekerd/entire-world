#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EW/Frontier/EWRealmStories.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;

// The same guard cards are drawn before a first battle and before a deeper, optional one.
void AEWFrontierHUD::WonderPortrait(EWonder Kind,int Part,float X,float Y,float Size)
{
	if (Kind==EWonder::Lantern) RealmTile(LanternArt,Part,X,Y,Size,2,2);
	else if (Kind==EWonder::Observatory && Part) RealmTile(LanternArt,1+Part,X,Y,Size,2,2);
	else RealmTile(WonderArt,int(Kind),X,Y,Size,3,2);
}

void AEWFrontierHUD::WonderGuards(const FRealmArmy& Army,float X,float Y)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	int I=0;
	for (const auto& Unit:Army.Stacks)
	{
		if (!Unit.Count) continue;
		const float U=X+159.f*(I++-(Army.Groups()-1)*.5f);
		UnitCard(UnitArt(M.Cities[Unit.City].Family,Unit.Tier,Unit.Company),U,Y,132,Enemy);
		Label(U,Y+91,M.UnitName(Unit.City,Unit.Tier,Unit.Company),16,Paper,1);
		Label(U,Y+124,Num(Unit.Tier)+TEXT("단계    ")+Num(Unit.Count)+TEXT("명"),16,Enemy,1);
	}
}

void AEWFrontierHUD::RealmWonderVisit()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	using K=EWonder;
	const auto& M=Board->Realm.GetValue();
	const auto& S=M.Sites[M.EncounterSite];
	const auto& H=M.Leaders[M.EncounterHero];
	const auto& Info=M.WonderInfo(S.Wonder);
	const auto Title=Atlas::Domain(Info.Province).Name;
	const auto Pick=M.EncounterSite;
	const bool Quiet=M.CanParley(M.EncounterHero,Pick);
	Sheet(129,89,1342,718,Gold);
	Label(193,155,FString(Title)+TEXT("    /    원정지"),18,Gold);
	RealmButton(1354,129,61,49,TEXT("×"),A::Withdraw);
	Rect(185,201,1229,1,Rule);
	Rect(662,228,1,377,Rule);
	WonderPortrait(S.Wonder,S.Stone,415,375,287);
	Label(415,563,S.Name,30,Gold,1);
	RealmCopy(895,155,847,Stories::Site(M,Pick),18,Paper,1);
	RealmCopy(1039,252,698,Info.Tale,18,Paper,1);
	if (S.Guards)
	{
		WonderGuards(S.Guardians,1039,382);
		Label(1039,555,M.WonderGoal(S),18,Muted,1);
		Label(1039,593,FString(Info.Prize)+(Info.Gold && !S.HasDepth() ? TEXT("  ·  ")+GoldAmount(Info.Gold) : FString()),20,Gold,1);
	}
	else if (S.Wonder==K::Lantern)
	{
		const bool Carrying=M.LanternGoal==Pick && M.LanternHero==M.EncounterHero;
		const auto& To=Carrying ? S : M.Sites[S.Twin];
		WonderPortrait(K::Lantern,To.Stone,1039,378,157);
		Label(1039,489,To.Name,21,Ally,1);
		if (M.LanternGoal==INDEX_NONE)
		{
			const auto Route=M.RouteTo(M.EncounterHero,M.ExplorePoint(S.Twin,H.At));
			const bool Today=Route.Cost()<=H.Reach()+.0001;
			Label(1039,533,FString::Printf(TEXT("%s %.1f  /  남은 이동력 %.1f   ·   %s"),
				Route.Detour ? TEXT("우회") : TEXT("필요"),Route.Cost()/FCommander::StepDistance,
				H.Reach()/FCommander::StepDistance,Today ? TEXT("오늘 도착 가능") : TEXT("이동력 회복 필요")),18,Today ? Ally : Enemy,1);
		}
		else Label(1039,533,Carrying ? FString(TEXT("등불이 살아 있습니다")) : M.WonderGoal(S),18,Ally,1);
		Label(1039,583,Info.Prize,20,Gold,1);
	}
	else if (S.Wonder==K::Ark)
	{
		RealmTile(BelfryArt,3,858,395,145,2,2);
		Label(858,514,TEXT("선창 인양"),22,Gold,1);
		Label(858,558,GoldAmount(Info.Gold),20,Paper,1);
		AtlasDiscovery(EDiscovery::Ferry,1195,395,144);
		Label(1195,514,M.Cities[M.EstateRegion(S.Landing)].Name+TEXT(" 방면"),22,Ally,1);
		Label(1195,558,TEXT("건너편 상륙 · 이동력 3 회복"),18,Paper,1);
		Label(1039,604,TEXT("어느 쪽을 택해도 이 배는 다시 쓸 수 없습니다"),16,Muted,1);
	}
	else
	{
		for (int I=0;I<3;++I)
		{
			const float X=884+155*I;
			if (I) Line(X-155,389,X,389,Rule,3);
			Gem(X,389,25,Rule);
			Gem(X,389,19,I<M.LitStars() ? Gold : I==M.LitStars() ? Ally : Well);
		}
		Label(1039,473,TEXT("순서는 자유입니다. 마지막 빛을 켠 영웅이 시야를 얻습니다."),18,Paper,1);
		Label(1039,540,M.WonderGoal(S),21,Gold,1);
	}
	Rect(185,640,1229,1,Rule);
	CommanderPortrait(M.EncounterHero,240,713,38,Ally);
	Label(304,695,H.Name+TEXT("   Lv. ")+Num(H.Level),22,Paper);
	Label(304,731,TEXT("남은 병력 ")+Num(H.Total())+TEXT("명"),18,Muted);
	RealmButton(572,675,211,72,TEXT("돌아가기"),A::Withdraw);
	if (S.Wonder==K::Ark)
	{
		RealmButton(808,675,282,72,TEXT("금 인양"),A::Choose,0,Pick);
		RealmButton(1115,675,297,72,TEXT("항해"),A::Choose,1,Pick,0,true,true);
	}
	else if (S.Wonder==K::Lantern)
	{
		const bool Arrived=M.LanternGoal==Pick && M.LanternHero==M.EncounterHero;
		const bool Enabled=Arrived || M.LanternGoal==INDEX_NONE;
		RealmButton(808,675,604,72,Arrived ? TEXT("등불 전달") : Enabled ? TEXT("등불 들고 건너편 보기") : TEXT("등불 운반 중"),
			A::Choose,0,Pick,0,Enabled,Enabled);
	}
	else if (S.Wonder==K::Observatory)
		RealmButton(808,675,604,72,M.LitStars()==2 ? TEXT("별자리 완성") : TEXT("별빛 켜고 다음 위치 발견"),A::Choose,0,Pick,0,true,true);
	else
	{
		if (Quiet) RealmButton(808,675,285,72,S.Wonder==K::Hart ? TEXT("사슴 따라가기") : TEXT("왕도로 입성"),A::Choose,0,Pick,0,true,true);
		RealmButton(Quiet ? 1115 : 808,675,Quiet ? 297 : 604,72,H.Total() ? TEXT("수호대와 교전") : TEXT("병력 없음"),
			A::Engage,0,0,0,H.Total()>0,!Quiet);
	}
}

void AEWFrontierHUD::RealmWonderReport()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const auto& Battle=M.Engagement();
	const auto& S=M.Sites[Battle.Site];
	const auto& H=M.Leaders[Battle.Leader];
	const bool Risk=Battle.Won && S.HasDepth();
	Sheet(156,94,1288,719,Battle.Won ? Gold : Enemy);
	Label(216,166,S.Name+TEXT("   ·   ")+(Risk ? TEXT("바깥 둥지 돌파") : Battle.Won ? TEXT("원정 성공") : Battle.Retreated ? TEXT("퇴각") : TEXT("패배")),28,Battle.Won ? Gold : Enemy);
	CommanderPortrait(Battle.Leader,1041,165,38,Ally);
	Label(1101,150,H.Name+TEXT("    생존 ")+Num(H.Total())+TEXT("명"),21,Ally);
	Label(1101,188,TEXT("전사 ")+Num(Battle.Battle.AlliedLosses-Battle.Recovered)+TEXT("명"),17,Muted);
	Rect(213,229,1174,1,Rule);
	if (Risk)
	{
		Label(443,279,TEXT("지금 돌아가면"),20,Paper,1);
		RealmTile(BelfryArt,3,443,409,194,2,2);
		Label(443,548,GoldAmount(M.NestPurse),32,Gold,1);
		Label(443,600,TEXT("경험치 +2   ·   둥지 탐험 종료"),18,Paper,1);
		Rect(675,259,1,366,Rule);
		Label(1034,279,TEXT("안쪽 둥지의 수호대"),20,Enemy,1);
		WonderGuards(M.WonderGuard(S.Wonder,2),1034,391);
		const auto& Info=M.WonderInfo(S.Wonder);
		Label(1034,565,GoldAmount(Info.Gold)+TEXT("    ")+Info.Prize,21,Gold,1);
		Label(1034,607,TEXT("남은 병력으로 즉시 교전합니다. 퇴각하거나 지면 금을 잃습니다."),16,Muted,1);
		RealmButton(223,674,427,73,TEXT("전리품 챙기기"),A::Next);
		RealmButton(701,674,669,73,TEXT("안쪽 둥지로"),A::Ascend,Battle.Leader,Battle.Site,0,H.Total()>0,true);
		return;
	}
	WonderPortrait(S.Wonder,S.Stone,800,389,258);
	if (Battle.Won)
	{
		Label(800,559,S.Benefit,27,Gold,1);
		Label(800,599,TEXT("경험치 +")+Num(M.WonderInfo(S.Wonder).Experience),19,Muted,1);
		RealmCopy(800,637,1042,Stories::Outcome(M,Battle.Site),19,Paper,1);
	}
	else
	{
		Label(800,559,S.Chamber>1 ? TEXT("둥지의 금을 회수하지 못했습니다") : TEXT("수호대가 입구를 봉쇄했습니다"),24,Enemy,1);
		Label(800,611,Num(S.Reopens-M.Round)+TEXT("일 뒤 입구부터 다시 도전할 수 있습니다"),20,Muted,1);
	}
	RealmButton(570,677,460,70,TEXT("세계 지도로"),A::Next,0,0,0,true,true);
}
