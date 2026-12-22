#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;

void AEWFrontierHUD::RealmDoctrine()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const int City=RealmUI.City, Path=RealmUI.School;
	const auto& C=M.Cities[City];
	const auto& W=M.Works[City];
	const auto Kind=M.Academies[Path];
	const auto& Unit=M.CompanyInfo(Kind);
	const auto Color=Schools[Path];
	const bool Current=M.Graduate(City)==Kind;
	const bool Legend=Current && C.Population==FCity::Tiers;
	const bool Both=Legend && !W.SingleLesson;
	const bool CanReform=W.InheritedSchool && Path!=C.School;
	const bool Switched=W.ChangedOn==M.Round;
	const auto Route=FMatch::SchoolName(Path);
	Sheet(99,113,1402,688,Color);
	Icon(4+Path,166,170,52);
	Label(209,168,C.Name+TEXT("   /   ")+Route+TEXT(" 전술"),28,Color);
	RealmButton(1397,140,55,48,TEXT("×"),A::Back);
	if (Legend && !Both)
		RealmButton(1080,144,279,48,TEXT("두 전술 함께 사용"),A::Teach,M.BothLessons,Path,0,!Switched);
	Label(853,168,Current ? Both ? TEXT("5단계   ·   두 전술 모두 사용") :
		Switched ? TEXT("내일 다시 변경할 수 있습니다") : TEXT("하루 한 번 무료 변경") : TEXT("전술 미리보기"),19,Paper,1);
	Rect(144,215,1312,1,Rule);

	UnitCard(CompanyArt(Kind),323,350,205,Color);
	Label(323,489,Unit.Name,26,Paper,1);
	Label(323,533,Num(M.AcademiesHeld(Kind))+TEXT("개 도시   ·   모집비 ")+GoldAmount(M.UnitCost(Kind)),18,Gold,1);
	for (int I=0;I<2;++I)
	{
		const auto& Art=M.Teaching(M.Tactic(Path,I!=0));
		const bool Active=Current && (Both || W.Alternate==(I!=0));
		const float Y=245+I*172;
		Plate(525,Y,929,153,Active ? Ink(0x142932) : Well,Active ? Color : Rule,10);
		Gem(566,Y+37,7,Active ? Color : Muted);
		Label(592,Y+37,Art.Name,23,Active ? Color : Paper);
		Label(560,Y+81,Art.Effect,19,Paper);
		Label(560,Y+119,Art.Hint,17,Muted);
		if ((Active && !Both) || !Current || Switched)
			Label(1324,Y+76,Active ? TEXT("선택 중") : Current ? TEXT("변경 대기") : CanReform ? TEXT("전환 후 사용") : TEXT("3단계 해금"),19,Active ? Color : Muted,1);
		else RealmButton(1230,Y+49,188,55,Both ? TEXT("이 전술만 사용") : TEXT("전술 선택"),A::Teach,I,Path);
	}
	Rect(144,596,1312,1,Rule);
	Label(161,620,FString(TEXT("3단계   이 도시의 "))+Unit.Name+TEXT(" 부대 중 2명 이상인 최대 부대가 240 안의 가장 가까운 다른 병종을 가르칩니다."),18,Paper);
	Label(161,650,TEXT("교관은 두 부대 중 적은 쪽으로 최대 6명입니다. 4단계부터 다른 도시 출신과 짝을 맺으면 거리 320, 교관 1명 추가. 5단계에는 두 전술을 함께 쓸 수 있습니다."),16,Muted);
	const auto& Idea=M.LessonTip(C.Family,Path);
	const auto& Example=M.Teaching(M.Tactic(Path,Idea.Alternate));
	Label(161,681,FString(TEXT("배치 예시   "))+C.RecruitName()+TEXT(" × ")+Example.Name+TEXT("    ·    ")+Idea.Example,17,Color);
	if (CanReform)
	{
		const FString Block=M.ReformBlock(City,Path);
		Label(161,724,TEXT("점령 후 한 번만 전환할 수 있습니다. 기존 학파 부대는 고유 기술을 유지합니다."),18,Paper);
		Label(161,757,FMatch::SchoolName(C.School)+TEXT("  →  ")+Route+TEXT("     ·     ")+GoldAmount(M.ReformGold)+TEXT("   +   ")+FMatch::ResourceName(Path)+TEXT(" 1개"),18,Gold);
		RealmButton(1101,707,338,60,Block.IsEmpty() ? Route+TEXT(" 학파로 전환") : Block,A::Reform,Path,0,0,Block.IsEmpty(),true);
	}
	else
	{
		const FString Tip=Current ? W.InheritedSchool ? TEXT("점령한 도시입니다. 도시 발전에서 다른 학파를 선택해 한 번 전환할 수 있습니다.") :
			TEXT("같은 학파의 도시를 2개 보유하면 모집비가 10골드, 3개부터 8골드로 내려갑니다.") :
			C.School>=0 && C.School!=Path ? TEXT("이 도시는 이미 다른 학파를 선택했습니다.") :
			FString(TEXT("시장과 "))+Unit.Camp+TEXT(" 건설을 마치고 3단계에 도달하면 전술을 쓸 수 있습니다.");
		Label(161,737,Tip,18,Current ? Color : Muted);
		RealmButton(1181,707,258,60,TEXT("도시 발전으로"),A::Back);
	}
}

void AEWFrontierHUD::RealmSchoolLinks(bool Summary)
{
	using namespace EW::Frontier::HUD;
	using T=ETactic;
	const auto& M=Board->Realm.GetValue();
	const auto& B=M.Engagement().Battle;
	const bool Placing=M.Phase==ERoundStage::Draft;
	TArray<FSchoolLink> Links;
	if (Placing) Links=M.SchoolLinks(B);
	else for (const auto& Art:B.Arts)
		if (Art.Link.Primary==Art.Art) Links.Add(Art.Link);
	if (Summary && !M.DayBattle && M.Envoys.ThanksChance!=INDEX_NONE)
	{
		const auto& E=M.Envoys;
		const FString Answer=E.ThanksChance<=0 ? TEXT("사절단 답례   ·   방어전 승리와 사절 전술 발동이 필요합니다") :
			TEXT("사절단 답례  ")+Num(E.ThanksChance)+TEXT("%    ·    ")+(E.ThanksReceived ?
				FMatch::ResourceName(E.Visitor()->School)+TEXT(" +1") : FString(TEXT("소식 없음")));
		Label(800,875,Answer,17,E.ThanksReceived ? Ally : Muted,1);
	}
	if (Links.IsEmpty())
	{
		if (Placing && B.Units.ContainsByPredicate([&](const FFrontUnit& U){
			const bool Guest=!M.DayBattle && M.Envoys.Host==U.Origin && M.Envoys.Visitor() && M.Envoys.Visitor()->Company==U.Company;
			return U.Friendly() && (Guest || (M.IsAcademy(U.Company) && M.Graduate(U.Origin)==U.Company));
		}))
		{
			Plate(521,721,558,44,Base,Border,7);
			Label(800,743,TEXT("교관 부대 2명 이상을 다른 병종 가까이 배치하세요"),17,Gold,1);
		}
		return;
	}
	if (!Summary)
		for (const auto& U:B.Units)
		{
			if (!U.Barrier) continue;
			const auto P=FRealmField::Project(U.At());
			Plate(P.X+35,P.Y-64,50,24,Base,Schools[1],6);
			Label(P.X+60,P.Y-52,TEXT("+")+Num(U.Barrier),14,Schools[1],1);
		}
	if (!Summary)
		for (int Slot=0;Slot<B.Slots;++Slot)
			if (B.SlotSize[Slot])
			{
				const float X=479+84*Slot;
				Plate(X-10,792,20,20,Base,Border,4);
				Label(X,802,Num(Slot+1),13,Paper,1);
			}
	const float Width=FMath::Min(518.f,1410.f/Links.Num());
	const bool Compact=Links.Num()>4;
	FString Detail;
	for (int I=0;I<Links.Num();++I)
	{
		const auto& L=Links[I];
		const auto Color=Schools[L.School()];
		const auto* Teacher=B.InSlot(L.Allied,L.Mentor);
		const auto* Partner=B.InSlot(L.Allied,L.Partner);
		const FLinearColor Team=L.Allied ? Ally : Enemy;
		bool Flash=false;
		FString Result;
		if (!Placing) for (const auto& Art:B.Arts)
		{
			if (Art.Link.Mentor!=L.Mentor || Art.Link.Allied!=L.Allied) continue;
			Flash|=Art.Flash>0;
			if (!Result.IsEmpty()) Result+=TEXT("   /   ");
			Result+=M.Teaching(Art.Art).Name;
			if (!Art.Uses) Result+=Summary ? TEXT(" 미발동") : TEXT(" 대기");
			else if (Art.Art==T::Possession || Art.Art==T::Ambush) Result+=FString::Printf(TEXT(" %.1f초"),Art.Amount*.001f);
			else if (Art.Art==T::Passage) Result+=TEXT(" ")+Num(Art.Amount)+TEXT("명");
			else Result+=TEXT(" +")+Num(Art.Amount);
		}
		const float Mid=800+Width*(I-.5f*(Links.Num()-1));
		const float Y=Summary ? 790 : 741;
		Plate(Mid-Width*.5f+4,Y-29,Width-8,58,Base,Flash && !Summary ? Color : Border,7);
		if (!Compact) Icon(4+L.School(),Mid-Width*.5f+32,Y,33);
		const auto Names=Num(L.Mentor+1)+TEXT(" → ")+Num(L.Partner+1)+TEXT("번");
		const FString Title=M.Cities[L.City].Name+(L.Visiting ? TEXT(" 사절   ") : TEXT("    "))+Names+TEXT("   ·   교관 ")+Num(L.Strength)+TEXT("명");
		const FString Chance=L.Visiting && !Summary ? TEXT("   ·   답례 최대 ")+Num(M.Envoys.ThanksRate(L.Foreign,true))+TEXT("%") : FString{};
		const FString Heading=Compact ? (L.Visiting ? TEXT("사절   ")+Names : Names+TEXT("   ·   ")+Num(L.Strength)+TEXT("명")) :
			Width<450 && L.Visiting ? TEXT("사절   ")+Names+Chance : Title+Chance;
		Label(Mid+(Compact ? 0 : 12),Y-12,Heading,15,Team,1);
		if (Placing && Teacher && Partner)
		{
			const auto A=FRealmField::Project(Teacher->At()),Z=FRealmField::Project(Partner->At());
			const auto D=(Z-A).GetSafeNormal(), Side=FVector2D(-D.Y,D.X);
			const auto Offset=Side*(FMath::Abs(D.Y)>.65 ? 45. : 13.);
			const auto Start=A+D*18+Offset,End=Z-D*18+Offset;
			Line(Start.X,Start.Y,End.X,End.Y,Dark,6);
			Line(Start.X,Start.Y,End.X,End.Y,Color,3);
			for (int S:{-1,1})
			{
				const auto Tip=End-D*11+Side*(S*7);
				Line(End.X,End.Y,Tip.X,Tip.Y,Color,3);
			}
			Result=M.Teaching(L.Primary).Name;
			if (L.Legendary) Result+=FString(TEXT("   +   "))+M.Teaching(T(int(L.Primary)+1)).Name;
			if (L.School()==0)
			{
				const bool Same=B.TargetFor(*Teacher)==B.TargetFor(*Partner);
				if (L.Active(T::Refraction) && !Same) Result+=TEXT("   ·   선제 사격");
				else if (L.Active(T::Focus) && Same) Result+=TEXT("   ·   같은 표적");
				else if (L.Active(T::Refraction)) Result+=TEXT("   ·   표적 분산 필요");
				else Result+=TEXT("   ·   표적 다름");
			}
		}
		const bool Hover=FMath::Abs(Mouse.X-Mid)<Width*.5f && FMath::Abs(Mouse.Y-Y)<29;
		FString Caption=Result;
		if (Compact && (L.Legendary || Result.Len()>10))
			Caption=L.Legendary ? FMatch::SchoolName(L.School())+TEXT(" 전술 2종") : M.Teaching(L.Primary).Name;
		if (Hover) Detail=Title+TEXT("      ")+Result+Chance;
		Label(Mid+(Compact ? 0 : 12),Y+11,Caption,Compact ? 14 : 16,Color,1);
	}
	if (!Detail.IsEmpty())
	{
		Plate(380,Summary ? 695 : 646,840,48,Base,Gold,8);
		Label(800,Summary ? 719 : 670,Detail,16,Paper,1);
	}
	if (Summary && B.Arts.ContainsByPredicate([](const auto& A){return A.Link.Allied && A.Link.School()==1 && A.Uses;}))
		Label(800,850,TEXT("아군 보호막으로 막은 피해  ")+Num(B.Absorbed),17,Schools[1],1);
}
