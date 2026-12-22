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
		Disc(X+27,Y+19,17,Dark);
		Label(X+27,Y+19,Num(S.Guards),18,Enemy,1);
	}
	else
	{
		Disc(X+27,Y+19,15,Dark);
		Gem(X+27,Y+19,9,Tint);
	}
	RealmObjectHit(X-41,Y-38,82,96,FRealmObject::Site(Id),Id);
}

void AEWFrontierHUD::RealmSettlement(int Id)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& S=M.Sites[Id];
	Label(544,747,S.Name,27,Gold);
	if (!S.Guards && M.SupplySite(RealmUI.ActiveHero)==Id)
		RealmButton(748,728,140,38,TEXT("원정 보급"),RA::Stock);
	const bool Wild=M.IsBeast(S.Habitat());
	if (S.Guards)
	{
		Label(544,788,TEXT("해방 시   ")+S.LiberationReward().RewardText(),19,Gold);
		Label(544,826,TEXT("이주 ")+Num(S.Settlers)+TEXT("명   ·   ")+S.Benefit,16,Paper);
	}
	else RealmCopy(544,Wild && !S.Guards ? 784 : 795,344,S.Benefit,19,Paper);
	if (Wild && !S.Guards)
	{
		UnitCard(CompanyArt(S.Habitat()),565,828,52,Gold);
		const FString Stock=S.City<0 ? TEXT("이주 후 매주 ")+Num(M.HabitatLimit) : TEXT("이번 주 ")+Num(S.Recruits);
		RealmCopy(599,834,297,FString(M.CompanyInfo(S.Habitat()).Name)+TEXT("   ")+Stock+TEXT("마리"),18,Ally);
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
	if (!Wild && !S.Guards) Label(544,841,TEXT("이주 인구  ")+Num(S.Settlers)+TEXT("명"),18,Muted);
	if (S.Guards)
	{
		const auto Kind=S.Habitat();
		if (M.IsBeast(Kind))
		{
			const auto& Info=M.CompanyInfo(Kind);
			UnitCard(CompanyArt(Kind),1000,793,119,Enemy);
			Label(1080,770,FString(Info.Name)+TEXT("   ")+Num(S.Guards)+TEXT("마리"),23,Enemy);
			RealmCopy(1080,819,456,Info.Skill,18,Paper);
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
	Label(1134,756,C.Name+TEXT(" 관할"),22,C.Friendly ? Ally : Enemy);
	if (!C.Friendly)
	{
		Label(1134,818,TEXT("도시 점령 필요"),18,Muted);
		return;
	}
	const int Available=M.Works[Region].Available();
	const bool OK=M.CanSettle(Id,Region);
	if (OK)
	{
		const auto Now=M.Yield(Region), After=M.Yield(Region,Id);
		const int Coins=After.Gold-Now.Gold;
		RealmCopy(1134,793,214,FString::Printf(TEXT("가용 %d → %d명"),Available,Available-S.Settlers),17,Paper);
		RealmCopy(1134,829,218,FString::Printf(TEXT("내일 +%d명  ·  세입 %+d"),After.Growth,Coins),16,Coins<0 ? Gold : Ally);
	}
	else Label(1134,818,TEXT("이주 가능  ")+Num(Available)+TEXT("명"),18,Muted);
	const int Missing=FMath::Max(0,S.Settlers-Available);
	RealmButton(1358,764,176,56,OK ? Num(S.Settlers)+TEXT("명 이주") : Missing ? Num(Missing)+TEXT("명 부족") : TEXT("이주 불가"),RA::Settle,Region,Id,0,OK,true);
	RealmTooltip(1358,764,176,56,S.Name+TEXT(" 편입"),C.Name+TEXT("에서 주민 ")+Num(S.Settlers)+TEXT("명이 이동합니다."),S.Benefit);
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
		Label(485,491,TEXT("첫날부터 성문 밖 근교에 일꾼을 보낼 수 있습니다."),18,Paper,1);
	}
	int Types=0;
	for (int K=1;K<int(EEstate::Count);++K) if (Y.Count(EEstate(K))) ++Types;
	const float Pitch=FMath::Min(43.f,(Local.IsEmpty() ? 480.f : 300.f)/FMath::Max(1,Types));
	int Row=0;
	for (int K=1;K<int(EEstate::Count);++K)
	{
		const int N=Y.Count(EEstate(K));
		if (!N) continue;
		const auto* S=M.Sites.FindByPredicate([K,this](const auto& Land){ return Land.City==RealmUI.City && int(Land.Kind)==K; });
		if (!S) continue;
		const float RowY=264+Pitch*(Row++ +.5f);
		RealmTile(EstatesArt,K-1,235,RowY,Pitch-2);
		Label(266,RowY,S->Name,18,Paper);
		Label(418,RowY,TEXT("× ")+Num(N),18,Gold,2);
		if (LabelWidth(S->Benefit,18)<=331) Label(440,RowY,S->Benefit,18,Muted);
		RealmTooltip(211,RowY-Pitch/2,563,Pitch,S->Name+TEXT("  × ")+Num(N),S->Benefit);
	}
	if (!Local.IsEmpty())
	{
		Rect(216,572,561,1,Rule);
		Label(217,599,TEXT("이번 주 모집"),19,Gold);
		for (int I=0;I<Local.Num();++I)
		{
			const auto Kind=Local[I];
			const int Stock=M.WeeklyStock(RealmUI.City,Kind);
			const float X=214+285*(I%2),TopY=621+(I/2)*68;
			const auto Tint=Stock ? Ally : Border;
			const auto& Info=M.CompanyInfo(Kind);
			Plate(X,TopY,274,60,Well,Tint,6);
			UnitCard(CompanyArt(Kind),X+32,TopY+30,52,Tint);
			Label(X+65,TopY+30,Info.Name,18,Paper);
			Label(X+257,TopY+30,Stock ? Num(Stock)+TEXT("마리") : FString(TEXT("다음 주")),18,Stock ? Ally : Muted,2);
			RealmButton(X,TopY,274,60,{},RA::RecruitUnit,int(Kind));
			RealmTooltip(X,TopY,274,60,Info.Name,Info.Skill,TEXT("클릭  모집 창     우클릭  유닛 상세"));
		}
	}
	auto Set=[&](float RowY,const TCHAR* Title,EEstate A,EEstate B,bool On,const TCHAR* Bonus)
	{
		const auto Color=On ? Ally : Muted;
		Gem(853,RowY,10,On ? Ally : Border);
		Label(878,RowY,Title,22,On ? Ally : Paper);
		Label(1364,RowY,On ? TEXT("활성") : TEXT("미완성"),18,Color,2);
		const auto Progress=[&](EEstate Kind)
		{
			const auto* S=M.Sites.FindByPredicate([Kind](const auto& Land){return Land.Kind==Kind;});
			return S ? S->Name+(Y.Count(Kind) ? TEXT("  보유") : TEXT("  필요")) : FString();
		};
		Label(878,RowY+41,Progress(A)+TEXT("       ")+Progress(B),18,Gold);
		Label(878,RowY+80,Bonus,18,Color);
	};
	Set(309,TEXT("곡창 지대"),EEstate::Wheat,EEstate::Mill,Y.Granary(),TEXT("도시 인구 증가량 2배"));
	Set(465,TEXT("철의 왕국"),EEstate::Iron,EEstate::Forge,Y.Arsenal(),TEXT("근접 유닛 공격력 +30%"));
	Set(621,TEXT("기사단"),EEstate::Pasture,EEstate::Order,Y.Cavalry(),TEXT("4단계 이상 유닛 체력 +50%"));
}
