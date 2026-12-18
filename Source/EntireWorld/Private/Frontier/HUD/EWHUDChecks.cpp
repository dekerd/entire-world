#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "EWFrontier.hpp"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "EW/Run/EWRunStateSubsystem.h"

using namespace EW::Frontier;

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::RunInputChecks()
{
	using namespace EW::Frontier::HUD;
	if (FParse::Param(FCommandLine::Get(),TEXT("EWSolenheimOrders")))
	{
		if (GetWorld()->GetTimeSeconds()<5.f) return;
		static int Step=0;
		if (Step>6) return;
		if (!Step)
		{
			GetGameInstance()->GetSubsystem<UEWRunStateSubsystem>()->AddResource(EEWResourceType::Gold,500);
			ExecuteOrder(EOrder::Pick,0,{});
		}
		else
		{
			const int Stage=Step==6 ? 1 : Step;
			ensure(Board->Session.View().Towns()[0].Population==Stage);
			Board->CheckCapitalStage(Stage);
			if (Step==5)
			{
				Deselect();
				Command(EKeys::LeftMouseButton,Screen(Board->Places[0])-FVector2D(0,106));
				ensure(CityOpen());
			}
			if (Step<=5)
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(TEXT("Capital")+Num(Stage)+TEXT(".png")),false,false);
			if (Step<5) Command(EKeys::Q);
			else if (Step==5) { Board->Restart(); Deselect(); }
			else UE_LOG(LogTemp,Display,TEXT("Solenheim population stages, wrapped tiles and restart verified"));
		}
		++Step;
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWBranfordOrders")))
	{
		const auto& M=Board->Session.View();
		static int Step=0;
		static double StartX=0;
		auto Click=[&](float X,float Y){ Command(EKeys::LeftMouseButton,FVector2D(X,Y)); };
		auto Shot=[&](FString Name){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(TEXT("Branford")+Name+TEXT(".png")),false,false); };
		const auto Center=FVector2D(Left,Top)+Screen(M.Towns()[0].At)*Scale;
		if (GetWorld()->GetTimeSeconds()<1.f || Step>=18) return;
		switch (Step)
		{
		case 0:
			Shot(TEXT("World"));
			ensure(ArtAtlas && ArtAtlas->GetResource());
			StartX=Board->Meridian;
			ensure(!BeginMapPress(FVector2D(Left,Top)+MiniCenter*Scale));
			ensure(BeginMapPress(Center));
			TrackMapPress(Center+FVector2D(104,20)*Scale,true);
			ensure(!bPanel);
			break;
		case 1:
			ensure(Board->Meridian<StartX-200 && !bPanel);
			ensure(BeginMapPress(Center));
			TrackMapPress(Center+FVector2D(1,1),true);
			ensure(CityOpen());
			break;
		case 2:
			ensure(!BeginMapPress(FVector2D(Left,Top)+FVector2D(1200,785)*Scale));
			Click(1150,712);
			ensure(CityOpen() && M.Leader().Id==1);
			break;
		case 3:
			Click(1180,839);
			ensure(Draft.Count==7 && M.Towns()[0].Guard==15);
			break;
		case 4:
			Shot(TEXT("Assign"));
			Click(1400,839);
			ensure(M.Leader().Retinue==11 && M.Deputy().Retinue==4 && M.Towns()[0].Guard==8);
			break;
		case 5:
			Click(1470,715);
			break;
		case 6:
			Click(1400,839);
			ensure(M.Leader().Retinue==10 && M.Towns()[0].Guard==9);
			Click(60,139);
			ensure(SideOpen() && Subject==ESubject::Hero && M.Leader().Id==0);
			break;
		case 7:
			Shot(TEXT("Hero"));
			ExecuteOrder(EOrder::Pick,0,{});
			break;
		case 8:
			Click(1110,659);
			GetGameInstance()->GetSubsystem<UEWRunStateSubsystem>()->AddResource(EEWResourceType::Gold,500);
			break;
		case 9: case 10: case 11: case 12: case 13:
		{
			const int Stage=Step-8;
			ensure(bManage && bPanorama && M.Towns()[0].Population==Stage && M.Towns()[0].Name==TEXT("브랜포드"));
			ensure(BranfordArt.Num()==5 && BranfordArt[Stage-1] && BranfordArt[Stage-1]->GetName()==TEXT("T_Branford_0")+Num(Stage));
			Shot(Num(Stage));
			if (Stage<5) Click(1030,735);
			break;
		}
		case 14:
			Click(435,744);
			ensure(!bPanorama);
			Board->Restart();
			Deselect();
			break;
		case 15:
			Click(1564,34);
			ensure(bHelp);
			break;
		case 16:
			Shot(TEXT("Help"));
			Click(975,654);
			ensure(!bHelp);
			break;
		case 17:
			ensure(M.Towns()[0].Population==1 && !bPanel);
			UE_LOG(LogTemp,Display,TEXT("Branford 1-5, pan vs click, selection, transfer and return verified"));
			break;
		}
		++Step;
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWLegionOrders")))
	{
		const auto& M=Board->Session.View();
		const auto& A=M.Encounter();
		static int Step=0;
		static float Now=0;
		auto Click=[&](float X,float Y){ Command(EKeys::LeftMouseButton,FVector2D(X,Y)); };
		if (!Step && GetWorld()->GetTimeSeconds()>1.f)
		{
			Command(EKeys::Two);
			ensure(M.Leader().Id==1);
			Command(EKeys::One);
			ExecuteOrder(EOrder::Pick,0,FVector2D::ZeroVector);
			++Step;
		}
		else if (Step==1)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionCity.png"),false,false);
			Click(1260,839);
			ensure(Draft.Count==15 && M.Towns()[0].Guard==15);
			Step=11;
		}
		else if (Step==11)
		{
			Click(1380,839);
			Step=1;
			ensure(M.Leader().Retinue>=19);
			ExecuteOrder(EOrder::Regroup,0,{});
			ExecuteOrder(EOrder::Regroup,0,{});
			ensure(M.Leader().Formation.Groups[2].Count>0);
			ExecuteOrder(EOrder::Travel,-1,M.Towns()[1].At);
			++Step;
		}
		else if (Step==2 && A.Stage==EStage::World && M.Map().Known(M.Towns()[1].At))
		{
			if (Subject!=ESubject::EnemyCity)
				ExecuteOrder(EOrder::InspectEnemy,1,{});
			else
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionEnemy.png"),false,false);
				Step=10;
			}
		}
		else if ((Step==2 || Step==10) && A.Stage==EStage::Formation)
		{
			Step=2;
			Now=M.Time();
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionFormation.png"),false,false);
			Click(800,610);
			Click(488,489);
			Click(800,834);
			ensure(M.Leader().Formation.Commander.Equals({148,389},.001) && A.Stage==EStage::Live);
			++Step;
		}
		else if (Step==3 && A.Stage==EStage::Live)
		{
			Click(370,820);
			ensure(Aim==0);
			++Step;
		}
		else if (Step==4 && A.Elapsed>.8f)
		{
			ensure(Aim==0 && M.Time()==Now);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionMagic.png"),false,false);
			const int Mana=A.Mana;
			Click(800,302);
			ensure(A.Mana==Mana-15);
			Command(EKeys::W);
			ensure(Aim==1);
			Command(EKeys::RightMouseButton);
			Click(1500,810);
			ensure(A.Speed==4);
			++Step;
		}
		else if (Step==5 && A.Stage==EStage::Live)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionCast.png"),false,false);
			++Step;
		}
		else if (Step==6 && A.Stage==EStage::Result)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("LegionResult.png"),false,false);
			Click(1310,826);
			ensure(M.Time()==Now && !A.Active() && M.Towns()[1].Friendly);
			UE_LOG(LogTemp,Display,TEXT("Legion orders, formation, live targeting and settlement verified"));
			++Step;
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFogOrders")))
	{
		const auto& M = Board->Session.View();
		static int Step = 0;
		if (Step==0 && GetWorld()->GetTimeSeconds()>1.f)
		{
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			++Step;
		}
		else if (Step==1)
		{
			ensure(M.Links().IsEmpty() && M.Marches().IsEmpty() && RouteLabel(M,0,6)==TEXT("서쪽"));
			Command(EKeys::LeftMouseButton,FVector2D(720,810));
			ensure(Draft.Destination==2 && RouteLabel(M,0,2)==TEXT("남동쪽"));
			++Step;
		}
		else if (Step==2)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FogOrders.png"),false,false);
			Command(EKeys::LeftMouseButton,FVector2D(1414,743));
			ensure(M.Marches().Num()==1 && M.Marches()[0].To==2 && !M.Map().Known(M.Towns()[2].At));
			Board->Session.Submit(EOrder::Pace,2);
			++Step;
		}
		else if (Step==3 && M.Time()>2.f && !M.Marches().IsEmpty())
		{
			Command(EKeys::LeftMouseButton,Screen(M.Location(M.Marches()[0])));
			ensure(SelectedColumn() && !M.Map().Known(M.Towns()[2].At));
			++Step;
		}
		else if (Step==4)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FogColumn.png"),false,false);
			Command(EKeys::E);
			ensure(SelectedColumn() && SelectedColumn()->Halted);
			Command(EKeys::LeftMouseButton,FVector2D(1564,110));
			++Step;
		}
		else if (Step==5 && M.UntilWave()<=9.f)
		{
			ensure(M.MainReport().IsSet() && M.MainReport()->From==INDEX_NONE && M.MainReport()->Troops==12);
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("InvasionNotice.png"),false,false);
			Command(EKeys::LeftMouseButton,Screen(M.Location(M.Marches()[0])));
			Command(EKeys::E);
			++Step;
		}
		else if (Step==6 && M.Adjacent(0,2))
		{
			ensure(M.BuiltRoads().IsEmpty() && RouteLabel(M,0,2)==M.Towns()[2].Name);
			UE_LOG(LogTemp,Display,TEXT("Fog dispatch, interception warning and discovery verified"));
			++Step;
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWMapOrders")))
	{
		const auto& M = Board->Session.View();
		const float T = GetWorld()->GetTimeSeconds();
		static int Step = 0;
		static FVector2D Before;
		const FVector2D Center(Board->Meridian,Board->CenterY);
		auto Key = [&](FKey K,EInputEvent Event)
		{
			PlayerOwner->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
		};
		if (T>.8f && Step==0)
		{
			ensure(!bPanel && Center.Equals(M.Towns()[0].At,1.));
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			ensure(bPanel);
			Key(EKeys::W,IE_Pressed);
			Key(EKeys::A,IE_Pressed);
			Before=Center;
			++Step;
		}
		else if (T>1.25f && Step==1)
		{
			ensure(Center.X<Before.X && Center.Y<Before.Y && M.Towns()[0].Fort==0 && M.Stock()==150);
			Key(EKeys::W,IE_Released);
			Key(EKeys::A,IE_Released);
			Key(EKeys::S,IE_Pressed);
			Key(EKeys::D,IE_Pressed);
			Before=Center;
			++Step;
		}
		else if (T>1.8f && Step==2)
		{
			ensure(Center.X>Before.X && Center.Y>Before.Y);
			Key(EKeys::S,IE_Released);
			Key(EKeys::D,IE_Released);
			Command(EKeys::LeftMouseButton,FVector2D(470,425));
			ensure(!bPanel);
			Command(EKeys::RightMouseButton,MiniCenter);
			Command(EKeys::LeftMouseButton,MiniCenter+FVector2D(60,-30));
			++Step;
		}
		else if (T>2.25f && Step==3)
		{
			ensure(Center.Equals(FVector2D(M.Towns()[0].At.X,0)+FVector2D(60,-30)*(FGlobe::Circumference/MiniWidth),1.) && M.Phase()==EPhase::Ready && !bPanel);
			Key(EKeys::Home,IE_Pressed);
			++Step;
		}
		else if (T>2.7f && Step==4)
		{
			Key(EKeys::Home,IE_Released);
			ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),1) && !bPanel);
			UE_LOG(LogTemp,Display,TEXT("Frontier camera, minimap and city dismissal verified"));
			++Step;
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWLineOrders")))
	{
		const auto& M = Board->Session.View();
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
			Command(EKeys::RightMouseButton,Screen(M.Towns()[1].At));
		if (M.Time()>5 && M.Time()<6.1f && !M.Towns()[0].Repeat.IsSet())
		{
			if (!bPanel) Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			else
			{
				ensure(Draft.Source==0 && Draft.Destination==1 && Draft.Count==10);
				Command(EKeys::LeftMouseButton,FVector2D(958,782));
				Command(EKeys::LeftMouseButton,FVector2D(1010,782));
				Command(EKeys::LeftMouseButton,FVector2D(1010,782));
				ensure(Draft.Count==3);
				Command(EKeys::LeftMouseButton,FVector2D(1414,800));
				ensure(M.Towns()[0].Repeat.IsSet() && M.Marches().Num()==1 && M.Marches()[0].Troops==3);
			}
		}
		if (M.Time()>6.1f && bPanel && M.Towns()[0].Repeat.IsSet())
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("AutoMuster.png"),false,false);
			const int Sent = M.Marches().Num();
			Command(EKeys::LeftMouseButton,FVector2D(1514,798));
			ensure(!M.Towns()[0].Repeat.IsSet() && Sent==M.Marches().Num());
			Command(EKeys::LeftMouseButton,FVector2D(1548,671));
		}
		static bool bField = false;
		if (!bField && M.Marches().ContainsByPredicate([](const FColumn& G){
			return G.Friendly && G.Combat==FColumn::ECombat::Field && G.Health()<G.MaxHealth();
		}))
		{
			bField = true;
			ensure(!M.Towns()[0].Besieged && !M.Towns()[1].Besieged);
			UE_LOG(LogTemp,Display,TEXT("Recruits trading blows on road at %.1fs"),M.Time());
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Frontline.png"),false,false);
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWGlobeOrders")))
	{
		const auto& M = Board->Session.View();
		const auto& West = M.Towns().Last();
		TArray<const FColumn*> Allies;
		for (const auto& G : M.Marches()) if (G.Friendly) Allies.Add(&G);
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
		{
			const auto Target = Screen(West.At);
			ensure(Target.X>0 && Target.X<Screen(M.Towns()[0].At).X);
			Command(EKeys::RightMouseButton,Target);
		}
		if (M.Time()>7 && M.Time()<10 && Allies.IsEmpty() && M.Leader().At.Equals(M.Leader().Goal,1.))
		{
			ensureMsgf(M.Adjacent(0,6) && FGlobe::Distance(M.Leader().At,West.At)<10.,TEXT("Scouting at %s expected %s"),*M.Leader().At.ToString(),*West.At.ToString());
			if (Subject==ESubject::EnemyCity) Command(EKeys::LeftMouseButton,FVector2D(1378,733));
			else if (Draft.Source<0) Command(EKeys::LeftMouseButton,Screen(West.At)+FVector2D(46,-10));
			else
			{
				Command(EKeys::LeftMouseButton,FVector2D(1414,743));
				ensure(Board->Session.Dispatch(6,2));
			}
		}
		if (Allies.Num()==2 && !Allies[0]->Halted && Allies[0]->Progress>.6)
		{
			const auto& G = *Allies[0];
			ensure(G.To==6 && M.Location(G).X>8000 && Screen(M.Location(G)).X<Screen(M.Towns()[0].At).X);
			const auto P = Screen(M.Location(G));
			Command(EKeys::LeftMouseButton,P);
			ensure(SelectedColumn()==Allies[1]);
			Command(EKeys::LeftMouseButton,P);
			ensure(SelectedColumn()==&G);
			Command(EKeys::E);
			ensure(G.Halted && !Allies[1]->Halted);
			UE_LOG(LogTemp,Display,TEXT("Globe crossing verified at %.1f"),M.Location(G).X);
		}
	}
	// Optional development smoke run through the same hit regions as player input.
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierOrders")))
	{
		auto& M = Board->Session.View();
		if (M.Phase()==EPhase::Ready && GetWorld()->GetTimeSeconds()>1)
		{
			if (Subject!=ESubject::Hero && !bPanel && GetWorld()->GetTimeSeconds()<1.25f)
			{
				Command(EKeys::LeftMouseButton,Screen(M.Leader().At));
				ensure(Subject==ESubject::Hero && M.Phase()==EPhase::Ready);
				return;
			}
			if (Subject==ESubject::Hero && bPanel)
			{
				if (GetWorld()->GetTimeSeconds()<1.25f) return;
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("HeroPanel.png"),false,false);
				Command(EKeys::LeftMouseButton,FVector2D(60,139));
				ensure(Subject==ESubject::Hero);
				Command(EKeys::LeftMouseButton,FVector2D(1564,110));
				ensure(!bPanel);
				return;
			}
			if (!bPanel)
			{
				if (GetWorld()->GetTimeSeconds()<1.6f) return;
				ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),1));
				Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
				ensure(bPanel);
				return;
			}
			ensure(Screen(M.Towns()[0].At).Equals(FVector2D(800,450),1));
			Command(EKeys::RightMouseButton,FVector2D(450,754));
			ensure(M.Phase()==EPhase::Ready);
			if (!bManage)
			{
				Command(EKeys::LeftMouseButton,FVector2D(816,673));
				ensure(bManage);
				return;
			}
			Command(EKeys::LeftMouseButton,FVector2D(1046,737));
			Command(EKeys::LeftMouseButton,FVector2D(450,754));
			ensure(CityOpen() && bManage && Draft.Source==0 && Draft.Destination==1 && M.Marches().IsEmpty());
			Command(EKeys::RightMouseButton,Screen(M.Towns()[1].At)-FVector2D(155,0));
		}
		if (M.Time()>4.f && M.Time()<5.2f && M.Map().Known(M.Towns()[1].At) && (!bPanel || bManage))
		{
			if (!bPanel) Command(EKeys::LeftMouseButton,Screen(M.Towns()[0].At));
			else
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MusterManage.png"),false,false);
				Command(EKeys::LeftMouseButton,FVector2D(666,673));
			}
			ensure(!bManage && Subject==ESubject::City);
			return;
		}
		static bool bStaged = false;
		if (M.Time()>5.2f && M.Marches().IsEmpty() && !M.Towns()[1].Friendly)
		{
			ensure(M.Map().Known(M.Towns()[1].At));
			if (Subject==ESubject::EnemyCity)
			{
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("EnemyCity.png"),false,false);
				Command(EKeys::LeftMouseButton,FVector2D(1378,733));
				ensure(Draft.Source==0 && Draft.Destination==1 && M.Marches().IsEmpty());
				bStaged = true;
				UE_LOG(LogTemp,Display,TEXT("Enemy inspection and explicit staging verified"));
			}
			else if (!bStaged)
			{
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("WaveOrders.png"),false,false);
				ensure(Draft.Source==0 && !M.Towns()[0].Repeat.IsSet());
				const int GoldBefore = M.Stock();
				Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At));
				ensure(Subject==ESubject::EnemyCity && SubjectId==1 && Draft.Source<0 && M.Chosen()==0);
				Command(EKeys::Q);
				Command(EKeys::B);
				ensure(M.Stock()==GoldBefore && M.Marches().IsEmpty());
			}
			else
			{
				if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ScoutDraft.png"),false,false);
				const int Count = 8;
				const int Available = M.Towns()[0].Guard;
				const int Adjustments = Draft.Count-Count;
				for (int I=0; I<Adjustments; ++I) Command(EKeys::LeftMouseButton,FVector2D(1010,782));
				ensure(Draft.Count==Count && Available>Count);
				Command(EKeys::LeftMouseButton,FVector2D(1414,743));
				ensure(M.Towns()[0].Guard==Available-Count && !M.Towns()[0].Repeat.IsSet());
				ensure(M.Marches().Num()==1 && M.Marches()[0].Troops==Count);
				Command(EKeys::RightMouseButton,Screen(M.Camps()[0].At));
			}
		}
		const auto* March = M.Marches().FindByPredicate([](const FColumn& G){return G.Friendly;});
		if (March && M.Time()>7.4f && M.Time()<8.9f && !March->Halted)
		{
			if (Subject!=ESubject::Column)
			{
				Command(EKeys::LeftMouseButton,Screen(M.Location(*March)));
				ensure(SelectedColumn()==March && !March->Halted);
				return;
			}
			Command(EKeys::LeftMouseButton,FVector2D(1400,732));
			ensure(March->Halted);
		}
		if (March && M.Time()>=8.9f && March->Halted)
		{
			if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ScoutHalted.png"),false,false);
			Command(EKeys::E);
			ensure(!March->Halted);
		}
		if (M.Towns()[1].Besieged && M.Towns()[1].Health<M.Towns()[1].MaxHealth() && FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")))
		{
			static bool bSiege = false;
			if (!bSiege)
			{
				bSiege = true;
				ensure(SelectedColumn() && SelectedColumn()->Attacking());
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("SiegePanel.png"),false,false);
			}
		}
		if (M.Time()>10 && M.Chosen()==0 && M.Towns()[1].Friendly)
		{
			Command(EKeys::LeftMouseButton,Screen(M.Towns()[1].At)+FVector2D(0,38));
			ensure(bPanel && Subject==ESubject::City && M.Chosen()==1);
			ensure(M.Towns()[0].Population==2 && M.BuiltRoads().Num()==1);
			ensure(M.Marches().IsEmpty());
			ensure(M.Leader().Gear==1 && !M.Map().Known(M.Towns()[3].At));
			UE_LOG(LogTemp,Display,TEXT("Frontier HUD scouting and manual dispatch verified"));
		}
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("EWFrontierPreview")) && GetWorld()->GetTimeSeconds()>13.f)
	{
		static bool bRequested = false;
		if (!bRequested)
		{
			bRequested = true;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Frontier.png"),false,false);
		}
	}
}
#endif
