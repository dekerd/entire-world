#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;

void AEWFrontierHUD::RealmEnvoys()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	using D=FEnvoys::EDeal;
	const auto& M=Board->Realm.GetValue();
	const auto& E=M.Envoys;
	const auto* Guest=E.Visitor();
	const int Night=M.Week()*FRealm::DaysPerWeek;
	const auto Day=Num(Night-3)+TEXT("일차");
	Sheet(206,118,1188,681,Gold);
	Label(267,174,Num(M.Week())+TEXT("주차   /   사절단"),25,Gold);
	RealmButton(1294,148,51,46,TEXT("×"),A::Map);
	if (!Guest)
	{
		Label(800,174,Day+TEXT(" 아침에 한 사절단이 도착합니다"),22,Paper,1);
		for (int I=0;I<2;++I)
		{
			const auto& Route=E.Route(I);
			const auto& Info=M.CompanyInfo(Route.Company);
			const auto Color=Schools[Route.School];
			const float X=256+555*I;
			Plate(X,222,533,438,Well,E.Chance(I)>50 ? Color : Rule,10);
			UnitCard(CompanyArt(Route.Company),X+112,336,160,Color);
			Icon(4+Route.School,X+238,273,41);
			Label(X+271,273,FMatch::SchoolName(Route.School)+TEXT(" 사절단"),21,Color);
			Label(X+218,331,Info.Name,26,Paper);
			Label(X+218,388,FMatch::ResourceName(Route.School)+TEXT(" ")+Num(E.Gift)+TEXT("개  또는  ")+Num(E.PartySize)+TEXT("명 모집"),18,Muted);
			Label(X+266,449,Info.Skill,16,Paper,1);
			Label(X+443,331,Num(E.Chance(I))+TEXT("%"),28,Color,1);
			const auto& Art=M.Teaching(M.Tactic(Route.School,Route.Alternate));
			Rect(X+26,478,481,1,Rule);
			Label(X+266,510,FString(TEXT("방어전 전술   ·   "))+Art.Name,19,Color,1);
			Label(X+266,544,Art.Effect,16,Paper,1);
			if (!E.Guided())
				RealmButton(X+73,579,387,53,TEXT("길잡이 보내기 ")+GoldCost(E.SignalCost),A::GuideEnvoy,I,E.Week,0,M.Wealth>=E.SignalCost);
			else Label(X+266,605,E.Chance(I)>50 ? TEXT("길잡이 파견 완료") : TEXT("일반 경로"),20,E.Chance(I)>50 ? Ally : Muted,1);
		}
		Label(800,706,E.Guided() ? TEXT("길잡이가 떠났습니다. 도착한 사절단은 이번 주 마지막 밤까지 머뭅니다.") :
			TEXT("길잡이를 한쪽에 보내면 그 사절단이 올 확률이 75%로 오릅니다."),20,Paper,1);
		Label(800,748,TEXT("영입한 병사 2명 이상이 이번 주 방어전에 나가면 가까운 다른 병종에 전술을 가르칩니다."),17,Muted,1);
		return;
	}
	const auto& Info=M.CompanyInfo(Guest->Company);
	const auto Color=Schools[Guest->School];
	const auto Material=FMatch::ResourceName(Guest->School)+TEXT(" ")+Num(E.Gift)+TEXT("개");
	Label(800,174,FMatch::SchoolName(Guest->School)+TEXT(" 사절단   /   ")+Num(Night)+TEXT("일차 밤에 출발"),22,Color,1);
	Rect(259,216,1082,1,Rule);
	UnitCard(CompanyArt(Guest->Company),510,361,220,Color);
	Label(510,510,Info.Name,28,Paper,1);
	Label(510,550,Info.Skill,17,Muted,1);
	const auto& Art=M.Teaching(M.Tactic(Guest->School,Guest->Alternate));
	Label(510,600,FString(TEXT("방어전 전술   ·   "))+Art.Name,21,Color,1);
	Label(510,637,Art.Effect,16,Paper,1);
	Label(510,668,Art.Hint,15,Muted,1);
	Label(510,703,TEXT("이번 주 방어전   ·   2명 이상 배치   ·   거리 240   ·   교관 최대 3명"),15,Paper,1);
	Label(510,735,TEXT("전술 발동 후 승리하면 ")+FMatch::ResourceName(Guest->School)+TEXT(" 1개를 받을 확률 25%"),16,Gold,1);
	Label(510,764,TEXT("다른 도시 출신과 짝을 맺으면 +25%p   ·   두 부대 생존 시 +25%p"),15,Muted,1);
	Rect(776,252,1,490,Rule);
	if (E.Deal!=D::Open)
	{
		const bool Supplies=E.Deal==D::Supplies;
		Icon(4+Guest->School,1057,394,73);
		Label(1057,486,Supplies ? Material+TEXT(" 수령") : M.Cities[E.Host].Name+TEXT("에 ")+Num(E.PartySize)+TEXT("명 합류"),26,Ally,1);
		Label(1057,539,Supplies ? TEXT("도시 발전에 쓸 수 있습니다.") : TEXT("성 병력에서 방어군으로 옮겨 주세요."),18,Muted,1);
		RealmButton(902,616,310,57,TEXT("세계 지도로"),A::Map,0,0,0,true,true);
		return;
	}
	Label(1057,278,TEXT("사절단의 제안 하나를 선택하세요"),20,Paper,1);
	RealmButton(824,313,469,65,Material+TEXT(" 받기"),A::Supplies,0,E.Week);
	Icon(4+Guest->School,933,346,36);
	Label(1057,418,TEXT("또는"),17,Muted,1);
	Label(1057,467,FString(Info.Name)+TEXT(" ")+Num(E.PartySize)+TEXT("명 모집"),23,Gold,1);
	Label(1057,503,TEXT("주민 ")+Num(E.PartySize)+TEXT("명   ·   ")+GoldAmount(M.UnitCost(Guest->Company)*E.PartySize),18,Paper,1);
	const bool Grid=M.Owned()>3;
	int Row=0;
	for (int I=0;I<M.Cities.Num();++I)
	{
		const auto& C=M.Cities[I];
		if (!C.Friendly) continue;
		const FString Reason=M.EnvoyBlock(I);
		const FString Offer=C.Name+TEXT("   ·   ")+Num(C.Population)+TEXT("단계   ")+(Reason.IsEmpty() ? TEXT("모집") : *Reason);
		if (Grid)
			RealmButton(796+275*(Row%2),541+54*(Row/2),267,47,Offer,A::HireEnvoy,I,E.Week,0,Reason.IsEmpty(),false);
		else RealmButton(824,550+62*Row,469,53,Offer,A::HireEnvoy,I,E.Week,0,Reason.IsEmpty(),false);
		++Row;
	}
}
