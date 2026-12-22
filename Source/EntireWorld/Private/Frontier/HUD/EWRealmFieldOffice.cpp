#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;
using FieldAction=EW::Frontier::HUD::ERealmAction;

void AEWFrontierHUD::RealmOutskirtsAlert()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto Forecast=M.RaidPreview();
	if (Forecast.Result==EOutskirtsResult::None || Forecast.Result==EOutskirtsResult::Conquered) return;
	const auto& Source=M.Cities[Forecast.City];
	const bool Safe=Forecast.Result==EOutskirtsResult::Protected;
	const float X=1170;
	const auto Tone=Safe ? Ally : Enemy;
	Plate(X,93,404,100,Ink(0x07101f,.96f),Tone,8);
	UnitCard(UnitArt(Source.Family,Source.Population,ECompany::Regular,Source.School),X+52,143,77,Tone);
	const FString Time=M.Round==M.RaidNight ? TEXT("오늘 밤") : TEXT("내일 밤");
	Label(X+105,116,Source.Name+TEXT("   ·   ")+Time+TEXT(" 근교 습격"),18,Tone);
	const FString Patrol=Forecast.WatchReady ? (M.Yield(0).Protection ? TEXT("감시탑 경계 중") : TEXT("내일 감시탑 완공")) :
		TEXT("본성 방어 ")+Num(Forecast.Defenders)+TEXT(" / ")+Num(Forecast.Strength)+TEXT("명");
	Label(X+105,146,Patrol+TEXT("    ›    외곽 개발"),16,Paper);
	Label(X+105,174,Safe ? TEXT("현재 상태로 방어 가능") : Forecast.Outcome(),15,Tone);
	RealmButton(X,93,404,100,{},FieldAction::RaidWatch,0,INDEX_NONE);
}

void AEWFrontierHUD::RealmFieldOffice()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int City=RealmUI.City;
	const auto& W=M.Works[City];
	const auto& Crew=W.Crew;
	const auto Output=M.Yield(City);
	const int Site=M.Land(City,RealmUI.FieldSite) ? RealmUI.FieldSite : INDEX_NONE;
	const auto& Selected=*M.Land(City,Site);
	const auto LabelSite=[&](int Id)
	{
		return Id<0 ? M.Cities[City].Name+TEXT(" 근교") : M.Sites[Id].Name;
	};
	Sheet(77,97,1446,746,Gold);
	Label(132,145,TEXT("외곽 개발"),29,Gold);
	Label(345,146,TEXT("가용 주민  ")+Num(W.Available())+TEXT("명"),19,Ally);
	Label(578,146,TEXT("작업 중  ")+Num(Crew.People)+TEXT("명"),18,Crew.Active() ? Gold : Muted);
	Label(798,146,TEXT("인구 +")+Num(Output.Growth)+TEXT("명   ·   수입 +")+GoldAmount(Output.Gold)+TEXT(" / 턴"),18,Paper);
	RealmButton(1418,119,52,46,TEXT("×"),FieldAction::Back);
	const auto Forecast=M.RaidPreview();
	const bool ShowRaid=City==0 && Forecast.Result!=EOutskirtsResult::None && Forecast.Result!=EOutskirtsResult::Conquered;
	if (ShowRaid)
	{
		const int Need=Forecast.Shortfall();
		const auto Color=Need ? Enemy : Ally;
		const FString Status=Forecast.WatchReady ? (Output.Protection ? TEXT("감시탑 경계 중") : TEXT("내일 감시탑 완공")) :
			TEXT("수비 ")+Num(Forecast.Defenders)+TEXT(" / ")+Num(Forecast.Strength)+TEXT("명");
		Label(132,202,Num(M.RaidNight)+TEXT("일 밤   ·   ")+M.Cities[Forecast.City].Name+TEXT(" 정찰대    ·    ")+
			Status+TEXT("    ·    ")+Forecast.Outcome(),17,Color);
		if (Need)
		{
			const int Price=Need*M.UnitCost(ECompany::Regular);
			const bool Ready=M.MaxOrder(0)>=Need;
			const FString Detail=Ready ? TEXT("수비대 ")+Num(Need)+TEXT("명 모집   ·   ")+GoldAmount(Price) :
				W.Building>=0 ? TEXT("건설 중 모집 불가") : M.RecruitSlot(0)<0 ? TEXT("병영에 빈칸 없음") :
				W.Available()<Need ? TEXT("가용 주민 부족") : TEXT("모집비 ")+GoldAmount(Price)+TEXT(" 필요");
			if (M.Round==M.RaidNight) Label(843,202,TEXT("오늘 밤은 병력으로만 방어"),16,Gold);
			RealmButton(1095,177,368,49,Detail,FieldAction::MusterWatch,Need,0,0,Ready,true);
		}
	}
	else if (City==0 && M.Week()==1 && M.LastOutskirts.Result!=EOutskirtsResult::None)
		Label(132,202,Num(M.RaidNight)+TEXT("일 밤   ·   ")+M.Cities[M.LastOutskirts.City].Name+TEXT(" 정찰대    ")+M.LastOutskirts.Outcome(),18,Gold);
	else
		Label(132,202,TEXT("성내 건설과 동시에 한 곳을 개발합니다. 일꾼은 공사가 끝나는 날 복귀합니다."),18,Paper);
	Rect(132,234,1337,1,Rule);
	Rect(568,253,1,538,Rule);

	TArray<int,TInlineAllocator<10>> Local;
	Local.Add(INDEX_NONE);
	for (int I=0;I<M.Sites.Num();++I)
		if (M.Sites[I].City==City && M.Sites[I].Estate()) Local.Add(I);
	const float Pitch=FMath::Min(56.f,509.f/Local.Num());
	for (int Row=0;Row<Local.Num();++Row)
	{
		const float Y=272+Row*Pitch;
		const int Id=Local[Row];
		const auto& D=*M.Land(City,Id);
		const bool Working=Crew.Active() && Crew.Site==Id;
		const bool SelectedRow=Site==Id;
		const auto Fill=SelectedRow ? Teal : Well;
		const auto Side=Working ? Gold : SelectedRow ? Ally : Rule;
		Plate(121,Y,418,Pitch-5,Fill,Side,5);
		if (Id==INDEX_NONE) CitySprite(3,0,151,Y+Pitch-7,43);
		else RealmTile(EstatesArt,int(M.Sites[Id].Kind)-1,151,Y+(Pitch-5)*.5f,44);
		Label(181,Y+(Pitch-5)*.5f,LabelSite(Id),17,SelectedRow ? Paper : Muted);
		const auto State=Working ? TEXT("공사  ")+Num(Crew.Days)+TEXT("일") : D.Level ?
			M.Improvement(City,Id,D.Use,D.Level).Name : FString(TEXT("빈터"));
		Label(438,Y+(Pitch-5)*.5f,State,16,Working ? Gold : D.Level ? Ally : Muted,1);
		RealmButton(121,Y,418,Pitch-5,{},FieldAction::FieldSite,Id);
	}
	if (Local.Num()==1)
	{
		Label(141,404,TEXT("영지를 더 얻으려면"),20,Gold);
		Label(141,454,TEXT("지도에서 수비대를 물리치고"),17,Paper);
		Label(141,484,TEXT("이주를 마치면 여기에 추가됩니다."),17,Paper);
	}
	const FString Current=Selected.Level ? M.Improvement(City,Site,Selected.Use,Selected.Level).Name : FString(TEXT("미개발"));
	Label(602,280,LabelSite(Site)+TEXT("    ·    ")+Current,23,Gold);
	if (Site>=0) Label(1142,280,M.Sites[Site].Benefit,16,Paper);
	else Label(1142,280,TEXT("이주 없이 바로 착공 가능"),16,Ally);
	for (int I=0;I<2;++I)
	{
		const bool Watch=I==1;
		const auto Use=Watch ? EDevelopment::Watch : EDevelopment::Produce;
		const bool Own=Selected.Use==Use;
		const int Level=Own ? FMath::Min(Selected.Level+1,2) : 1;
		const bool Working=Crew.Active() && Crew.Site==Site && Crew.Use==Use;
		const auto Plan=M.Improvement(City,Site,Use,Level);
		const auto Block=M.DevelopBlock(City,Site,Use);
		const float X=600+I*443;
		const auto Tint=Own || Working ? Ally : Block.IsEmpty() ? Gold : Rule;
		Plate(X,319,422,392,Own ? Ink(0x12323a) : Well,Tint,8);
		CitySprite(3,FieldArtTile(Plan),X+211,483,162);
		Label(X+211,517,Plan.Name+TEXT("   ·   ")+Num(Level)+TEXT("단계"),23,Paper,1);
		const auto Was=M.Improvement(City,Site,Selected.Use,Selected.Level);
		FString Gains=Plan.Effect();
		if (Own && Level>Selected.Level)
		{
			if (Plan.Protection)
				Gains=TEXT("성 방어 시 체력 +")+Num(Was.Protection)+TEXT(" → +")+Num(Plan.Protection);
			else if (Plan.Growth)
				Gains=TEXT("매일 인구 +")+Num(Was.Growth)+TEXT(" → +")+Num(Plan.Growth)+TEXT("명");
			else
				Gains=TEXT("매일 수입 +")+Num(Was.Income)+TEXT(" → +")+GoldAmount(Plan.Income);
		}
		Label(X+211,557,Gains,17,Ally,1);
		if (Working)
		{
			Label(X+211,598,Num(Crew.People)+TEXT("명 작업 중   ·   ")+Num(Crew.Days)+TEXT("일 남음"),18,Gold,1);
			Meter(X+42,649,338,6,1.-double(Crew.Days)/Plan.Days,Ally);
		}
		else
		{
			if (Own && Selected.Level==2) Label(X+211,598,TEXT("개발 완료"),17,Gold,1);
			else if (Selected.Level && !Own) Label(X+211,598,TEXT("한 번 정한 용도는 유지됩니다"),16,Muted,1);
			else Label(X+211,598,FString::Printf(TEXT("일꾼 %d명    ·    %d골드    ·    %d일 아침 완공"),Plan.Workers,Plan.Gold,M.Round+Plan.Days),16,Muted,1);
			RealmButton(X+36,632,350,53,Block.IsEmpty() ? (Own ? TEXT("확장 시작") : TEXT("개발 시작")) : Block,
				FieldAction::Develop,int(Use),Site,City,Block.IsEmpty(),true);
		}
	}
	const FString Footer=Crew.Active() ?
		LabelSite(Crew.Site)+TEXT("   ·   ")+Num(Crew.People)+TEXT("명 작업 중   ·   남은 기간 ")+Num(Crew.Days)+TEXT("일") :
		TEXT("한 번 정한 용도는 유지됩니다. 방어 시설은 도시마다 두 곳까지 세울 수 있습니다.");
	const bool Settler=M.UsesCraft(City,EGuild::Settlers) && !Crew.Active();
	if (Settler)
	{
		const FString Volunteer=Output.Cultivated ? TEXT("성에 머무는 지휘관을 가용 주민 1명이 돕습니다. 전사하면 인구가 1명 줄어듭니다.") :
			TEXT("개척민 조합    ·    인구를 늘리는 땅을 개발하면 주민 1명이 성을 지킵니다.");
		Label(606,748,Volunteer,16,Ally);
	}
	else Label(606,748,Footer,16,Crew.Active() ? Gold : Muted);
	Label(606,785,TEXT("완공한 방어 시설  ")+Num(Output.Bastions)+TEXT(" / ")+Num(FRealm::MaxBastions)+TEXT("    ·    성 방어 시 병사당 체력 +")+Num(Output.Protection),17,Paper);
}
