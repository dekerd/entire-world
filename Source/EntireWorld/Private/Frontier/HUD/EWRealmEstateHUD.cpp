#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;

void AEWFrontierHUD::RealmEstateMarker(int Id,FVector2D At)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& S=M.Sites[Id];
	const auto Tint=S.City>=0 ? (M.Cities[S.City].Friendly ? Ally : Enemy) : S.Guards ? Enemy : Gold;
	const bool Hover=RealmUI.Site==Id || FVector2D::Distance(At,Mouse)<50;
	const float X=At.X,Y=At.Y-14;
	Disc(X,Y,26,Dark);
	Disc(X,Y,24,Hover ? Paper : Tint);
	Disc(X,Y,22,Hover ? Teal : Base);
	if (S.Kind==EEstate::Wheat)
	{
		Line(X,Y+15,X,Y-12,Gold,2);
		for (int D:{-1,1}) for (int J=0;J<3;++J)
			Line(X,Y+8-J*7,X+D*8,Y+1-J*7,Gold,4);
	}
	else if (S.Kind==EEstate::Mill)
	{
		for (int D:{-1,1})
		{
			Line(X+5*D,Y+14,X+2*D,Y-3,Paper,3);
			for (int V:{-1,1}) Line(X,Y-3,X+11*D,Y-3+10*V,Gold,4);
		}
		Disc(X,Y-3,3,Base);
	}
	else if (S.Kind==EEstate::Pasture)
	{
		// The horseshoe is legible at map scale and cannot be mistaken for a hero.
		for (int D:{-1,1})
		{
			Line(X+8*D,Y-13,X+12*D,Y+2,Gold,6);
			Line(X+12*D,Y+2,X+8*D,Y+10,Gold,6);
			Line(X+8*D,Y+10,X,Y+13,Gold,6);
			Line(X+5*D,Y-12,X+12*D,Y-13,Paper,4);
			Disc(X+10*D,Y-4,1.5,Dark);
			Disc(X+10*D,Y+6,1.5,Dark);
		}
	}
	else if (S.Kind==EEstate::Iron)
	{
		Line(X-11,Y+13,X+9,Y-11,Gold,5);
		Line(X-13,Y-11,X,Y-12,Muted,3);
		Line(X,Y-12,X+10,Y-4,Paper,6);
		Line(X+10,Y-4,X+13,Y+9,Muted,3);
	}
	else if (S.Kind==EEstate::Forge)
	{
		Line(X-10,Y+14,X+5,Y-8,Gold,5);
		Line(X-4,Y-14,X+14,Y-2,Paper,10);
		Line(X-15,Y+11,X-2,Y+11,Muted,4);
	}
	else if (S.Kind==EEstate::Order)
	{
		for (int D:{-1,1})
		{
			Line(X,Y-15,X+13*D,Y-10,Gold,3);
			Line(X+13*D,Y-10,X+10*D,Y+6,Gold,3);
			Line(X+10*D,Y+6,X,Y+15,Gold,3);
		}
		Line(X,Y-9,X,Y+8,Paper,4);
		Line(X-6,Y-4,X+6,Y-4,Paper,4);
	}
	else if (S.Kind==EEstate::Village)
	{
		Rect(X-10,Y-2,20,15,Paper);
		Rect(X-3,Y+4,6,9,Dark);
		for (int D:{-1,1}) Line(X+14*D,Y,X,Y-13,Gold,5);
	}
	else if (S.Kind==EEstate::GoldMine) Icon(8,X,Y,34);
	else if (S.Kind==EEstate::Abbey) Icon(5,X,Y,34);
	else if (S.Kind==EEstate::Academy) Icon(4,X,Y,34);
	if (S.Guards)
	{
		Disc(X+19,Y+14,13,Dark);
		Label(X+19,Y+14,Num(S.Guards),14,Enemy,1);
	}
	if (Hover || !S.Guards)
	{
		const FString Title=S.City>=0 && Hover ? M.Cities[S.City].Name+TEXT("  ")+S.Name : S.Name;
		const float Width=FMath::Max(84,Title.Len()*16+18);
		Plate(X-Width/2,Y+28,Width,27,Base,Border,4);
		Label(X,Y+41,Title,15,Tint,1);
	}
	RealmObjectHit(X-38,Y-28,76,84,FRealmObject::Site(Id),Id);
}

void AEWFrontierHUD::RealmSettlement(int Id)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& S=M.Sites[Id];
	Label(544,747,S.Name,27,Gold);
	Label(544,795,S.Benefit,19,Paper);
	Rect(904,732,1,117,Rule);
	if (S.City>=0)
	{
		const auto& C=M.Cities[S.City];
		CastleView(S.City,955,742,146,98);
		Label(1134,769,C.Name+TEXT(" 영지"),25,C.Friendly ? Ally : Enemy);
		Label(1134,818,TEXT("이주민  ")+Num(S.Settlers)+TEXT("명"),18,Paper);
		return;
	}
	Label(544,841,TEXT("이주 인구  ")+Num(S.Settlers)+TEXT("명"),18,Muted);
	if (S.Guards)
	{
		UnitCard(RaidArt(ERaidKind::Raiders),1040,793,119,Enemy);
		Label(1134,792,TEXT("수비대   ")+Num(S.Guards)+TEXT("명"),24,Enemy);
		return;
	}
	const int Region=M.EstateRegion(S.At);
	const auto& C=M.Cities[Region];
	if (!C.Friendly && !M.Territory.Known(C.At))
	{
		Label(1234,792,TEXT("관할 도시 미발견"),21,Muted,1);
		return;
	}
	CastleView(Region,955,742,146,98);
	Label(1134,764,C.Name+TEXT(" 관할"),22,C.Friendly ? Ally : Enemy);
	if (!C.Friendly)
	{
		Label(1134,818,TEXT("도시 점령 필요"),18,Muted);
		return;
	}
	const int Available=FMath::Max(0,M.Works[Region].Residents-FCityWorks::CivilianFloor);
	Label(1134,818,TEXT("이주 가능  ")+Num(Available)+TEXT("명"),17,Muted);
	const bool OK=M.CanSettle(Id,Region);
	RealmButton(1358,764,176,56,OK ? Num(S.Settlers)+TEXT("명 이주") : TEXT("인구 부족"),RA::Settle,Region,Id,0,OK,true);
}

void AEWFrontierHUD::RealmEstates()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto Y=M.Yield(RealmUI.City);
	Sheet(163,143,1274,650,Gold);
	Label(217,201,TEXT("도시 영지    ")+Num(Y.Total),28,Gold);
	RealmButton(1335,178,51,45,TEXT("×"),RA::Back);
	Label(687,201,TEXT("턴당 인구  +")+Num(Y.Growth)+TEXT("명"),20,Ally);
	Label(964,201,TEXT("턴당 골드  +")+Num(Y.Gold),20,Gold);
	Rect(217,250,1166,1,Rule);
	Rect(799,280,1,461,Rule);
	if (!Y.Total) Label(485,507,TEXT("편입한 영지가 없습니다"),20,Muted,1);
	int Row=0;
	for (int K=1;K<int(EEstate::Count);++K)
	{
		const int N=Y.Count(EEstate(K));
		if (!N) continue;
		const auto* S=M.Sites.FindByPredicate([K](const auto& Land){ return int(Land.Kind)==K; });
		const float RowY=305+45*Row++;
		Label(222,RowY,S->Name,19,Paper);
		Label(399,RowY,TEXT("× ")+Num(N),18,Gold,2);
		Label(435,RowY,S->Benefit,17,Muted);
	}
	auto Set=[&](float RowY,const TCHAR* Title,EEstate A,EEstate B,bool On,const TCHAR* Bonus)
	{
		const auto Color=On ? Ally : Muted;
		Gem(853,RowY,10,On ? Ally : Border);
		Label(878,RowY,Title,22,On ? Ally : Paper);
		Label(1364,RowY,On ? TEXT("활성") : TEXT("미완성"),16,Color,2);
		const auto Progress=[&](EEstate Kind)
		{
			const auto* S=M.Sites.FindByPredicate([Kind](const auto& Land){return Land.Kind==Kind;});
			return S->Name+TEXT("  ")+Num(Y.Count(Kind))+TEXT(" / 1");
		};
		Label(878,RowY+41,Progress(A)+TEXT("       ")+Progress(B),18,Gold);
		Label(878,RowY+80,Bonus,18,Color);
	};
	Set(309,TEXT("곡창 지대"),EEstate::Wheat,EEstate::Mill,Y.Granary(),TEXT("도시 인구 증가량 2배"));
	Set(465,TEXT("철의 왕국"),EEstate::Iron,EEstate::Forge,Y.Arsenal(),TEXT("근접 유닛 공격력 +30%"));
	Set(621,TEXT("기사단"),EEstate::Pasture,EEstate::Order,Y.Cavalry(),TEXT("4단계 이상 유닛 체력 +50%"));
}
