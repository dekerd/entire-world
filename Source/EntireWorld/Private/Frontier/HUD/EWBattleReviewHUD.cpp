#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;

// EW: DP-REALM-HUD
void AEWFrontierHUD::DrawBattleReview(const FDefense& Trial)
{
	using namespace EW::Frontier::HUD;
	using Action=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const auto& Live=M.Engagement();
	const auto& Review=M.Review;
	const auto& B=Trial.Battle;
	const bool Placing=B.Stage==ERoundStage::Draft;
	const bool Ended=B.Stage==ERoundStage::Report;
	auto Field=ReadField(B,M.Cities);
	Field.DayBattle=M.DayBattle.IsSet();
	if (M.Sites.IsValidIndex(Trial.Site)) Field.Wildlife=Trial.Site==FRealm::Den ? ECompany::Wolf : M.Sites[Trial.Site].Habitat();
	if (Ended) Field.Strikes={};
	DrawField(Field);

	// Both counts are from the battlefield, before healing, volunteers or spoils.
	auto Summary=[](const FDefense& D)
	{
		return FString(D.Won ? TEXT("승리") : TEXT("패배"))+TEXT("   ·   생존 ")+Num(D.Survivors(true))+TEXT("명");
	};
	Plate(326,12,948,82,Base,Border,9);
	Label(447,42,TEXT("전투 복기"),23,Gold,1);
	Rect(551,28,1,29,Rule);
	Label(718,42,TEXT("실전    ")+Summary(Live),20,Paper,1);
	Rect(885,28,1,29,Rule);
	const FString Status=Placing ? FString(TEXT("첫 표적 선택")) :
		Ended ? TEXT("복기    ")+Summary(Trial) : Clock(B.FightSeconds)+TEXT("    ·    생존 ")+Num(Field.Allies)+TEXT("명");
	Label(1077,42,Status,20,Ended && !Trial.Won ? Enemy : Ally,1);
	const auto Spells=Review.CastCount() ? FString::Printf(TEXT("주문 재현 %d/%d회"),Review.CastsReplayed(),Review.CastCount()) : FString(TEXT("실전에서 주문 미사용"));
	Label(800,74,Placing ? TEXT("대형과 주문 시점은 고정됩니다   ·   실전 결과와 보상은 그대로입니다") :
		Spells+TEXT("   ·   치료와 귀순 전 병력 기준"),17,Muted,1);

	RealmButton(28,801,236,62,TEXT("실전 결과로"),Action::LeaveReview);
	if (Placing)
		RealmButton(1336,801,236,62,B.OpeningOrder().Active() ? TEXT("지정한 표적으로 시작") : TEXT("자동 표적으로 시작"),Action::BeginFight,0,0,0,true,true);
	else if (Ended)
	{
		const int Saved=Field.Allies-Live.Survivors(true);
		const int Defeated=B.EnemyLosses-Live.Battle.EnemyLosses;
		auto Change=[](int Amount){return (Amount>0 ? TEXT("+") : TEXT(""))+Num(Amount);};
		Plate(456,733,688,40,Base,Gold,6);
		Label(800,753,TEXT("실전과 비교    ·    아군 생존 ")+Change(Saved)+TEXT("명    ·    적 처치 ")+Change(Defeated)+TEXT("명"),19,
			Saved>0 ? Ally : Saved<0 ? Enemy : Paper,1);
		RealmButton(1336,801,236,62,TEXT("다른 표적 시도"),Action::ReviewBattle,0,0,0,true,true);
	}
	else
		RealmButton(1336,801,236,62,Review.Fast() ? TEXT("기본 속도로") : TEXT("2배속으로"),Action::ReviewSpeed);
}
