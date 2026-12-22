#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EW/Frontier/EWRealmStories.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;

// A second floor commits this exact visitor and army. No world controls are drawn in between.
void AEWFrontierHUD::RealmBelfryReport()
{
	using namespace EW::Frontier::HUD;
	using RA=ERealmAction;
	const auto& World=Board->Realm.GetValue();
	const auto& Fight=World.Engagement();
	const auto& Tower=World.Sites[Fight.Site];
	const auto& Hero=World.Leaders[Fight.Leader];
	const int Floor=Tower.BellFloor;
	const bool Choice=Fight.Won && Floor<FRealm::BellTop;
	const auto Tint=Fight.Won ? Gold : Enemy;
	Sheet(212,90,1176,710,Tint);
	RealmTile(BelfryArt,Tower.Taken ? 1 : 0,304,177,130,2,2);
	Label(402,155,Tower.Name,26,Tint);
	const auto Result=Fight.Retreated ? TEXT("퇴각") : !Fight.Won ? TEXT("패배") : Choice ? TEXT("돌파") : TEXT("정복");
	Label(402,201,Num(Floor)+TEXT("층   ")+Result,22,Paper);
	CommanderPortrait(Fight.Leader,919,178,48,Ally);
	Label(994,158,Hero.Name+TEXT("   병력 ")+Num(Hero.Total()),23,Paper);
	Label(994,201,TEXT("전사  ")+Num(Fight.Battle.AlliedLosses-Fight.Recovered),18,Muted);
	if (Fight.Recovered) Label(1128,201,TEXT("치료  ")+Num(Fight.Recovered)+TEXT("명"),18,Ally);
	if (Fight.Bounty) Label(1193,158,TEXT("+")+GoldAmount(Fight.Bounty),18,Gold);
	Rect(258,257,1084,1,Rule);
	if (Choice)
	{
		Rect(673,284,1,361,Rule);
		Label(800,271,Floor==1 ? TEXT("우리가 멈추자 머리 위에서 딱 한 걸음이 더 들렸다.") :
			TEXT("“누구냐?” 위에서 내 목소리가 먼저 물었다."),18,Paper,1);
		Label(468,309,TEXT("확보한 전리품"),21,Gold,1);
		RealmTile(BelfryArt,3,468,435,185,2,2);
		Label(468,554,GoldAmount(World.BellGold(Floor)),35,Gold,1);
		Label(468,607,TEXT("경험치  +")+Num(Floor),19,Paper,1);
		Label(1010,309,Num(Floor+1)+TEXT("층 수비대"),21,Enemy,1);
		const auto Enemies=World.BellGuard(Floor+1);
		int Index=0;
		for (const auto& Stack:Enemies.Stacks)
		{
			if (!Stack.Count) continue;
			const float X=1010+(Index++-(Enemies.Groups()-1)*.5f)*146;
			UnitCard(UnitArt(World.Cities[Stack.City].Family,Stack.Tier,Stack.Company,Stack.School),X,413,135,Enemy);
			Label(X,506,World.UnitName(Stack.City,Stack.Tier,Stack.Company,Stack.School),18,Paper,1);
			Label(X,539,Num(Stack.Count)+TEXT("명"),19,Enemy,1);
		}
		Label(1010,599,GoldAmount(World.BellGold(Floor+1))+
			(Floor+1==FRealm::BellTop ? TEXT("   메아리 종") : TEXT("   경험치 +2")),23,Gold,1);
		Label(1010,639,TEXT("패배하거나 퇴각하면 전리품을 잃습니다"),19,Enemy,1);
		RealmButton(274,685,384,68,TEXT("전리품 받고 탐험 종료"),RA::Next);
		RealmButton(700,685,610,68,Num(Floor+1)+TEXT("층 도전"),RA::Ascend,Fight.Leader,Fight.Site,0,Hero.Total()>0,true);
		return;
	}
	if (Fight.Won)
	{
		RealmTile(BelfryArt,2,800,367,157,2,2);
		Label(800,466,Stories::Outcome(World,Fight.Site),19,Paper,1);
		Label(800,516,TEXT("메아리 종"),30,Gold,1);
		Label(800,564,TEXT("지휘 기술을 5초 후 한 번 더 시전"),21,Ally,1);
		Label(800,615,GoldAmount(World.BellGold(Floor))+TEXT("    경험치 +3"),20,Paper,1);
	}
	else
	{
		RealmTile(BelfryArt,3,800,400,164,2,2);
		const int Lost=World.BellGold(Floor-1);
		Label(800,530,Lost ? GoldAmount(Lost)+TEXT(" 회수 실패") : TEXT("종탑 폐쇄"),26,Enemy,1);
		Label(800,592,Num(Tower.Reopens-World.Round)+TEXT("턴 후 1층부터 재도전"),20,Paper,1);
	}
	RealmButton(593,685,414,68,TEXT("세계 지도로"),RA::Next,0,0,0,true,true);
}
