#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FEnemyCityPanel;

// EW: DP-HUD-ENEMY
void AEWFrontierHUD::EnemyPanel(float X,float W,int City,const FCity& C,const FEnemyCityPanel& View)
{
	using namespace EW::Frontier::HUD;
	const int Gathered = View.Assembly;
	if (View.Legion)
	{
		RecruitPanel(City,C);
		const float L=950;
		Section(L,265,729,TEXT("도시 방어"));
		Stat(L,265,768,11,TEXT("성벽 등급"),Num(C.Fort));
		if (View.SupportPeriod>0) Stat(L,265,810,12,TEXT("점령 시 증원"),FString::Printf(TEXT("%.1f초마다"),View.SupportPeriod));
		else Stat(L,265,810,12,TEXT("적군 집결"),Gathered<0 ? TEXT("미확인") : Num(Gathered)+TEXT("명"));
		Stat(L,265,852,14,TEXT("수비대 총 체력"),Num(C.Recruits().Health*C.Guard));
		const float R=1244;
		Section(R,268,729,TEXT("점령 보상"));
		Plate(R,754,303,114,Well,Border);
		Icon(8,R+42,785,36);
		Label(R+83,785,TEXT("+")+Num(View.CaptureGold)+TEXT(" G"),24,Gold);
		Line(R+20,813,R+283,813,Rule);
		Label(R+25,840,C.RecruitName()+TEXT("    ·    ")+C.Trait,17,Ally);
		return;
	}
	Section(X,290,674,TEXT("방어 전력"));
	Stat(X,290,731,11,TEXT("수비대 체력"),Num(C.Guard*SoldierHP-C.Wounds)+TEXT(" / ")+Num(C.Guard*SoldierHP));
	Stat(X,290,781,14,TEXT("초당 반격 피해"),Num(View.Counter));
	Stat(X,290,831,12,TEXT("적군 집결"),Gathered<0 ? TEXT("미확인") : Num(Gathered)+TEXT("명"));

	const float Reward=X+322;
	Section(Reward,261,674,TEXT("점령 보상"));
	Plate(Reward,710,261,148,Paper,Border);
	Icon(City==1 ? 13 : 15,Reward+36,756,45);
	Label(Reward+73,739,C.RecruitName(),20,Teal);
	Label(Reward+73,773,C.Trait,16,Muted);
	Icon(8,Reward+36,821,29);
	Label(Reward+73,821,TEXT("+")+Num(View.CaptureGold)+TEXT(" G"),18,Dark);

	X+=615;
	W-=615;
	Section(X,W-58,674,TEXT("출정 준비"));

	const auto& Origins=View.Origins;
	if (Origins.IsEmpty())
	{
		Label(X+W/2,779,TEXT("연결된 아군 도시 없음"),17,Muted,1);
		return;
	}
	const int Cols=Origins.Num()>3 ? 2 : 1;
	const float Span=(W+8)/Cols;
	for (int N=0; N<Origins.Num(); ++N)
	{
		const auto& Home=Origins[N];
		const float L=X+(N%Cols)*Span, Y=710+(N/Cols)*54;
		const bool Hover=Hit(L,Y,Span-8,47,EOrder::PrepareFrom,Home.Id,{});
		Plate(L,Y,Span-8,47,Hover ? Ink(0xffdf9b) : Paper,Border);
		if (Cols==1) Icon(9,L+24,Y+23,25);
		Label(L+(Cols==1 ? 48 : 12),Y+23,Home.Name,18,Dark);
		Label(L+Span-(Cols==1 ? 106 : 47),Y+23,(Cols==1 ? TEXT("주둔 ") : TEXT(""))+Num(Home.Guard)+TEXT("명"),16,Muted,1);
		if (Cols==1) Label(L+Span-30,Y+23,TEXT(">"),19,Teal,1);
	}
}
