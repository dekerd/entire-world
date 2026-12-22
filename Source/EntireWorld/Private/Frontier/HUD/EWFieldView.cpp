#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

using namespace EW::Frontier;

namespace
{
// The existing UI atlases are opaque. Key the navy backing once into transient
// render textures for the field; cards and source assets keep their old material.
UTexture2D* KeyForField(UTexture2D* Source)
{
	if (!Source || Source->GetPixelFormat()!=PF_B8G8R8A8 || Source->GetNumMips()!=1) return nullptr;
	const int W=Source->GetSizeX(),H=Source->GetSizeY();
	void* Levels[2]{};
	Source->GetMipData(0,Levels);
	if (!Levels[0]) return nullptr;
	const auto* Src=static_cast<const FColor*>(Levels[0]);
	auto* Tex=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
	Tex->SRGB=true;
	auto& Pixels=Tex->GetPlatformData()->Mips[0].BulkData;
	auto* Dst=static_cast<FColor*>(Pixels.Lock(LOCK_READ_WRITE));
	for (int I=0;I<W*H;++I)
	{
		const FColor C=Src[I];
		const int Delta=FMath::Max3(FMath::Abs(int(C.R)-3),FMath::Abs(int(C.G)-17),FMath::Abs(int(C.B)-57));
		Dst[I]=C;
		Dst[I].A=uint8(FMath::Clamp((Delta-13)*15,0,255));
	}
	Pixels.Unlock();
	FMemory::Free(Levels[0]);
	Tex->UpdateResource();
	return Tex;
}

UTexture2D* FootShadow()
{
	constexpr int N=64;
	auto* Tex=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8);
	auto& Pixels=Tex->GetPlatformData()->Mips[0].BulkData;
	auto* Dst=static_cast<FColor*>(Pixels.Lock(LOCK_READ_WRITE));
	for (int Y=0;Y<N;++Y) for (int X=0;X<N;++X)
	{
		const float Radius=FVector2D(X-31.5,Y-31.5).SizeSquared()/1024;
		Dst[X+N*Y]=FColor(23,16,9,uint8(178*FMath::Square(FMath::Max(0.f,1-Radius))));
	}
	Pixels.Unlock();
	Tex->UpdateResource();
	return Tex;
}
}

void AEWFrontierHUD::DrawSoldier(int Id,float X,float Y,float Height,bool Reverse,float Flash)
{
	using namespace EW::Frontier::HUD;
	if (LegendaryArt(Id)) { AtlasSprite(Id,X,Y,Height*1.34f,Height,Reverse,Flash,true); return; }
	const bool Special=Id>=CompanyArtStart;
	const int Page=BodySheet(Id);
	const bool Beast=Id>=CompanyArt(ECompany::BriarBoar) && Id<=CompanyArt(ECompany::MistStag);
	const bool School=Id>=CompanyArt(ECompany::Astronomer) && Id<=CompanyArt(ECompany::Riftblade);
	const bool Expansion=Id>=CompanyArt(ECompany::Priest) && Id<=CompanyArt(ECompany::Hunter);
	if (Special && Id>CompanyArt(ECompany::Warlord)) return;
	if (!Special && (!FieldSheets.IsValidIndex(Page) || !FieldSheets[Page])) { UnitCard(Id,X,Y-Height/2,Height,Gold); return; }
	UTexture2D* Atlas=Beast ? WildsArt.Get() : School ? SchoolsArt.Get() : Expansion ? FellowshipArt.Get() : Special ? CompaniesArt.Get() : FieldSheets[Page].Get();
	if (!Atlas) return;
	const auto Tile=Special ? CompanyTiles[Id-CompanyArtStart] : BodyTiles[Id-UnitArtStart];
	const auto Size=Special ? FIntPoint(Atlas->GetSizeX(),Atlas->GetSizeY()) : BodySheetSizes[Page];
	const float W=Tile.Right-Tile.Left,H=Tile.Bottom-Tile.Top;
	const float Width=W*Height/H;
	const float L=Left+(X-Width*.5f)*Scale,TopY=Top+(Y-Height)*Scale;
	const float U=float(Reverse ? Tile.Right : Tile.Left)/Size.X;
	const float DU=(Reverse ? -W : W)/Size.X;
	DrawTexture(Atlas,L,TopY,Width*Scale,Height*Scale,U,float(Tile.Top)/Size.Y,DU,H/Size.Y);
	if (Flash>0) DrawTexture(Atlas,L,TopY,Width*Scale,Height*Scale,U,float(Tile.Top)/Size.Y,
		DU,H/Size.Y,FLinearColor(1,.58f,.23f,Flash*5.f),BLEND_Additive);
}

void AEWFrontierHUD::DrawField(const HUD::FFieldView& V)
{
	using namespace EW::Frontier::HUD;
	if (FieldSheets.IsEmpty())
	{
		for (const auto& Sheet : BodySheets) FieldSheets.Add(KeyForField(Sheet));
		FieldSheets.Add(FootShadow());
	}
	const bool Placing=Board->Realm && Board->Realm->DisplayBattle().Battle.Stage==ERoundStage::Draft;
	auto ScreenAt=[&](FVector2D Pos)
	{
		if (Board->Realm) return FRealmField::Project(Pos);
		FVector2D P;
		PlayerOwner->ProjectWorldLocationToScreen(AEWFrontierBoard::FieldPoint(Pos),P,true);
		return (P-FVector2D(Left,Top))/Scale;
	};
	auto Oval=[&](float X,float Y,float W,float H,FLinearColor Tint,float Thickness)
	{
		for (int I=0;I<28;++I)
		{
			const float A=I*UE_TWO_PI/28,B=(I+1)*UE_TWO_PI/28;
			Line(X+W*FMath::Cos(A),Y+H*FMath::Sin(A),X+W*FMath::Cos(B),Y+H*FMath::Sin(B),Tint,Thickness);
		}
	};
	// Map the outcrop along the northern edge of field.png to the two collision sites.
	if (Board->Realm && FieldArt)
	{
		static const FVector2D Rim[]={{830,114},{844,79},{863,69},{880,56},{904,51},{934,38},{957,41},
			{978,48},{987,74},{1013,66},{1038,73},{1052,100},{1052,118},{994,133},{897,125}};
		const FVector2D Pivot(942,91),AtlasSize(1672,941);
		const auto& Realm=Board->Realm.GetValue();
		const int Site=Realm.Engagement().Site;
		const int Shrine=Realm.Sites.IsValidIndex(Site) ? Realm.Sites[Site].RelicCity : INDEX_NONE;
		const int ShrineFamily=Realm.Cities.IsValidIndex(Shrine) ? Realm.Cities[Shrine].Family : INDEX_NONE;
		const auto Tint=!V.DayBattle ? FLinearColor(.39f,.46f,.68f) : ShrineFamily==1 ? FLinearColor(.36f,.62f,1.4f) :
			ShrineFamily==2 ? FLinearColor(1.f,.71f,.52f) : FLinearColor::White;
		TArray<FCanvasUVTri> Rocks;
		for (int Side:{-1,1})
		{
			const auto P=ScreenAt(FBattlefront::Boulder(Side));
			DrawTexture(FieldSheets.Last(),Left+(P.X-82)*Scale,Top+(P.Y-27)*Scale,180*Scale,82*Scale,0,0,1,1);
			const auto Point=[&](FVector2D UV)
			{
				return FVector2D(Left,Top)+(P+(UV-Pivot)*FVector2D(.61,.78))*Scale;
			};
			for (int I=0;I<UE_ARRAY_COUNT(Rim);++I)
			{
				const auto A=Rim[I],B=Rim[(I+1)%UE_ARRAY_COUNT(Rim)];
				auto& T=Rocks.AddDefaulted_GetRef();
				T.V0_Pos=Point(Pivot); T.V1_Pos=Point(A); T.V2_Pos=Point(B);
				T.V0_UV=Pivot/AtlasSize; T.V1_UV=A/AtlasSize; T.V2_UV=B/AtlasSize;
				T.V0_Color=T.V1_Color=T.V2_Color=Tint;
			}
		}
		Canvas->K2_DrawTriangle(FieldArt,MoveTemp(Rocks));
	}
	Fade(0,0,1600,166,Ink(0x0b111b,.82f),Mist);
	Fade(0,686,1600,214,Mist,Ink(0x090f18,.96f));
	TArray<int,TInlineAllocator<16>> Order;
	TArray<FVector2D,TInlineAllocator<16>> Positions;
	for (int I=0;I<V.Units.Num();++I)
	{
		Order.Add(I);
		Positions.Add(ScreenAt(V.Units[I].At()));
	}
	const FFrontUnit* Hovered=nullptr;
	int HoverSlot=INDEX_NONE;
	if (Board->Realm && Mouse.Y>=789 && Mouse.Y<=874)
	{
		for (int I=0;I<FBattlefront::Slots;++I)
			if (V.Roster[I].Initial && FMath::Abs(Mouse.X-(506+84*I))<=39) HoverSlot=I;
	}
	if (Board->Realm)
	{
		const auto& Battle=Board->Realm->DisplayBattle().Battle;
		if (Battle.Stage!=ERoundStage::Report) AtlasEffects(Battle);
		// A deployment drag recalculates links from the proposed formation. The fight locks those slots.
		const auto Preview=Placing ? Battle.PlanTactics() : TArray<FCityTactic>{};
		const auto& Links=Placing ? Preview : Battle.Tactics;
		for (const auto& Link:Links)
		{
			using Skill=ECitySkill;
			if (Link.Done && !Placing) continue;
			const int I=Battle.UnitAtSlot(Link.Allied,Link.Source);
			if (!Positions.IsValidIndex(I)) continue;
			const auto A=Positions[I];
			const auto& U=V.Units[I];
			const bool Gaze=Link.Skill==Skill::Sway;
			const int J=Battle.UnitAtSlot(Gaze ? !Link.Allied : Link.Allied,Link.Target);
			const auto Tint=Link.Skill==Skill::Flank ? (Link.Done ? Enemy : Gold) :
				Gaze ? Ink(0xe9a8ff) : Link.Skill==Skill::Echo ? Ink(0x9deaff) : Ink(0xffad57);
			auto Trail=[&](FVector2D Start,FVector2D End)
			{
				const int Steps=FMath::Clamp(FMath::RoundToInt((End-Start).Size()/18.),1,60);
				for (int K=0;K<Steps;++K)
				{
					const auto L=Start+(End-Start)*(double(K)/Steps);
					const auto R=Start+(End-Start)*((K+.64)/Steps);
					Line(L.X,L.Y,R.X,R.Y,Dark,4);
					Line(L.X,L.Y,R.X,R.Y,Tint,2);
				}
			};
			if (Link.Skill==Skill::Flank)
			{
				const auto Gate=ScreenAt(Link.Point);
				if (!Placing && (U.Friendly() ? U.X>FBattlefront::Length*.5f : U.X<FBattlefront::Length*.5f)) continue;
				Trail(A,Gate);
				const auto Limit=ScreenAt(Link.Point-FVector2D(0,Link.Wing*FCityTactic::LaneWidth));
				Line(Gate.X,Gate.Y,Limit.X,Limit.Y,Tint,3);
				const float Center=(Gate.Y+Limit.Y)*.5f;
				Plate(Gate.X-47,Center-14,94,28,Base,Tint,5);
				Label(Gate.X,Center,Link.Done ? TEXT("길목 차단") : Link.Triggered ? TEXT("돌파") : TEXT("측면 진입"),18,Tint,1);
				continue;
			}
			if (Gaze && J==INDEX_NONE)
			{
				if (Placing)
				{
					const auto Edge=ScreenAt(U.At()+FVector2D((Link.Allied ? 1 : -1)*FCityTactic::GazeReach,0));
					Trail(A,Edge);
					Gem(Edge.X,Edge.Y,7,Tint);
				}
				continue;
			}
			if (!Link.Triggered && !Positions.IsValidIndex(J)) continue;
			const auto B=Gaze || !Link.Triggered ? Positions[J] : ScreenAt(Link.Point);
			if (Gaze)
			{
				const auto Sight=B-FVector2D(0,53);
				const auto Start=A-FVector2D(0,58);
				Line(Start.X,Start.Y,Sight.X,Sight.Y,Ink(0xb358ff,.65f),6);
				Line(Start.X,Start.Y,Sight.X,Sight.Y,Tint,2);
				Oval(Sight.X,Sight.Y,27,16,Tint,3);
				Disc(Sight.X,Sight.Y,7,Tint);
				if (!Placing) Meter(A.X-32,A.Y+30,64,6,Link.Triggered ?
					Link.Remaining/FCityTactic::TurnTime : 1.f-Link.Remaining/U.Stats.GazeDuration(),Tint);
				continue;
			}
			Trail(A,B);
			if (Link.Triggered)
			{
				const bool Echo=Link.Skill==Skill::Echo;
				const double Radius=Echo ? (Link.Radius>0 ? Link.Radius : FCityTactic::EchoReach) : 53.;
				const auto R=ScreenAt(Link.Point+FVector2D(Radius,Radius))-B;
				Oval(B.X,B.Y,R.X,R.Y,Tint,2.5f);
				const float T=1.f-Link.Remaining/(Echo ? FCityTactic::EchoWait : U.Stats.AshDelay());
				Oval(B.X,B.Y,R.X*T,R.Y*T,Tint,2);
				Gem(B.X,B.Y,5+T*6,Tint);
			}
			else
			{
				Oval(B.X,B.Y,43,23,Tint,2);
				Gem(B.X+34,B.Y-14,8,Tint);
			}
		}
		for (int I:Order)
		{
			const auto& U=V.Units[I];
			const bool Moon=U.Stats.Skill==ECitySkill::Moonfall;
			const bool OverCard=U.Friendly() && U.Slot==HoverSlot && HoverSlot>=0;
			const bool Hover=OverCard || FBox2D(Positions[I]-FVector2D(37,90),Positions[I]+FVector2D(37,26)).IsInsideOrOn(Mouse);
			const bool Selected=Placing && ((U.Friendly() && RealmUI.DeploySlot==U.Slot) || Hover);
			if (Hover || (Selected && !Hovered)) Hovered=&U;
			if (U.Stats.Skill>=ECitySkill::Flank && U.Stats.Skill<=ECitySkill::Sway) continue;
			if (!Selected && (!Moon || Placing || U.Cooldown>1.8f)) continue;
			const int J=Battle.TargetFor(U);
			if (J<0) continue;
			const auto A=Positions[I],B=Positions[J];
			const auto Mark=U.Friendly() ? Ally : Enemy;
			if (U.Stats.Skill==ECitySkill::Hold)
			{
				const double Reach=U.Stats.CoverReach();
				const auto Rim=ScreenAt(U.At()+FVector2D(Reach,Reach));
				Oval(A.X,A.Y,Rim.X-A.X,Rim.Y-A.Y,Mark,1.5f);
			}
			if (Placing && (Battle.OpeningOrder().Commands(U) ||
				(U.Friendly() && U.Slot==RealmUI.OpeningSlot) || (!U.Friendly() && RealmUI.OpeningSlot>=0))) continue;
			Line(A.X,A.Y,B.X,B.Y,Mark,1.5f);
			if (Moon)
			{
				const auto Rim=ScreenAt(V.Units[J].At()+FVector2D(FUnitProfile::MoonRadius,FUnitProfile::MoonRadius));
				Oval(B.X,B.Y,Rim.X-B.X,Rim.Y-B.Y,Mark,2);
			}
		}
	}
	Order.Sort([&](int A,int B){return V.Units[A].Y<V.Units[B].Y;});
	const bool CanOrder=Placing && Board->Realm->DisplayBattle().Battle.HasOpeningChoice();
	for (int I : Order)
	{
		const auto& U=V.Units[I];
		const auto P=Positions[I];
		const float Perspective=1+U.Y*.00024f;
		const auto Team=U.Friendly() ? Ally : Enemy;
		if (U.Chilled>0) Oval(P.X,P.Y,39*Perspective,18*Perspective,Ink(0x5ddcff,.94f),3);
		if (U.ChargingSlam() || (U.Company==ECompany::Warlord && U.Swing>0))
		{
			const auto Radius=ScreenAt(U.At()+FVector2D(FFrontUnit::SlamRadius,FFrontUnit::SlamRadius))-P;
			const bool Slam=U.Swing>0;
			const float Progress=Slam ? U.Swing/.25f : 1-U.Cooldown/FFrontUnit::Windup;
			Oval(P.X,P.Y,Radius.X,Radius.Y,Ink(0xf32a23,.77f),3+Progress*2);
			const float Arc=Slam ? 1-Progress*.35f : Progress;
			Oval(P.X,P.Y,Radius.X*Arc,Radius.Y*Arc,Ink(Slam ? 0xffda91 : 0xff8452,.95f),2+4*Progress);
		}
		if (HoverSlot>=0 && U.Friendly() && HoverSlot==U.Slot) Oval(P.X,P.Y,44,20,Gold,3);
		if (Placing && U.Friendly())
		{
			RealmButton(P.X-37,P.Y-90,74,116,{},ERealmAction::Position,U.Slot,1);
			if (RealmUI.DeploySlot==U.Slot || RealmUI.OpeningSlot==U.Slot || RealmUI.Targets.Last().Bounds.IsInside(Mouse))
				Oval(P.X,P.Y,39,16,Gold,3);
		}
		else if (CanOrder) RealmButton(P.X-37,P.Y-90,74,116,{},ERealmAction::FirstTarget,U.Slot);
		const float R=32*Perspective;
		DrawTexture(FieldSheets.Last(),Left+(P.X-41)*Scale,Top+(P.Y-28)*Scale,108*Scale,48*Scale,0,0,1,1);
		Oval(P.X,P.Y,R,13*Perspective,Ink(0x22190d,.75f),3);
		Oval(P.X,P.Y,R,13*Perspective,Team,1.6f);
	}
	if (Board->Realm) DrawOpening(Board->Realm->DisplayBattle().Battle);
	for (int I : Order)
	{
		const auto& U=V.Units[I];
		const auto P=Positions[I];
		const float Step=U.Moving ? FMath::Abs(FMath::Sin(U.Distance*.103f)) : 0;
		const float Hit=FMath::Sin(U.Swing*UE_PI/.25f);
		const bool LeftFacing=U.Turned==U.Friendly();
		const float Side=LeftFacing ? -1.f : 1.f;
		const float X=P.X+Side*(Hit*12-U.Flash*29);
		const float H=(U.Company==ECompany::Warlord ? 141 : U.Kind==ERaidKind::Breakers ? 106 : 87)*(1+U.Y*.00024f);
		const int Origin=U.Friendly() ? U.Origin : U.EnemyFamily;
		const int Family=Board->Realm && Board->Realm->Cities.IsValidIndex(Origin) ? Board->Realm->Cities[Origin].Family : Origin;
		const int Art=U.Company!=ECompany::Regular ? CompanyArt(U.Company) : Family>=0 ? UnitArt(Family,U.Tier,U.Company,U.Stats.School) : RaidArt(U.Kind);
		if (U.Moving)
		{
			for (int J=0;J<3;++J)
			{
				const float A=FMath::Fmod(U.Distance*.018f+J/3.f,1.f);
				Gem(P.X-Side*(17+A*20),P.Y-3-9*A,4*A,Ink(0xffdfaa,.48f*(1-A)));
			}
		}
		DrawSoldier(Art,X,P.Y-3-Step*4,H,LeftFacing,U.Flash);
	}
	for (int I : Order)
	{
		const auto& U=V.Units[I];
		const auto P=Positions[I];
		const auto Team=U.Friendly() ? Ally : Enemy;
		const float X=P.X,Y=P.Y+9;
		if (U.Company==ECompany::Warlord)
		{
			Plate(X-56,Y-11,112,25,Red,Gold,6);
			Label(X,Y+1,TEXT("잿빛 군주"),18,Gold,1);
			Meter(X-54,Y+15,108,7,float(U.HP)/U.Stats.Health,Enemy);
			continue;
		}
		Plate(X-20,Y-12,40,24,U.Friendly() ? Ink(0x103d43) : Ink(0x541b21),Team,6);
		Label(X,Y,Num(U.Count()),18,Paper,1);
		Rect(X-20,Y+11,40,6,Dark);
		Rect(X-19,Y+12,38.f*U.HP/(U.Initial*U.Stats.Health),4,Team);
		if (!Placing && U.Stats.Skill==ECitySkill::Moonfall)
		{
			const float Charge=FMath::Clamp(1.f-U.Cooldown/U.Stats.AttackSeconds(),0.f,1.f);
			Meter(X-22,Y+20,44,5,Charge,Ink(0xcbb7ff));
		}
	}
	TArray<FBox2D,TInlineAllocator<48>> Labels;
	for (int I : Order)
	{
		const auto P=Positions[I];
		const double HalfWidth=V.Units[I].Company==ECompany::Warlord ? 56. : 20.;
		Labels.Emplace(P-FVector2D(HalfWidth,4),P+FVector2D(HalfWidth,27));
	}
	for (const auto& Hit : V.Strikes)
	{
		const auto A=ScreenAt(Hit.From)-FVector2D(0,59);
		const auto B=ScreenAt(Hit.To)-FVector2D(0,54);
		if (Hit.Warp)
		{
			const float FadeOut=FMath::Clamp(1.f-Hit.Age/.55f,0.f,1.f);
			for (auto Point:{A,B})
			{
				if (Hit.Company==ECompany::MistStag)
				{
					for (int J=0;J<8;++J)
						Disc(Point.X+FMath::Sin(2.7f*J+Hit.Age*4)*40,Point.Y+43-J*7-Hit.Age*72,
							(10+J*2)*FadeOut,Ink(J%2 ? 0x95ffdf : 0xe6ffff,FadeOut*.37f));
					continue;
				}
				Oval(Point.X,Point.Y+48,50*FadeOut,20*FadeOut,Ink(0x68fff6,FadeOut),3);
				for (int J=0;J<13;++J)
				{
					const double Offset=FMath::Sin(J*3.87+Hit.Age*32)*42;
					Rect(Point.X+Offset*FadeOut-26,Point.Y+38-J*6,20+(J*17)%47,2+J%4,
						Ink(J%3 ? 0x4bffef : 0xf3eaff,FadeOut*.84f));
				}
			}
			continue;
		}
		if (Hit.Shared && Hit.Age<.32f)
		{
			Line(A.X,A.Y,B.X,B.Y,Ink(0xffd075,.9f-Hit.Age*2.7f),4);
			Oval(B.X,B.Y,35,43,Ink(0xffda85,.96f-3*Hit.Age),3);
		}
		const auto Color=Hit.Shared ? Gold : Hit.Skill==ECitySkill::Sway ? Ink(0xf79eff) :
			Hit.Skill==ECitySkill::Echo ? Ink(0x9deaff) : Hit.Skill==ECitySkill::Rekindle ? Ink(0xffad57) :
			Hit.Restored ? Ink(0x85ff9c) : Hit.Allied ? Ally : Enemy;
		if (Hit.Skill==ECitySkill::Sway || Hit.Skill==ECitySkill::Echo)
			Oval(B.X,B.Y,18+Hit.Age*87,25+Hit.Age*49,Color,2);
		if (Hit.Skill==ECitySkill::Flank) Oval(B.X,B.Y-42,17+Hit.Age*33,13,Gold,3);
		if (Hit.Thorns && Hit.Age<.24f)
		{
			for (int J=-2;J<=2;++J)
			{
				const auto Tip=B+FVector2D(J*8,-FMath::Abs(J)*6);
				Line(A.X,A.Y,Tip.X,Tip.Y,Ink(0xff9345,1.f-Hit.Age*4.f),3);
			}
		}
		if (Hit.Company==ECompany::StormHawk && Hit.Age<.25f)
		{
			FVector2D Prev=A;
			const auto Side=FVector2D(B.Y-A.Y,A.X-B.X).GetSafeNormal();
			for (int K=1;K<=8;++K)
			{
				const auto P=FMath::Lerp(A,B,K/8.)+Side*(K==8 ? 0. : (K%2 ? 7. : -7.));
				Line(Prev.X,Prev.Y,P.X,P.Y,Ink(0x52acff,.6f-Hit.Age*2.2f),8);
				Line(Prev.X,Prev.Y,P.X,P.Y,Ink(0xfff3a3,1.f-Hit.Age*3.8f),2);
				Prev=P;
			}
		}
		else if (Hit.Ranged && Hit.Age<.2f)
		{
			const bool Bomb=Hit.Company==ECompany::Alchemist;
			const auto Trail=Hit.Restored ? 0x58ed95 : Hit.Skill==ECitySkill::Moonfall ? 0xcbb7ff : Bomb ? 0xff9245 : Hit.Company==ECompany::Ranger ? 0xabed64 :
				Hit.Company==ECompany::Medium ? 0xe481ff : Hit.Company==ECompany::Astronomer ? 0x5d8aff :
				Hit.Company==ECompany::Priest ? 0xffdc73 : 0x60d4ff;
			Line(A.X,A.Y,B.X,B.Y,Ink(Trail,.56f),7);
			if (Bomb) Disc(B.X,B.Y,10+Hit.Age*170,Ink(0xff6b23,.55f-2.5f*Hit.Age));
			if (Hit.Skill==ECitySkill::Moonfall) Oval(B.X,B.Y,22+Hit.Age*90,38+Hit.Age*80,Ink(0xd8ceff),3);
			Line(A.X,A.Y,B.X,B.Y,Paper,2);
		}
		if (Hit.Blocked && Hit.Age<.2f) Disc(B.X,B.Y,34,Ink(0x70bfff,.55f-2.5f*Hit.Age));
		if (Hit.Skill==ECitySkill::Crush && Hit.Age<.25f) Oval(B.X,B.Y+48,20+Hit.Age*160,6+Hit.Age*75,Gold,3);
		if (Hit.Restored && Hit.Age<.3f)
		{
			Line(B.X-9,B.Y,B.X+9,B.Y,Color,5);
			Line(B.X,B.Y-9,B.X,B.Y+9,Color,5);
		}
		else if (Hit.Age<.2f)
		{
			const auto Point=Hit.Ranged ? B : (A+B)*.5;
			Gem(Point.X,Point.Y,9-Hit.Age*38,Paper);
			for (int K=0;K<7;++K)
			{
				const FVector2D D(FMath::Cos(K*.898),FMath::Sin(K*.898));
				const auto Start=Point+D*(5+Hit.Age*110);
				const auto End=Start+D*(13-Hit.Age*53);
				Line(Start.X,Start.Y,End.X,End.Y,Gold,2);
			}
		}
		// Reserve the entire ascent, including wide healing numbers. The top of
		// the battlefield belongs to the score and the command / spell message.
		FString Amount=Hit.Restored ? TEXT("+")+Num(Hit.Restored) : TEXT("-")+Num(Hit.Damage);
		if (Hit.Skill==ECitySkill::Rekindle) Amount+=TEXT("명");
		const double Half=LabelWidth(Amount,19)*.5+3;
		const double Side=Hit.Allied ? 1. : -1.;
		const double Baseline=FMath::Max(B.Y-42.,Board->Realm ? 212. : 40.);
		for (int K=0;K<22;++K)
		{
			const int Step=K%11;
			const double Offset=Step%2 ? (Step+1)/2 : -Step/2;
			const FVector2D Anchor(B.X+Side*Offset*(Half+23),Baseline+56*(K/11));
			if (Anchor.X<Half || Anchor.X>1600-Half || Anchor.Y>757) continue;
			const FBox2D Area(Anchor-FVector2D(Half,37),Anchor+FVector2D(Half,11));
			if (Labels.ContainsByPredicate([&](const FBox2D& Other){ return Area.Intersect(Other); })) continue;
			Labels.Add(Area);
			Label(Anchor.X,Anchor.Y-Hit.Age*46,Amount,19,Color,1);
			break;
		}
	}

	if (Hovered && Board->Realm && Board->Realm->NoticeTime<=0 && Board->Realm->Engagement().PowerFlash<=0 && RealmUI.Hover.Ready)
	{
		const auto& U=*Hovered;
		const int City=U.Friendly() ? U.Origin : U.EnemyFamily;
		const auto& M=Board->Realm.GetValue();
		FString Name,Skill;
		if (U.Company>=ECompany::Ranger && U.Company<=ECompany::MistStag)
		{
			const auto& Info=M.CompanyInfo(U.Company);
			Name=Info.Name;
			Skill=Info.Skill;
		}
		else if (U.Company==ECompany::Wolf) Name=TEXT("잿빛 늑대");
		else if (U.Company==ECompany::Warlord) { Name=TEXT("잿빛 군주"); Skill=TEXT("붉은 원 안의 부대를 함께 공격"); }
		else if (M.Cities.IsValidIndex(City))
		{
			Name=M.Cities[City].Name+TEXT("   ·   ")+M.UnitName(City,U.Tier,U.Company,U.Stats.School);
			Skill=U.Stats.Specialty();
			if (Placing && U.Stats.Skill==ECitySkill::Hook)
			{
				const auto& Field=M.DisplayBattle().Battle;
				const int J=Field.HookTarget(U);
				if (J<0) Skill=TEXT("꼬리손   ·   가장 큰 한 부대만 줄을 잡습니다. 동수면 앞 칸이 우선입니다");
				else
				{
					const auto& Other=Field.Units[J];
					const int Pull=FBattlefront::HookDirection(U,Other);
					const auto Action=Pull>0 ? TEXT("상대를 당김") : Pull<0 ? TEXT("이 부대가 끌려감") :
						U.Count()==Other.HookWeight() ? TEXT("동수라 양쪽 모두 제자리") : TEXT("끌어올 수 없음");
					Skill=FString::Printf(TEXT("현재 가장 먼 적과 %d 대 %d   ·   %s"),U.Count(),Other.HookWeight(),Action);
				}
			}
		}
		else Name=FMatch::UnitName(U.Kind);
		const auto Team=U.Friendly() ? Ally : Enemy;
		const FString Detail=Name+TEXT("     ")+Num(U.Count())+TEXT(" / ")+Num(U.Initial);
		const float W=FMath::Clamp(LabelWidth(Detail,20)+LabelWidth(Skill,18)+98,388.f,1240.f);
		const float X=800-W*.5f;
		Plate(X,99,W,48,Base,Team,6);
		Label(X+25,123,Detail,20,Team);
		if (!Skill.IsEmpty()) Label(X+W-25,123,Skill,18,Paper,2);
	}
	// Fixed slot order survives deaths, just like the draft.
	Plate(284,780,1032,104,Ink(0x111928,.95f),Border,13);
	Label(378,817,V.DayBattle ? TEXT("직속 부대") : Board->Realm ? TEXT("방어군") : TEXT("연합군"),20,Ally,1);
	int Allies=0,Enemies=0;
	for (const auto& U:V.Units) if (U.Count()>0)
	{
		if (U.Friendly()) ++Allies;
		else ++Enemies;
	}
	Label(378,851,Board->Realm ? Num(Allies)+TEXT("부대") : Num(V.Allies),22,Paper,1);
	const bool Beast=V.Wildlife!=ECompany::Regular;
	Label(1222,817,V.Wildlife==ECompany::Wolf ? TEXT("잿빛 늑대") : Beast ? FRealm::CompanyInfo(V.Wildlife).Name : V.DayBattle ? TEXT("수비대") : TEXT("외부신 군단"),19,Enemy,1);
	Label(1222,851,Board->Realm ? Num(Enemies)+TEXT("부대") : Num(V.Enemies),22,Paper,1);
	for (int I=0;I<FBattlefront::Slots;++I)
	{
		const auto& Slot=V.Roster[I];
		const float X=506+84*I;
		Box(X-39,789,78,85,Well,Slot.Current>0 ? Border : Rule);
		if (!Slot.Initial)
		{
			if (!Board->Realm) Label(X,831,Num(I+1),17,Rule,1);
			continue;
		}
		if (HoverSlot==I) Box(X-39,789,78,85,Teal,Gold);
		if (Placing)
		{
			RealmButton(X-39,789,78,85,{},ERealmAction::Position,I);
			if (RealmUI.DeploySlot==I || RealmUI.OpeningSlot==I || RealmUI.Targets.Last().Bounds.IsInside(Mouse))
				Box(X-39,789,78,85,Teal,Gold);
		}
		DrawSoldier(Slot.Art,X-5,868,75,false,0);
		if (Slot.Current==0) Rect(X-38,790,76,83,Ink(0x0c1220,.7f));
		Plate(X-3,841,40,29,Base,Border,5);
		Label(X+17,855,Num(Slot.Current),19,Slot.Current ? Gold : Enemy,1);
	}
}
