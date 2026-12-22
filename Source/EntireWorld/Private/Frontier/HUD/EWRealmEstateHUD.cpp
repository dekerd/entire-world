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
	else
	{
		const int Art[]={0,0,10,UnitArt(0,4),0,8,11,14,UnitArt(0,5),5,4};
		if (S.Kind==EEstate::Pasture || S.Kind==EEstate::Order)
			UnitCard(Art[int(S.Kind)],X,Y,33,Border);
		else Icon(Art[int(S.Kind)],X,Y,32);
	}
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
	const float W=600.f/M.Owned();
	int Slot=0;
	for (int I=0;I<M.Cities.Num();++I)
	{
		const auto& C=M.Cities[I];
		if (!C.Friendly) continue;
		const float X=934+W*Slot++;
		const int Residents=M.Works[I].Residents;
		const bool OK=M.CanSettle(Id,I);
		Label(X+W/2,747,C.Name,21,Paper,1);
		Label(X+W/2,782,TEXT("이주 가능  ")+Num(FMath::Max(0,Residents-FCityWorks::CivilianFloor))+TEXT("명"),16,Muted,1);
		const float Width=FMath::Min(W-16,262.f);
		RealmButton(X+(W-Width)/2,811,Width,46,OK ? Num(S.Settlers)+TEXT("명 이주") : TEXT("인구 부족"),RA::Settle,I,Id,0,OK,true);
	}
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
	auto Set=[&](float RowY,const TCHAR* Title,EEstate A,int Need,EEstate B,bool On,const TCHAR* Bonus)
	{
		const auto Color=On ? Ally : Muted;
		Gem(853,RowY,10,On ? Ally : Border);
		Label(878,RowY,Title,22,On ? Ally : Paper);
		Label(1364,RowY,On ? TEXT("활성") : TEXT("미완성"),16,Color,2);
		const auto Progress=[&](EEstate Kind,int Required)
		{
			const auto* S=M.Sites.FindByPredicate([Kind](const auto& Land){return Land.Kind==Kind;});
			return S->Name+TEXT("  ")+Num(Y.Count(Kind))+TEXT(" / ")+Num(Required);
		};
		Label(878,RowY+41,Progress(A,Need)+TEXT("       ")+Progress(B,1),18,Gold);
		Label(878,RowY+80,Bonus,18,Color);
	};
	Set(309,TEXT("곡창 지대"),EEstate::Wheat,3,EEstate::Mill,Y.Granary(),TEXT("도시 인구 증가량 2배"));
	Set(465,TEXT("철의 왕국"),EEstate::Iron,1,EEstate::Forge,Y.Arsenal(),TEXT("근접 유닛 공격력 +30%"));
	Set(621,TEXT("기사단"),EEstate::Pasture,2,EEstate::Order,Y.Cavalry(),TEXT("4단계 이상 유닛 체력 +50%"));
}
