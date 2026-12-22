#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;

// Keep the chosen preview independent of the source regiment. Its rank and
// school stay fixed even when a conquered city starts teaching a new path.
void AEWFrontierHUD::RealmLineage()
{
	using namespace EW::Frontier::HUD;
	using Action=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const auto& View=RealmUI;
	const int Id=View.UnitCity;
	const auto& C=M.Cities[Id];
	const auto& W=M.Works[Id];
	const int Family=C.Family,Tier=View.FormTier,School=View.FormSchool;
	const auto* Branch=Lineage::Path(Family,School);
	const auto& Source=View.Inspected;
	const bool ViewingSource=Tier==Source.Tier && School==Source.School;
	const bool AtHome=View.UnitSlot>=0 && C.Friendly && W.Garrison[View.UnitSlot]==Source;
	const bool OldSchool=Lineage::Valid(Source.School) && Source.School!=C.School;
	const FLinearColor Colors[]={Ink(0x84cfff),Gold,Ink(0xe4a8ff),Ally};
	const auto Accent=Branch ? Colors[School] : Gold;
	const FString FormName=Lineage::Name(Family,Tier,School);
	const bool Ready=M.TierOpen(Id,Tier) && (!Branch || C.School==School);
	const bool Foreigner=View.ViewingColumn || (!C.Friendly && View.Previous!=ERealmPage::Character);
	const auto Stats=View.ViewingColumn && ViewingSource && M.Column.Count ? M.ColumnStats :
		M.UnitStats(Id,Tier,!Foreigner,ECompany::Regular,School);
	Sheet(38,95,1524,784,Border);
	Label(77,137,C.Name,30,Gold);
	Label(310,137,TEXT("병종 계보"),21,Paper);
	const FString SchoolText=C.School<0 ? TEXT("미선택") : FMatch::SchoolName(C.School);
	Label(804,137,TEXT("도시 학파   ")+SchoolText,18,Ally,2);
	RealmButton(1473,113,56,46,TEXT("×"),Action::Back);
	Rect(75,167,1450,1,Rule);
	Rect(833,184,1,544,Rule);
	// The two unique native forms feed all four branches.
	auto Card=[&](float X,float Y,float Width,int Rank,int Path)
	{
		const bool Selected=Rank==Tier && School==Path;
		const bool Original=Rank==Source.Tier && Path==Source.School;
		const bool Open=M.TierOpen(Id,Rank) && (Path<0 || Path==C.School);
		const auto Tone=Path<0 ? Gold : Colors[Path];
		const bool Over=FBox2D({X,Y},{X+Width,Y+97}).IsInsideOrOn(Mouse);
		const auto Edge=Selected ? Tone : Over ? Paper : Original ? Border : Rule;
		Plate(X,Y,Width,97,Selected ? Ink(0x223c51) : Over ? Ink(0x1d2d3d) : Well,Edge,6);
		if (Selected) Rect(X+1,Y+10,3,77,Tone);
		const float ArtSize=Path<0 ? 82 : 69;
		const float TextX=X+ArtSize+12;
		UnitCard(UnitArt(Family,Rank,ECompany::Regular,Path),X+ArtSize*.5f+7,Y+48,ArtSize,Edge);
		const FString Title=Lineage::Name(Family,Rank,Path);
		if (Path<0)
		{
			Label(TextX,Y+30,Num(Rank)+TEXT("단계   ·   무속성"),18,Muted);
			RealmCopy(TextX,Y+62,Width-ArtSize-25,Title,22,Selected ? Tone : Paper);
		}
		else
		{
			RealmCopy(TextX,Y+48,Width-ArtSize-20,Title,19,Selected ? Tone : Paper);
			if (Over)
			{
				const auto* Data=Lineage::Path(Family,Path);
				const auto Effect=Data->Actions[Rank-Lineage::FirstTier];
				RealmTooltip(X,Y,Width,97,Title+TEXT("   ·   ")+Lineage::ActionName(Effect),
					FString(Lineage::Condition(Data->When))+TEXT("\n")+Lineage::Description(Effect),
					Open && C.Friendly ? TEXT("해금됨   ·   클릭  상세 보기") : TEXT("클릭  병종 미리보기"));
			}
		}
		if (Original) Gem(X+Width-14,Y+14,5,Gold);
		if (Open && C.Friendly) Rect(X+10,Y+93,Width-20,2,Ally);
		RealmButton(X,Y,Width,97,{},Action::ShowForm,Rank,Path);
	};
	Card(76,186,346,1,INDEX_NONE);
	Line(422,234,459,234,Border,2);
	Gem(441,234,4,Gold);
	Card(459,186,346,2,INDEX_NONE);
	const TCHAR* const Stages[]={TEXT("3단계    분기"),TEXT("4단계    강화"),TEXT("5단계    전설")};
	for (int K=0;K<Lineage::Steps;++K) Label(273+215*K,309,Stages[K],18,K==2 ? Gold : Muted,1);
	for (int Row=0;Row<Lineage::Schools;++Row)
	{
		const int Path=Lineage::DisplayOrder[Row];
		const float Y=331+103*Row;
		const auto Tone=Colors[Path];
		Label(113,Y+38,FMatch::SchoolName(Path),20,Tone,1);
		if (C.School==Path) Label(113,Y+68,TEXT("선택"),18,Ally,1);
		else if (Source.School==Path && OldSchool) Label(113,Y+68,TEXT("기존"),18,Gold,1);
		for (int J=0;J<Lineage::Steps;++J) Card(170+215*J,Y,205,Lineage::FirstTier+J,Path);
	}
	Gem(91,765,5,Gold);
	Label(108,765,View.ViewingColumn ? TEXT("적 출병 부대") : AtHome ? TEXT("선택한 주둔군") : TEXT("처음 본 병종"),18,Muted);
	Rect(277,764,26,3,Ally);
	Label(318,765,TEXT("해금됨"),18,Muted);
	Label(804,765,TEXT("클릭  병종 비교"),18,Muted,2);

	RealmCopy(864,137,584,Lineage::Question(Family),19,Paper);
	Plate(862,187,191,183,Well,Accent,9);
	UnitCard(UnitArt(Family,Tier,ECompany::Regular,School),958,278,172,Accent);
	const FString RankName=Num(Tier)+TEXT("단계    ·    ")+(Branch ? FMatch::SchoolName(School) : FString(TEXT("무속성")));
	const FString Status=ViewingSource && View.ViewingColumn ? TEXT("적 출병 부대") :
		ViewingSource && OldSchool ? TEXT("기존 학파") : !C.Friendly ? TEXT("점령 전") : Ready ? TEXT("해금") : TEXT("미리보기");
	Label(1080,205,RankName,19,Accent);
	Label(1520,205,Status,18,Ready && C.Friendly ? Ally : Muted,2);
	RealmCopy(1080,249,442,FormName,30,Paper);
	const int Values[]={Stats.Attack,Stats.Health,Stats.Range};
	const TCHAR* const Headings[]={TEXT("공격"),TEXT("체력"),TEXT("사거리"),TEXT("공격 간격")};
	for (int K=0;K<4;++K)
	{
		const int X=1080+109*K;
		Label(X,302,Headings[K],18,Muted);
		Label(X,340,K<3 ? Num(Values[K]) : FString::Printf(TEXT("%.2f초"),Stats.AttackSeconds()),22,Paper);
	}
	RealmCopy(863,398,661,Stats.Specialty(),18,Paper);
	Rect(863,424,661,1,Rule);
	if (Branch)
	{
		Label(864,456,Branch->Ability,23,Accent);
		RealmCopy(1520,456,387,Lineage::Condition(Branch->When),18,Paper,2);
		RealmCopy(864,496,658,Branch->Story,18,Muted);
		for (int K=0;K<Lineage::Steps;++K)
		{
			const int Rank=Lineage::FirstTier+K;
			const auto Effect=Branch->Actions[K];
			const int Y=545+43*K;
			Label(864,Y,Num(Rank)+TEXT("단계"),18,Rank<=Tier ? Accent : Muted);
			Label(936,Y,Lineage::ActionName(Effect),18,Rank<=Tier ? Paper : Muted);
			RealmCopy(1040,Y,482,Lineage::Description(Effect),18,Rank<=Tier ? Paper : Muted);
		}
		Rect(863,659,661,1,Rule);
		Label(864,689,TEXT("전설 성궤"),18,Gold);
		RealmCopy(978,689,421,Branch->Ark,20,Paper);
		Label(1520,689,C.School==School && W.Has(8) ? TEXT("완공") : TEXT("건설 필요"),18,Gold,2);
		const auto& Origin=Atlas::Origin(Family);
		RealmCopy(864,723,658,FString(Origin.Relic)+TEXT(" 봉헌   ·   5단계 건물 두 곳 완공   ·   학파 유지"),18,Muted);
		RealmCopy(864,765,658,TEXT("진영별로 같은 도시·학파는 전투당 한 번, 이전 단계 효과까지 발동합니다."),18,Muted);
	}
	else
	{
		Label(864,458,TEXT("이 도시의 두 무속성 병종"),22,Gold);
		RealmCopy(864,497,655,TEXT("1·2단계는 무속성입니다. 출신 도시에 주둔시키면 한 단계씩 승급할 수 있습니다."),18,Paper);
		for (int K=0;K<Lineage::Schools;++K)
		{
			const int Path=Lineage::DisplayOrder[K];
			const auto* Future=Lineage::Path(Family,Path);
			const float Y=559+45*K;
			Label(864,Y,FMatch::SchoolName(Path),18,Colors[Path]);
			Label(947,Y,Future->Ability,18,Paper);
			RealmCopy(1520,Y,340,Lineage::Condition(Future->When),18,Muted,2);
			RealmTooltip(860,Y-19,666,39,FString(FMatch::SchoolName(Path))+TEXT("   ·   ")+Future->Ability,
				Future->Story,TEXT("클릭  3단계 병종 보기"));
			RealmButton(860,Y-19,666,39,{},Action::ShowForm,3,Path);
		}
		RealmCopy(864,755,658,TEXT("학파를 정해도 고유 기술은 유지됩니다. 5단계가 되려면 성물을 봉헌하고 성궤를 지으세요."),18,Muted);
	}
	Rect(75,792,1450,1,Rule);
	const int Cost=AtHome ? M.PromotionCost(Id,View.UnitSlot) : 0;
	const bool CanSwitch=!View.ViewingColumn && View.InCity() && View.City==Id && M.CanAdopt(Id,School);
	if (CanSwitch && View.ConfirmSchool)
	{
		const FString Direction=FMatch::SchoolName(C.School)+TEXT(" → ")+FMatch::SchoolName(School);
		RealmCopy(78,830,950,Direction+TEXT(" 전환은 한 번뿐입니다. 새 모집과 2→3단계 승급에 적용됩니다.\n기존 부대는 병종과 기술을 유지하지만 옛 학파의 다음 단계로 승급할 수 없습니다."),18,Gold);
		RealmButton(1085,809,126,45,TEXT("취소"),Action::SelectAcademy,INDEX_NONE);
		RealmButton(1224,809,296,45,Direction+TEXT(" 전환 확정"),Action::ConfirmAcademy,Id,School,0,true,true);
	}
	else if (CanSwitch)
	{
		RealmCopy(78,830,1084,TEXT("첫 점령 특전   ·   새 병사의 학파를 한 번 바꿀 수 있습니다. 기존 부대의 이름과 기술은 유지됩니다."),18,Paper);
		RealmButton(1192,809,328,45,FMatch::SchoolName(School)+TEXT(" 학파로 전환 검토"),Action::SelectAcademy,School);
	}
	else if (AtHome && Cost>0 && (ViewingSource || (Tier==Source.Tier+1 && (Tier<3 || School==C.School))))
	{
		const auto Next=M.NextTier(Source);
		const FString From=Lineage::Name(Family,Source.Tier,Source.School),To=Lineage::Name(Family,Next.Tier,Next.School);
		RealmCopy(78,830,891,From+TEXT("    →    ")+To+TEXT("      ·      ")+Num(Next.Count)+TEXT("기 전원 승급"),20,Paper);
		Label(1149,830,TEXT("보유  ")+GoldAmount(M.Wealth),18,M.Wealth>=Cost ? Gold : Enemy,2);
		RealmButton(1192,809,328,45,TEXT("승급   ·   ")+GoldAmount(Cost),Action::PromoteStack,Id,View.UnitSlot,0,M.Wealth>=Cost,true);
	}
	else
	{
		FString Tip=TEXT("승급하려면 부대를 출신 도시의 주둔군에 놓고 우클릭하세요.");
		if (View.ViewingColumn) Tip=TEXT("이미 출병한 적은 출신 도시를 점령해도 원래의 학파와 전투 능력을 유지합니다.");
		else if (!C.Friendly) Tip=TEXT("성을 점령하면 이 도시의 병사들이 아군에 합류합니다.");
		else if (OldSchool && ViewingSource) Tip=TEXT("기존 학파의 병사입니다. 기술과 이름을 유지하지만 현재 도시에서는 승급할 수 없습니다.");
		else if (AtHome && !ViewingSource) Tip=TEXT("다른 병종을 살펴보는 중입니다. 주둔군은 현재 학파를 따라 한 단계씩 승급합니다.");
		else if (AtHome && Tier==5) Tip=TEXT("전설에 도달했습니다. 고유 기술과 세 단계의 학파 효과를 모두 씁니다.");
		else if (AtHome && W.Building>=0) Tip=TEXT("공사를 마치면 주둔군을 승급할 수 있습니다.");
		else if (AtHome && M.Contested(Id)) Tip=TEXT("도시 포위가 풀린 뒤 주둔군을 승급할 수 있습니다.");
		else if (AtHome) Tip=Num(Tier+1)+TEXT("단계 건물 두 곳을 완공하세요.")+(Tier==4 ? TEXT(" 성물을 봉헌해야 성궤를 지을 수 있습니다.") : TEXT(""));
		if (!View.ViewingColumn && View.InCity() && View.City==Id && W.InheritedSchool && !W.Has(8))
			Tip+=TEXT("   ·   다른 학파의 병종을 눌러 전환 조건을 확인하세요.");
		RealmCopy(78,830,ViewingSource ? 1435 : 1120,Tip,18,Paper);
		if (!ViewingSource) RealmButton(1224,809,296,45,TEXT("처음 병종 보기"),Action::ShowForm,Source.Tier,Source.School);
	}
}
