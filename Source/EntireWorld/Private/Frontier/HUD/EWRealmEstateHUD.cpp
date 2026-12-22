#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "Engine/Texture2D.h"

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
	RealmTile(EstatesArt,int(S.Kind)-1,X,Y,Hover ? 89 : 80);
	if (S.City>=0)
	{
		const auto& Order=M.Works[S.City].Crew;
		const auto& D=S.Development;
		const bool Working=Order.Active() && Order.Site==Id;
		if (Working || D.Level)
		{
			const int Symbol=Working ? 11 : D.Use==EDevelopment::Watch ? 6 : D.Level==2 ? 5 : 4;
			CitySprite(Working ? 0 : 3,Symbol,X+26,Y+17,49);
			Disc(X+35,Y+13,12,Dark);
			Label(X+35,Y+13,Num(Working ? Order.Days : D.Level),14,Working ? Gold : Ally,1);
		}
	}
	if (S.Guards)
	{
		Disc(X+27,Y+19,13,Dark);
		Label(X+27,Y+19,Num(S.Guards),14,Enemy,1);
	}
	if (Hover || !S.Guards)
	{
		const FString Title=S.City>=0 && Hover ? M.Cities[S.City].Name+TEXT("  ")+S.Name : S.Name;
		const float Width=FMath::Max(84,Title.Len()*16+18);
		Plate(X-Width/2,Y+32,Width,27,Base,Hover ? Tint : Border,4);
		Label(X,Y+45,Title,15,Tint,1);
	}
	RealmObjectHit(X-41,Y-38,82,96,FRealmObject::Site(Id),Id);
}

void AEWFrontierHUD::RealmSettlement(int Id)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& S=M.Sites[Id];
	Label(544,747,S.Name,27,Gold);
	const bool Wild=M.IsBeast(S.Habitat());
	Label(544,Wild && !S.Guards ? 782 : 795,S.Benefit,19,Paper);
	if (Wild && !S.Guards)
	{
		UnitCard(CompanyArt(S.Habitat()),565,828,52,Gold);
		const FString Stock=S.City<0 ? TEXT("이주 후 매주 ")+Num(M.HabitatLimit) : TEXT("이번 주 ")+Num(S.Recruits);
		Label(599,829,FString(M.CompanyInfo(S.Habitat()).Name)+TEXT("   ")+Stock+TEXT("마리"),16,Ally);
	}
	Rect(904,732,1,117,Rule);
	if (S.City>=0)
	{
		const auto& C=M.Cities[S.City];
		CastleView(M.Cities[S.City].Family,955,742,146,98);
		Label(1134,769,C.Name+TEXT(" 영지"),25,C.Friendly ? Ally : Enemy);
		const auto& Crew=M.Works[S.City].Crew;
		const auto& D=S.Development;
		const FString Under=Crew.Active() && Crew.Site==Id ? TEXT("작업 중  ·  ")+Num(Crew.Days)+TEXT("일") :
			D.Level ? M.Improvement(S.City,Id,D.Use,D.Level).Name : TEXT("이주민  ")+Num(S.Settlers)+TEXT("명");
		Label(1134,818,Under,17,Paper);
		if (C.Friendly)
		{
			RealmButton(1358,Wild ? 736 : 764,176,53,TEXT("영지 개발"),RA::FieldOffice,S.City,Id,0,true,!D.Level);
			if (Wild) RealmButton(1358,797,176,53,TEXT("모집"),RA::RecruitUnit,int(S.Habitat()),S.City,Id,true,true);
		}
		return;
	}
	if (!Wild || S.Guards) Label(544,841,TEXT("이주 인구  ")+Num(S.Settlers)+TEXT("명"),18,Muted);
	if (S.Guards)
	{
		const auto Kind=S.Habitat();
		if (M.IsBeast(Kind))
		{
			const auto& Info=M.CompanyInfo(Kind);
			UnitCard(CompanyArt(Kind),1000,793,119,Enemy);
			Label(1080,770,FString(Info.Name)+TEXT("   ")+Num(S.Guards)+TEXT("마리"),23,Enemy);
			Label(1080,815,Info.Skill,16,Paper);
		}
		else
		{
			UnitCard(RaidArt(ERaidKind::Raiders),1040,793,119,Enemy);
			Label(1134,792,TEXT("수비대   ")+Num(S.Guards)+TEXT("명"),24,Enemy);
		}
		return;
	}
	const int Region=M.EstateRegion(S.At);
	const auto& C=M.Cities[Region];
	if (!C.Friendly && !M.Territory.Known(C.At))
	{
		Label(1234,792,TEXT("관할 도시 미발견"),21,Muted,1);
		return;
	}
	CastleView(M.Cities[Region].Family,955,742,146,98);
	Label(1134,764,C.Name+TEXT(" 관할"),22,C.Friendly ? Ally : Enemy);
	if (!C.Friendly)
	{
		Label(1134,818,TEXT("도시 점령 필요"),18,Muted);
		return;
	}
	const int Available=M.Works[Region].Available();
	Label(1134,818,TEXT("이주 가능  ")+Num(Available)+TEXT("명"),17,Muted);
	const bool OK=M.CanSettle(Id,Region);
	RealmButton(1358,764,176,56,OK ? Num(S.Settlers)+TEXT("명 이주") : Num(S.Settlers)+TEXT("명 필요"),RA::Settle,Region,Id,0,OK,true);
}

void AEWFrontierHUD::RealmEstates()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto Y=M.Yield(RealmUI.City);
	TArray<ECompany,TInlineAllocator<4>> Local;
	for (const auto Kind:M.Beasts)
		if (M.OffersUnit(RealmUI.City,Kind)) Local.Add(Kind);
	Sheet(163,143,1274,650,Gold);
	Label(217,201,TEXT("도시 영지    ")+Num(Y.Total),28,Gold);
	const auto& Crew=M.Works[RealmUI.City].Crew;
	RealmButton(432,178,210,46,Crew.Active() ? TEXT("외곽 공사  ·  ")+Num(Crew.Days)+TEXT("일") : TEXT("외곽 개발"),RA::FieldOffice,
		RealmUI.City,Crew.Active() ? Crew.Site : INDEX_NONE,0,true,true);
	RealmButton(1335,178,51,45,TEXT("×"),RA::Back);
	Label(687,201,TEXT("턴당 인구  +")+Num(Y.Growth)+TEXT("명"),20,Ally);
	Label(964,201,TEXT("턴당 골드  +")+Num(Y.Gold),20,Gold);
	Rect(217,250,1166,1,Rule);
	Rect(799,280,1,461,Rule);
	if (!Y.Total)
	{
		Label(485,440,TEXT("편입한 영지가 없습니다"),20,Muted,1);
		Label(485,491,TEXT("첫날부터 성문 밖 근교에 일꾼을 보낼 수 있습니다."),17,Paper,1);
	}
	int Row=0;
	for (int K=1;K<int(EEstate::Count);++K)
	{
		const int N=Y.Count(EEstate(K));
		if (!N) continue;
		const auto* S=M.Sites.FindByPredicate([K,this](const auto& Land){ return Land.City==RealmUI.City && int(Land.Kind)==K; });
		if (!S) continue;
		const float RowY=287+40*Row++;
		RealmTile(EstatesArt,K-1,235,RowY,39);
		Label(266,RowY,S->Name,18,Paper);
		Label(399,RowY,TEXT("× ")+Num(N),18,Gold,2);
		Label(435,RowY,S->Benefit,17,Muted);
	}
	if (!Local.IsEmpty())
	{
		const float Width=FMath::Min(196.f,572.f/Local.Num());
		Rect(216,604,561,1,Rule);
		Label(217,635,TEXT("이번 주 모집"),18,Gold);
		for (int I=0;I<Local.Num();++I)
		{
			const auto Kind=Local[I];
			const int Stock=M.WeeklyStock(RealmUI.City,Kind);
			const float X=214+Width*I;
			const auto Tint=Stock ? Ally : Border;
			Plate(X,660,Width-9,84,Well,Tint,6);
			UnitCard(CompanyArt(Kind),X+28,701,67,Tint);
			Label(X+55,685,M.CompanyInfo(Kind).Name,14,Paper);
			Label(X+55,718,Stock ? Num(Stock)+TEXT("마리") : FString(TEXT("다음 주")),16,Stock ? Ally : Muted);
			RealmButton(X,660,Width-9,84,{},RA::RecruitUnit,int(Kind));
		}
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
