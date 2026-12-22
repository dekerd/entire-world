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
	Sheet(206,162,1188,614,Gold);
	Label(267,217,Num(M.Week())+TEXT("주차   /   사절단"),25,Gold);
	RealmButton(1294,192,51,46,TEXT("×"),A::Map);
	if (!Guest)
	{
		Label(800,216,Day+TEXT(" 아침에 한 사절단이 도착합니다"),22,Paper,1);
		for (int I=0;I<2;++I)
		{
			const auto& Route=E.Route(I);
			const auto& Info=M.CompanyInfo(Route.Company);
			const auto Color=Schools[Route.School];
			const float X=256+555*I;
			Plate(X,271,533,354,Well,E.Chance(I)>50 ? Color : Rule,10);
			UnitCard(CompanyArt(Route.Company),X+115,403,186,Color);
			Icon(4+Route.School,X+238,338,41);
			Label(X+271,338,FMatch::SchoolName(Route.School)+TEXT(" 사절단"),21,Color);
			Label(X+218,397,Info.Name,28,Paper);
			Label(X+219,450,FMatch::ResourceName(Route.School)+TEXT(" ")+Num(E.Gift)+TEXT("개  또는  ")+Num(E.PartySize)+TEXT("명 모집"),18,Muted);
			Label(X+262,515,Info.Skill,16,Paper,1);
			Label(X+418,399,Num(E.Chance(I))+TEXT("%"),28,Color,1);
			if (!E.Guided())
				RealmButton(X+73,548,387,53,TEXT("길잡이 보내기 ")+GoldCost(E.SignalCost),A::GuideEnvoy,I,E.Week,0,M.Wealth>=E.SignalCost);
			else Label(X+266,574,E.Chance(I)>50 ? TEXT("길잡이 파견 완료") : TEXT("일반 경로"),20,E.Chance(I)>50 ? Ally : Muted,1);
		}
		Label(800,677,E.Guided() ? TEXT("길잡이가 떠났습니다. 도착한 사절단은 이번 주 마지막 밤까지 머뭅니다.") :
			TEXT("길잡이를 한쪽에 보내면 그 사절단이 올 확률이 75%로 오릅니다."),20,Paper,1);
		Label(800,716,TEXT("이 지역에 거점이 없는 근접 부대와 원거리 부대가 각각 길을 나섰습니다."),17,Muted,1);
		return;
	}
	const auto& Info=M.CompanyInfo(Guest->Company);
	const auto Color=Schools[Guest->School];
	const auto Material=FMatch::ResourceName(Guest->School)+TEXT(" ")+Num(E.Gift)+TEXT("개");
	Label(800,216,FMatch::SchoolName(Guest->School)+TEXT(" 사절단   /   ")+Num(Night)+TEXT("일차 밤에 출발"),22,Color,1);
	Rect(259,261,1082,1,Rule);
	UnitCard(CompanyArt(Guest->Company),510,422,259,Color);
	Label(510,598,Info.Name,28,Paper,1);
	Label(510,641,Info.Skill,17,Muted,1);
	Label(510,700,TEXT("도착 확률   ")+Num(E.Chance(E.Chosen()))+TEXT("%"),18,Color,1);
	Rect(776,296,1,421,Rule);
	if (E.Deal!=D::Open)
	{
		const bool Supplies=E.Deal==D::Supplies;
		Icon(4+Guest->School,1057,394,73);
		Label(1057,486,Supplies ? Material+TEXT(" 수령") : M.Cities[E.Host].Name+TEXT("에 ")+Num(E.PartySize)+TEXT("명 합류"),26,Ally,1);
		Label(1057,539, Supplies ? TEXT("도시 발전에 쓸 수 있습니다.") : TEXT("도시의 성 병력에서 확인하세요."),18,Muted,1);
		RealmButton(902,616,310,57,TEXT("세계 지도로"),A::Map,0,0,0,true,true);
		return;
	}
	Label(1057,304,TEXT("사절단의 제안 하나를 선택하세요"),20,Paper,1);
	RealmButton(824,344,469,65,Material+TEXT(" 받기"),A::Supplies,0,E.Week);
	Icon(4+Guest->School,933,377,36);
	Label(1057,448,TEXT("또는"),17,Muted,1);
	Label(1057,491,FString(Info.Name)+TEXT(" ")+Num(E.PartySize)+TEXT("명 모집"),23,Gold,1);
	Label(1057,527,TEXT("주민 ")+Num(E.PartySize)+TEXT("명   ·   ")+GoldAmount(M.UnitCost(Guest->Company)*E.PartySize),18,Paper,1);
	int Row=0;
	for (int I=0;I<M.Cities.Num();++I)
	{
		const auto& C=M.Cities[I];
		if (!C.Friendly) continue;
		const FString Reason=M.EnvoyBlock(I);
		const FString Offer=C.Name+TEXT("   ·   ")+Num(C.Population)+TEXT("단계   ")+(Reason.IsEmpty() ? TEXT("모집") : *Reason);
		RealmButton(824,553+57*Row++,469,49,Offer,A::HireEnvoy,I,E.Week,0,Reason.IsEmpty(),false);
	}
}
