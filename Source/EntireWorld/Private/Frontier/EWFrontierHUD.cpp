#include "EW/Frontier/EWFrontierBoard.h"
#include "CanvasItem.h"
#include "EWFrontier.hpp"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "Sound/SoundBase.h"
#include "UnrealClient.h"

using namespace EW::Frontier;
namespace
{
FLinearColor Ink(uint32 RGB, float Alpha = 1)
{
	FLinearColor C = FLinearColor::FromSRGBColor(FColor(RGB>>16,RGB>>8,RGB));
	C.A = Alpha;
	return C;
}
const auto Base = Ink(0x0d1921,.97f), FrontierPanelFill = Ink(0x172832), Border = Ink(0x6c614c);
const auto Gold = Ink(0xe8bd73), Paper = Ink(0xfff3d5), Dim = Ink(0xa9babc);
const auto Ally = Ink(0x68ebcc), Enemy = Ink(0xff8972), Dark = Ink(0x08141c);
const FLinearColor Schools[] = {Ink(0x8bcaff),Ink(0xffdb91),Ink(0xc8a0fe),Ink(0x96df99)};
FString Num(int32 N) { return FString::FromInt(N); }
FString Clock(float T) { return FString::Printf(TEXT("%02d:%02d"),int32(T)/60,int32(T)%60); }
bool Ended(EPhase P) { return P == EPhase::Won || P == EPhase::Lost; }
}

void AEWFrontierHUD::Command(FKey Key, TOptional<FVector2D> Pointer)
{
	if (!Board.IsValid() || Board->Session.View().Towns().IsEmpty()) return;
	auto& M = Board->Session.View();
	EOrder Action = EOrder::Close;
	int32 Index = -1;
	FVector2D Point = FVector2D::ZeroVector;
	if (Key == EKeys::LeftMouseButton || Key == EKeys::RightMouseButton)
	{
		float X,Y;
		if (Pointer.IsSet())
		{
			X = Left+Pointer->X*Scale;
			Y = Top+Pointer->Y*Scale;
		}
		else if (!PlayerOwner->GetMousePosition(X,Y)) return;
		FVector2D P((X-Left)/Scale,(Y-Top)/Scale);
		if (Key == EKeys::LeftMouseButton)
		{
			const int32 HitIndex = Hits.FindLastByPredicate([&](const FHit& H){ return H.Box.IsInsideOrOn(P); });
			if (HitIndex == INDEX_NONE) return;
			const auto* Click = &Hits[HitIndex];
			Action = Click->Action;
			Index = Click->Index;
			if (Action == EOrder::Travel) Point = M.Camps()[Index].At;
		}
		else
		{
			if (P.Y < 80 || P.Y > 700 || P.X < 0 || P.X > 1600) return;
			FVector Origin, Ray;
			if (!PlayerOwner->DeprojectScreenPositionToWorld(X,Y,Origin,Ray) || Ray.Z >= 0) return;
			const FVector World = Origin - Ray*(Origin.Z/Ray.Z);
			Action = EOrder::Travel;
			Point = FVector2D(World.Y,-World.X);
			for (const auto& S : M.Camps())
				if (FVector2D::Distance(Screen(S.At),P)<55) Point = S.At;
		}
	}
	else if (Key == EKeys::SpaceBar) { Action = EOrder::Pace; Index = M.Phase()==EPhase::Playing ? 0 : M.Speed(); }
	else if (Key == EKeys::Tab) { Action = EOrder::Pace; Index = M.Speed()==1 ? 2 : 1; }
	else if (Key == EKeys::Q) Action = EOrder::Grow;
	else if (Key == EKeys::W) Action = EOrder::Wall;
	else if (Key == EKeys::E) Action = EOrder::Hold;
	else if (Key == EKeys::R) Action = EOrder::Train;
	else if (Key == EKeys::H) Action = EOrder::Help;
	else if (Key == EKeys::Enter && Ended(M.Phase())) Action = EOrder::Restart;
	else
	{
		const TArray<FKey> Keys{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
		Index = Keys.IndexOfByKey(Key);
		if (Index == -1) return;
		Action = EOrder::School;
	}
	if (Action == EOrder::Help)
	{
		bHelp = !bHelp;
		if (bHelp)
		{
			bResume = M.Phase()==EPhase::Playing;
			if (bResume) Board->Session.Submit(EOrder::Pace,0);
		}
		else if (bResume) Board->Session.Submit(EOrder::Pace,M.Speed());
		return;
	}
	if (Action == EOrder::Restart && (Ended(M.Phase()) || bHelp))
	{
		bHelp = false;
		Board->Restart();
		LastEvent = 0;
		return;
	}
	if (bHelp) return;
	if (Board->Session.Submit(Action,Index,Point) && Board->Sounds.Num()>=2)
		UGameplayStatics::PlaySound2D(this,Board->Sounds[M.Price(Action) > 0 ? 1 : 0],.32f);
}

FVector2D AEWFrontierHUD::Screen(FVector2D Point)
{
	FVector2D P;
	PlayerOwner->ProjectWorldLocationToScreen(AEWFrontierBoard::Ground(Point),P,true);
	return (P-FVector2D(Left,Top))/Scale;
}

void AEWFrontierHUD::Rect(float X,float Y,float W,float H,FLinearColor Tint)
{
	DrawRect(Tint,Left+X*Scale,Top+Y*Scale,W*Scale,H*Scale);
}

void AEWFrontierHUD::Line(float X,float Y,float U,float V,FLinearColor Tint,float WidthPx)
{
	DrawLine(Left+X*Scale,Top+Y*Scale,Left+U*Scale,Top+V*Scale,Tint,FMath::Max(1.f,Scale*WidthPx));
}

void AEWFrontierHUD::Box(float X,float Y,float W,float H,FLinearColor Fill,FLinearColor Edge)
{
	Rect(X,Y,W,H,Fill);
	Line(X,Y,X+W,Y,Edge);
	Line(X,Y+H,X+W,Y+H,Edge);
	Line(X,Y,X,Y+H,Edge);
	Line(X+W,Y,X+W,Y+H,Edge);
}

void AEWFrontierHUD::Gem(float X,float Y,float R,FLinearColor Tint)
{
	Line(X-R,Y,X,Y-R,Tint,2);
	Line(X,Y-R,X+R,Y,Tint,2);
	Line(X+R,Y,X,Y+R,Tint,2);
	Line(X,Y+R,X-R,Y,Tint,2);
	Line(X,Y-R*.55f,X,Y+R*.55f,Tint,3);
}

void AEWFrontierHUD::Label(float X,float Y,FString Text,float Size,FLinearColor Tint,float Align)
{
	const auto Font = FCoreStyle::GetDefaultFontStyle(Size>=18 ? "Bold" : "Regular",FMath::Max(7,FMath::RoundToInt(Size*Scale*.75f)));
	FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(Left+X*Scale),FMath::RoundToFloat(Top+Y*Scale)),FText::FromString(Text),GEngine->GetLargeFont(),Tint);
	Item.SlateFontInfo = Font;
	Item.bCentreX = Align > 0;
	Item.bCentreY = true;
	Item.EnableShadow(FLinearColor(0,0,0,.64f),FVector2D(1,1));
	Canvas->DrawItem(Item);
}

void AEWFrontierHUD::Portrait(int32 Index,float X,float Y,float W)
{
	Box(X-3,Y-3,W+6,W+6,Dark,Border);
	if (Board->Portraits.IsValidIndex(Index))
		DrawTexture(Board->Portraits[Index],Left+X*Scale,Top+Y*Scale,W*Scale,W*Scale,0,0,1,1);
	Box(X,Y,W,W,FLinearColor::Transparent,Gold);
}

bool AEWFrontierHUD::Hit(float X,float Y,float W,float H,EOrder Action,int32 Index,FString Tooltip)
{
	FBox2D Bounds(FVector2D(X,Y),FVector2D(X+W,Y+H));
	Hits.Add(FHit{Bounds,Action,Index});
	if (!Bounds.IsInsideOrOn(Mouse)) return false;
	Hint = MoveTemp(Tooltip);
	return true;
}

void AEWFrontierHUD::Button(float X,float Y,float W,float H,FString Text,EOrder Action,int32 Index,FString Tooltip,bool Active,bool Enabled)
{
	const bool Hover = Hit(X,Y,W,H,Action,Index,Tooltip);
	Box(X,Y,W,H,Hover ? Ink(0x34515a) : Active ? Ink(0x1d4845) : Enabled ? FrontierPanelFill : Ink(0x132027),
		Hover ? Paper : Active ? Ally : Enabled ? Border : Ink(0x34434a));
	if (Active) Rect(X+2,Y+H-3,W-4,2,Ally);
	Label(X+W*.5,Y+H*.5,Text,16,Hover ? Paper : Active ? Ally : Enabled ? Paper : Dim,1);
}

void AEWFrontierHUD::Map()
{
	const auto& M = Board->Session.View();
	const auto& Cities = M.Towns();
	const auto& Hero = M.Leader();
	const int32 Sel = M.Chosen();
	for (int32 I=0; I<Cities.Num(); ++I)
	{
		const auto& C = Cities[I];
		const auto P = Screen(C.At);
		const auto Tint = C.Friendly ? Ally : Enemy;
		if (C.Route >= 0)
		{
			const auto Q = Screen(Cities[C.Route].At);
			const auto D = (Q-P).GetSafeNormal();
			const FVector2D Side(-D.Y,D.X);
			for (int32 J = 0; J<3; ++J)
			{
				const auto V = (P+Q)*.5 + D*(J*18-12+FMath::Fmod(M.Time()*21,18.f));
				for (int32 Sign : {-1,1})
				{
					const auto U = V-D*8+Side*(6*Sign);
					Line(U.X,U.Y,V.X,V.Y,Dark,5);
					Line(U.X,U.Y,V.X,V.Y,Ally,2);
				}
			}
		}
		const bool Hover = Hit(P.X-81,P.Y-101,162,161,C.Friendly ? EOrder::Pick : EOrder::Dispatch,I,
			C.Friendly ? C.Name + TEXT(" 선택   ·   ") + C.Unit + TEXT("   /   ") + C.Trait :
			M.Adjacent(Sel,I) ? C.Name + TEXT(" 공격   ·   승리 시 ") + C.Unit + TEXT("   /   ") + C.Trait : TEXT("연결된 아군 도시를 먼저 선택하세요"));
		const bool Selected = I == Sel;
		for (int32 N=0; N<64; ++N)
		{
			const float A = N*PI/32, B = (N+1)*PI/32;
			const auto Ring = [&](float T){return P+FVector2D(FMath::Cos(T)*72,FMath::Sin(T)*34);};
			auto U = Ring(A), V = Ring(B);
			if (N >= 32 && N<60 && N>36) continue;
			Line(U.X,U.Y,V.X,V.Y,Selected || Hover ? Gold : Tint,Selected ? 3 : 1.4);
		}
		const float X = P.X-74, Y = P.Y+23;
		Box(X,Y,148,34,Base,Hover || Selected ? Gold : Tint);
		Rect(X,Y,4,34,Tint);
		Label(X+12,Y+16,C.Name,16,Selected ? Gold : Paper);
		Rect(X+103,Y+2,43,30,C.Friendly ? Ink(0x12423e) : Ink(0x49212a));
		Label(X+124,Y+16,Num(C.Guard+M.Defense(I)),19,Tint,1);
		if (C.Friendly) Rect(X,Y+34,148*FMath::Min(C.Production/M.Period(I),1.f),3,Ally);
		if (M.Target()==I && M.UntilWave()<=10)
		{
			Box(P.X-63,P.Y-110,126,27,Ink(0x511d23),Enemy);
			Label(P.X,P.Y-97,TEXT("침공 임박  ")+Num(M.Incoming()),15,Paper,1);
		}
		else if (Selected) Gem(P.X,P.Y-93,10,Gold);
	}
	for (int32 I=0; I<M.Camps().Num(); ++I)
	{
		const auto& S = M.Camps()[I];
		auto P = Screen(S.At);
		if (S.Taken && !S.LostGear) continue;
		const bool Hover = Hit(P.X-55,P.Y-33,110,67,EOrder::Travel,I,TEXT("영웅 탐험   ·   수호자 전력 ")+Num(S.Danger)+TEXT("   /   내 전력 ")+Num(Hero.Power()));
		const auto Color = Hover ? Paper : S.LostGear ? Gold : S.Known ? Schools[S.Resource] : Gold;
		const FString Title = S.LostGear ? TEXT("유실 장비") : S.Known ? FMatch::ResourceName(S.Resource) : TEXT("?");
		const float W = S.LostGear ? 94 : S.Known ? 68 : 36;
		Box(P.X-W/2,P.Y-28,W,31,Base,Color);
		Label(P.X,P.Y-13,Title,18,Color,1);
		if (!S.Taken)
		{
			Box(P.X-16,P.Y+3,32,23,Dark,Border);
			Label(P.X,P.Y+14,Num(S.Danger),15,S.Danger > Hero.Power() ? Enemy : Paper,1);
		}
	}
	if (!Hero.At.Equals(Hero.Goal,1))
	{
		const auto Dest = Screen(Hero.Goal);
		Gem(Dest.X,Dest.Y,13,Ally);
	}
	const auto H = Screen(Hero.At);
	const bool Fighting = Hero.Fighting >= 0;
	const FString Tag = Fighting ? TEXT("교전 중") : Hero.Recovery > 0 ? TEXT("회복 중") : TEXT("Lv. ")+Num(Hero.Level());
	Box(H.X-31,H.Y-67,62,24,Base,Gold);
	Label(H.X,H.Y-56,Tag,15,Gold,1);
	if (Fighting) Rect(H.X-31,H.Y-43,62*Hero.BattleTime/2.5f,3,Enemy);
	for (const auto& G : M.Marches())
	{
		const auto P = Screen(M.Location(G));
		Box(P.X-21,P.Y-53,42,25,Dark,G.Friendly ? Ally : Enemy);
		Label(P.X,P.Y-41,Num(G.Troops),17,G.Friendly ? Ally : Enemy,1);
	}
}

void AEWFrontierHUD::Banner()
{
	const auto& M = Board->Session.View();
	const auto Status = Board->Session.Status();
	Rect(0,0,1600,79,Base);
	Line(0,77,1600,77,Gold,2);
	for (int X : {279,475,898,1294}) Line(X,13,X,63,Border);
	Gem(38,38,20,Gold);
	Gem(38,38,12,Ally);
	Label(80,24,TEXT("E N T I R E   W O R L D"),17,Gold);
	Label(80,51,TEXT("대륙 통일    ")+Num(Status.occupied)+TEXT(" / 7"),20,Paper);
	Gem(308,38,10,Gold);
	Label(330,26,Num(M.Stock())+TEXT(" G"),23,Gold);
	Label(330,53,TEXT("+")+Num(Status.income)+TEXT(" G  /  5초"),15,Dim);
	for (int32 I=0; I<4; ++I)
	{
		const int X = 503+I*104;
		Gem(X,39,8,Schools[I]);
		Label(X+20,25,FMatch::ResourceName(I),15,Schools[I]);
		Label(X+20,51,Num(M.Stock(I)),21,Paper);
	}
	const int T = FMath::CeilToInt(M.UntilWave());
	const bool Alert = T<=10;
	Label(926,24,TEXT("제 ")+Num(M.Wave())+TEXT(" 파    /    외부신의 침공"),16,Enemy);
	const FString TimeRange = Alert ? Num(T)+TEXT("초 후") : Num(T-5)+TEXT("~")+Num(T+5)+TEXT("초 내");
	Label(926,51,TimeRange + TEXT("    ·    ")+(Alert && M.Target()>=0 ? M.Towns()[M.Target()].Name : TEXT("방향 미상"))+TEXT("    ·    전력 ")+Num(Status.attack),17,Paper);
	Label(1345,39,Clock(static_cast<float>(Status.time.value())),19,Paper,1);
	const bool Running = M.Phase()==EPhase::Playing;
	Button(1394,18,83,41,Running ? TEXT("일시정지") : TEXT("시작"),EOrder::Pace,Running ? 0 : M.Speed(),TEXT("Space   ·   시작 / 일시정지"),!Running);
	Button(1485,18,50,41,Num(M.Speed())+TEXT("x"),EOrder::Pace,M.Speed()==1 ? 2 : 1,TEXT("Tab   ·   진행 속도 변경"),M.Speed()==2);
	Button(1543,18,40,41,TEXT("?"),EOrder::Help,-1,TEXT("H   ·   플레이 방법"));
}

void AEWFrontierHUD::Deck()
{
	const auto& M = Board->Session.View();
	const auto& C = M.Towns()[M.Chosen()];
	const auto& Hero = M.Leader();
	Rect(0,706,1600,194,Base);
	Line(0,706,1600,706,Gold,2);
	Line(0,711,1600,711,Border);
	for (int X : {347,766,958,1261}) Line(X,727,X,880,Border);
	if (M.Chosen()==0) Portrait(1,26,735,79);
	else
	{
		// Heraldry identifies the selected town even before it adopts a school.
		const auto Trim = C.School<0 ? Gold : Schools[C.School];
		Box(23,732,85,85,Dark,Border);
		Box(26,735,79,79,Ink(0x142d36),Trim);
		for (int Sign : {-1,1})
		{
			Line(65,745,65+Sign*26,754,Trim,2);
			Line(65+Sign*26,754,65+Sign*22,784,Trim,2);
			Line(65+Sign*22,784,65,804,Trim,2);
			Line(65+Sign*18,757,65+Sign*16,781,Border);
		}
		Label(65,771,C.Name.Left(1),24,Paper,1);
		Gem(65,791,4,Trim);
	}
	Label(126,745,C.Name,24,Paper);
	Label(126,779,TEXT("주둔 ")+Num(C.Guard)+TEXT("    방어 +")+Num(M.Defense(M.Chosen())),17,Ally);
	Label(126,806,TEXT("인구 ")+Num(C.Population)+TEXT("    성벽 ")+Num(C.Fort),16,Dim);
	const float Period = M.Period(M.Chosen());
	Label(25,847,C.Unit+FString::Printf(TEXT(" +%d  /  %.1f초"),C.School==3 ? 2 : 1,Period),16,Paper);
	Label(261,847,C.Trait,14,Gold,1);
	Rect(26,867,293,6,Dark);
	Rect(26,867,293*FMath::Clamp(C.Production/Period,0.f,1.f),6,Ally);

	Label(369,741,TEXT("병력 배치"),19,Gold);
	Label(502,742,C.Route<0 ? TEXT("도시 주둔 중") : M.Towns()[C.Route].Name+TEXT(" 자동 출정 중"),16,Ally);
	TArray<int32> Routes;
	for (int32 I=0; I<M.Towns().Num(); ++I)
		if (M.Adjacent(M.Chosen(),I)) Routes.Add(I);
	for (int32 N=0; N<Routes.Num(); ++N)
	{
		const int32 I = Routes[N];
		const auto& Other = M.Towns()[I];
		const float W = Routes.Num()>2 ? 123 : 185;
		Button(368+(N%3)*(W+6),766+(N/3)*56,W,47,Other.Name,EOrder::Dispatch,I,
			(Other.Friendly ? TEXT("아군 지원   ·   ") : TEXT("적 거점 공격   ·   ")) + FString(TEXT("2명만 남기고 이후 3명씩 출정")),C.Route==I);
		Rect(377+(N%3)*(W+6),775+(N/3)*56,3,28,Other.Friendly ? Ally : Enemy);
	}
	const float StartX = Routes.Num()>3 ? 497 : 368;
	Button(StartX,822,744-StartX,47,TEXT("주둔 전환   [E]"),EOrder::Hold,-1,TEXT("이동 중인 병력은 계속 전진하고 새 병력은 도시에 남습니다"),C.Route<0);
	Label(785,741,TEXT("도시 성장"),19,Gold);
	for (int I=0; I<2; ++I)
	{
		const auto A = I ? EOrder::Wall : EOrder::Grow;
		const bool Max = I ? C.Fort>=M.MaxWall : C.Population>=M.MaxPop;
		const FString Cost = Max ? TEXT("최대") : Num(M.Price(A))+TEXT(" G");
		Button(785,766+I*56,154,47,(I ? TEXT("성벽   ") : TEXT("인구   "))+Cost,A,-1,
			I ? TEXT("W   ·   방어력 +3   /   최대 3단계") : TEXT("Q   ·   병력 생산 속도 증가   /   인구 최대 5"),false,!Max && M.Stock()>=M.Price(A));
	}
	Label(977,741,TEXT("도시 사상"),19,Gold);
	Label(1085,742,C.School<0 ? TEXT("30 G + 자원 1") : M.SchoolName(C.School)+TEXT(" 채택"),15,Dim);
	static const TCHAR* Effect[] = {TEXT("공격 시 전력 +2"),TEXT("도시 방어력 +3"),TEXT("생산 시간 30% 감소"),TEXT("주기마다 2명 생산")};
	for (int I=0; I<4; ++I)
	{
		const int X = 978+(I%2)*135, Y = 766+(I/2)*56;
		Button(X,Y,127,47,M.SchoolName(I),EOrder::School,I,Num(I+1)+TEXT("   ·   ")+M.ResourceName(I)+TEXT(" 1   /   ")+Effect[I],
			C.School==I,C.School<0 && M.Stock(I)>0 && M.Stock()>=M.Price(EOrder::School));
		Gem(X+20,Y+23,6,Schools[I]);
	}
	Portrait(0,1287,736,75);
	Label(1383,745,TEXT("영웅   Lv. ")+Num(Hero.Level()),19,Gold);
	Label(1383,776,TEXT("전력 ")+Num(Hero.Power())+TEXT("    장비 ")+Num(Hero.Gear),16,Paper);
	Label(1383,802,TEXT("직속대 ")+Num(Hero.Retinue)+TEXT(" / 12"),16,Dim);
	Button(1285,832,290,39,TEXT("직속대 +3     25 G    [R]"),EOrder::Train,-1,TEXT("영웅 직속대 충원   ·   중립 전투와 적군 차단에 사용"),false,Hero.Retinue<12 && M.Stock()>=25);
}

void AEWFrontierHUD::Overlay()
{
	const auto& M = Board->Session.View();
	if (Ended(M.Phase()))
	{
		bHelp = false;
		Hits.Reset();
		Rect(0,0,1600,900,Ink(0x061017,.67f));
		Box(498,274,604,302,Base,Gold);
		Gem(800,318,17,Gold);
		Label(800,375,M.Phase()==EPhase::Won ? TEXT("대륙 통일") : TEXT("여명성 함락"),38,Paper,1);
		Label(800,436,Clock(M.Time())+TEXT("    /    점령 ")+Num(M.Owned())+TEXT("개    /    침공 ")+Num(M.Wave()-1)+TEXT("회"),19,Gold,1);
		Button(653,486,294,52,TEXT("새 판 시작     [Enter]"),EOrder::Restart,-1,TEXT(""),true);
		return;
	}
	if (bHelp)
	{
		Hits.Reset();
		Rect(0,0,1600,900,Ink(0x061017,.65f));
		Box(403,162,794,550,Base,Gold);
		Label(800,212,TEXT("여명성 전선   /   작전 지침"),26,Gold,1);
		const TCHAR* Tips[] = {
			TEXT("여명성을 지키고 일곱 도시를 모두 점령하세요. 첫 명령부터 시간이 흐릅니다."),
			TEXT("아군을 클릭한 뒤 연결된 적을 클릭하면 출정합니다. 적 방어력보다 강해야 점령합니다."),
			TEXT("배치에서 아군 도시를 선택해 지원하거나 E로 주둔하세요. 길에서 만난 적과 교전합니다."),
			TEXT("우클릭으로 영웅을 움직이세요. ?를 누르면 표시된 전력의 수호자와 자동 교전합니다."),
			TEXT("패배하면 직속대를 잃습니다. 중립 지점에서 유실 장비를 회수하세요."),
			TEXT("Q 인구   /   W 성벽   /   R 직속대   /   1~4 사상 선택   /   Space 정지   /   Tab 배속"),
			TEXT("서부 세 도시를 점령하면 수입 +4, 중앙 세 도시는 공격 +2, 사상 두 종류는 공격 +1"),
			TEXT("점령지와 침공 횟수가 늘수록 적이 강해집니다. 영웅은 길 위의 적을 차단할 수 있습니다.")
		};
		for (int I=0; I<8; ++I) Label(437,275+I*43,Tips[I],17,I==0 ? Ally : Paper);
		Button(499,635,266,47,TEXT("처음부터 다시 시작"),EOrder::Restart,-1,TEXT(""));
		Button(836,635,266,47,TEXT("닫기    [H]"),EOrder::Help,-1,TEXT(""),true);
		return;
	}
	if (LastEvent != M.Revision())
	{
		LastEvent = M.Revision();
		NoticeUntil = GetWorld()->GetTimeSeconds()+3;
	}
	const bool Toast = GetWorld()->GetTimeSeconds()<NoticeUntil && LastEvent>1;
	FString Info = TEXT("아군 도시 선택   /   적 거점 클릭으로 출정   /   ? 탐험   /   우클릭 영웅 이동");
	if (M.Phase()==EPhase::Ready) Info = TEXT("여명성을 지키고 7개 도시를 점령하세요.   달샘이나 돌마루를 클릭해 첫 출정");
	if (!Hint.IsEmpty()) Info = Hint;
	if (Toast) Info = M.Notice();
	if (M.Phase()==EPhase::Paused) Info = TEXT("일시정지    ·    Space 키로 계속");
	Box(444,659,712,36,Base,Border);
	Label(800,676,Info,16,Toast && M.Error() ? Enemy : Paper,1);
}

// EW: DP-FRONTIERHUD
void AEWFrontierHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Board.IsValid())
	{
		for (TActorIterator<AEWFrontierBoard> It(GetWorld()); It; ++It) { Board = *It; break; }
	}
	if (!Board.IsValid() || Board->Session.View().Towns().IsEmpty() || !Canvas || !Canvas->SizeX || !Canvas->SizeY) return;
	Scale = FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
	Left = (Canvas->SizeX-1600*Scale)*.5f;
	Top = (Canvas->SizeY-900*Scale)*.5f;
	float X=-1,Y=-1;
	PlayerOwner->GetMousePosition(X,Y);
	Mouse = FVector2D((X-Left)/Scale,(Y-Top)/Scale);
	Hits.Reset();
	Hint.Reset();
	if (Left > 0) { Rect(-Left/Scale,0,Left/Scale,900,Dark); Rect(1600,0,Left/Scale,900,Dark); }
	if (Top > 0) { Rect(0,-Top/Scale,1600,Top/Scale,Dark); Rect(0,900,1600,Top/Scale,Dark); }
	Map();
	Banner();
	Deck();
	Overlay();
#if !UE_BUILD_SHIPPING
	// Optional development smoke run through the same hit regions as player input.
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierOrders")))
	{
		auto& M = Board->Session.View();
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
		{
			Command(EKeys::Q);
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At));
			Command(EKeys::RightMouseButton,Screen(M.Camps()[0].At));
		}
		if (M.Time()>6 && M.Chosen()==0 && M.Towns()[1].Friendly)
		{
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At));
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[3].At));
			ensure(M.Chosen()==1 && M.Towns()[0].Population==2 && M.Towns()[1].Route==3 && M.Leader().Gear==1);
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")) && GetWorld()->GetTimeSeconds()>9)
	{
		static bool bRequested = false;
		if (!bRequested)
		{
			bRequested = true;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Frontier.png"),false,false);
		}
	}
#endif
}
