#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EW/Frontier/EWRealmStories.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Components/AudioComponent.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

void AEWFrontierHUD::RealmNewGame(bool ToTitle)
{
	CancelMapPress();
	if (!ToTitle)
	{
		Board->Restart();
	}
	Board->Realm->Title=ToTitle;
	Board->Realm->Started=!ToTitle;
	RealmUI={};
	if (!ToTitle && Board->Realm->HasHero(0)) RealmUI.Hero=0;
	bRealmSettings=bRealmKeys=bRealmFinish=false;
	RealmConfirm=RA::Cancel;
	FogRevision=0;
}

void AEWFrontierHUD::RealmSystem()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	RealmLayer();
	if (M.Title)
	{
		RealmArt(BranfordArt.Last());
		Fade(0,0,1600,440,Ink(0x071222,.88f),Mist);
		Fade(0,324,1600,576,Mist,Dark);
		Label(800,154,TEXT("ENTIRE WORLD"),80,Paper,1);
		Rect(490,228,620,2,Gold);
		for (int X:{490,800,1110}) Gem(X,228,8,Gold);
		Fade(0,415,1600,174,Mist,Ink(0x081322,.7f));
		Label(800,495,TEXT("성문 밖에서 레온의 목소리가 들렸다. “문을 열어라.” 레온은 빗장을 더 깊이 밀어 넣었다."),23,Paper,1);
		Label(800,545,FString::Printf(TEXT("지역 %d곳    ·    성 %d곳    ·    새 게임마다 길과 지형이 달라집니다"),ProvinceCount,WorldCityCount),18,Gold,1);
		RealmButton(604,578,392,74,TEXT("새 게임"),RA::NewRun,0,0,0,true,true);
		RealmButton(604,664,190,54,TEXT("설정"),RA::Settings);
		RealmButton(806,664,190,54,TEXT("종료"),RA::Quit);
	}
	if (!bRealmSettings && RealmConfirm==RA::Cancel) return;
	RealmLayer();
	Rect(0,0,1600,900,Ink(0x050c16,.79f));
	if (RealmConfirm!=RA::Cancel)
	{
		Sheet(469,303,662,301,Gold);
		Label(800,380,RealmConfirm==RA::Quit ? TEXT("게임을 종료할까요?") : RealmConfirm==RA::Title ? TEXT("타이틀로 돌아갈까요?") : TEXT("새로 시작할까요?"),29,Paper,1);
		if (!M.Title) Label(800,435,TEXT("현재 진행 중인 판이 사라집니다."),18,Enemy,1);
		RealmButton(542,492,246,58,TEXT("취소"),RA::Cancel);
		RealmButton(812,492,246,58,TEXT("확인"),RA::Confirm,0,0,0,true,true);
		return;
	}
	Sheet(406,119,788,679,Gold);
	Label(468,184,TEXT("설정"),31,Gold);
	if (!M.Title) Label(865,184,FString::Printf(TEXT("지도 시드   %d"),Board->Session.View().SeedValue()),17,Muted,1);
	RealmButton(1084,158,54,47,TEXT("×"),RA::Cancel);
	Rect(466,230,668,1,Rule);
	for (int I=0;I<2;++I)
	{
		const float Y=286+I*65;
		const int Value=I ? RealmSensitivity : RealmVolume;
		Label(473,Y,I ? TEXT("카메라 감도") : TEXT("음량"),19,Paper);
		Meter(744,Y-3,231,6,float(Value)/(I ? 20 : 10),Ally);
		Label(1033,Y,Num(Value*10)+TEXT("%"),18,Ally,1);
		for (int D:{-1,1}) RealmButton(D<0 ? 664 : 1080,Y-21,50,42,D<0 ? TEXT("−") : TEXT("+"),I ? RA::Sensitivity : RA::Volume,D,0,0,D<0 ? Value>(I ? 5 : 0) : Value<(I ? 20 : 10));
	}
	Label(473,423,TEXT("창 크기"),19,Paper);
	RealmTooltip(471,397,160,57,TEXT("게임 창 크기"),TEXT("창에 맞춰 지도와 글자가 함께 조절됩니다."));
	for (int I=0;I<3;++I)
	{
		const int Width=1280+320*I;
		RealmButton(664+158*I,400,150,46,Num(Width)+TEXT(" × ")+Num(Width*9/16),RA::Resolution,Width);
	}
	RealmButton(469,476,661,45,bRealmKeys ? TEXT("조작키 접기") : TEXT("조작키 보기"),RA::Controls);
	if (bRealmKeys)
	{
		const TCHAR* const Keys[]={TEXT("클릭"),TEXT("우클릭"),TEXT("두 번 클릭"),TEXT("드래그"),TEXT("Tab / F"),TEXT("Esc"),TEXT("WASD / 방향키"),TEXT("Home / 휠")};
		const TCHAR* const Actions[]={TEXT("대상 선택"),TEXT("이동 · 상호작용"),TEXT("영웅 · 도시 열기"),TEXT("지도 · 병력 이동"),TEXT("다음 영웅 / 찾기"),TEXT("취소 · 뒤로"),TEXT("지도 이동"),TEXT("본성 찾기 / 수량 조절")};
		static_assert(UE_ARRAY_COUNT(Keys)==UE_ARRAY_COUNT(Actions));
		for (int I=0;I<int(UE_ARRAY_COUNT(Keys));++I)
		{
			const float X=470+I%2*343,Y=545+I/2*31;
			Label(X,Y,Keys[I],18,Gold);
			Label(X+(I%2 ? 112 : 145),Y,Actions[I],18,Paper);
		}
	}
	if (!M.Title)
	{
		RealmButton(471,668,206,58,TEXT("다시 시작"),RA::Restart);
		RealmButton(694,668,206,58,TEXT("타이틀"),RA::Title);
		RealmButton(917,668,210,58,TEXT("종료"),RA::Quit);
	}
	else RealmButton(470,668,660,58,TEXT("돌아가기"),RA::Cancel);
}

void AEWFrontierHUD::RealmEnding()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const bool Won=M.Ending==ERealmEnding::Victory;
	RealmArt(Won ? BranfordArt.Last().Get() : FieldArt.Get());
	Rect(0,0,1600,900,Ink(0x040d1c,.68f));
	const auto Edge=Won ? Gold : Enemy;
	Label(800,237,Won ? TEXT("세계 통일") : TEXT("왕국의 몰락"),65,Edge,1);
	Gem(800,322,12,Edge);
	for (int X:{406,832}) Rect(X,321,362,2,Edge);
	Label(800,413,M.Defense.Name+(Won ? TEXT("   ·   최후 공세 격퇴") : TEXT("   ·   마지막 도시 함락")),27,Paper,1);
	Label(800,480,Num(M.Round)+TEXT("일차     ·     영토 ")+Num(M.Owned())+TEXT(" / ")+Num(M.Cities.Num()),21,Ally,1);
	Label(800,554,Stories::Ending(M),22,Paper,1);
	RealmButton(515,620,274,65,TEXT("새 게임"),RA::NewRun,0,0,0,true,true);
	RealmButton(811,620,274,65,TEXT("타이틀"),RA::Title);
}

bool AEWFrontierHUD::RealmSystemInput(FKey Key,TOptional<FVector2D> Pointer)
{
	const auto& M=Board->Realm.GetValue();
	const bool Modal=bRealmSettings || RealmConfirm!=RA::Cancel || M.Title || bRealmFinish;
	if (Key==EKeys::Escape || (Modal && Key==EKeys::RightMouseButton))
	{
		if (RealmConfirm!=RA::Cancel) RealmConfirm=RA::Cancel;
		else if (bRealmSettings) bRealmSettings=false;
		else if (M.Title || (M.Phase==ERoundStage::Manage && RealmUI.Page==RP::Map)) bRealmSettings=true;
		else return Modal;
		CancelMapPress();
		bMiniDrag=false;
		RealmUI.Targets.Reset();
		return true;
	}
	if (Key!=EKeys::LeftMouseButton) return Modal;
	float X,Y;
	if (Pointer) Mouse=*Pointer;
	else if (PlayerOwner->GetMousePosition(X,Y)) Mouse={(X-Left)/Scale,(Y-Top)/Scale};
	const int Index=RealmUI.HitIndex(Mouse);
	if (Index<0) return Modal;
	const auto Hit=RealmUI.Targets[Index];
	auto Action=Hit.Action;
	if (Action==RA::Confirm) Action=RealmConfirm;
	else if (Action==RA::Quit || (Action==RA::Restart && bRealmSettings) || (Action==RA::Title && !bRealmFinish))
	{
		RealmConfirm=Action;
		RealmUI.Targets.Reset();
		return true;
	}
	switch (Action)
	{
	case RA::NewRun: RealmNewGame(false); break;
	case RA::Restart: if (!bRealmSettings) return false; RealmNewGame(false); break;
	case RA::Title: RealmNewGame(true); break;
	case RA::Settings:
		CancelMapPress();
		bMiniDrag=false;
		bRealmSettings=true;
		bRealmKeys=false;
		break;
	case RA::Cancel:
		if (RealmConfirm!=RA::Cancel) RealmConfirm=RA::Cancel;
		else bRealmSettings=false;
		break;
	case RA::Controls: bRealmKeys=!bRealmKeys; break;
	case RA::Volume:
		RealmVolume=FMath::Clamp(RealmVolume+Hit.A,0,10);
		if (IsValid(TownPlayer)) TownPlayer->SetVolumeMultiplier(RealmVolume*.125f);
		break;
	case RA::Sensitivity: RealmSensitivity=FMath::Clamp(RealmSensitivity+Hit.A,5,20); break;
	case RA::Resolution:
		PlayerOwner->ConsoleCommand(FString::Printf(TEXT("r.SetRes %dx%dw"),Hit.A,Hit.A*9/16));
		break;
	case RA::Quit: UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false); break;
	case RA::Finish: bRealmFinish=true; break;
	default: return Modal;
	}
	RealmUI.Targets.Reset();
	return true;
}
