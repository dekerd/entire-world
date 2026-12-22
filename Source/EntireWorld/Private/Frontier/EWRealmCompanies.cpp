#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
const FCompanyProfile& FRealm::CompanyInfo(ECompany Kind)
{
	// HP, attack, reach and attack interval in milliseconds, from T1 to T5.
	static constexpr FCompanyProfile Profiles[]={
		{TEXT("숲 장궁병"),TEXT("사냥꾼 산장"),TEXT("첫 사격 피해 2배"),9,
			{{16,4,380,1300},{25,6,395,1260},{36,9,410,1220},{50,13,425,1180},{69,18,440,1140}}},
		{TEXT("철문 방패병"),TEXT("철문 초소"),TEXT("자신과 주변 아군의 원거리 피해 40% 감소"),9,
			{{32,2,85,1080},{55,4,88,1060},{85,6,92,1040},{125,9,96,1020},{174,12,100,1000}}},
		{TEXT("화약 투척병"),TEXT("화약 공방"),TEXT("폭발 지점 주변의 적에게 피해 50%"),10,
			{{17,5,271,1800},{25,8,283,1750},{35,12,295,1700},{46,17,307,1650},{61,23,319,1600}}},
		{TEXT("붉은 쌍검병"),TEXT("붉은 장막"),TEXT("빠르게 파고들어 원거리 유닛부터 공격"),10,
			{{18,3,85,720},{30,5,88,700},{46,8,92,680},{64,11,96,660},{88,15,100,640}}},
		{TEXT("여명 사제"),TEXT("해돋이 수도원"),TEXT("공격할 때 주변 아군 한 부대의 부상 치료"),10,
			{{18,2,305,1400},{27,3,315,1350},{39,5,325,1300},{55,8,335,1250},{74,11,345,1200}}},
		{TEXT("초원 창기병"),TEXT("청풍 기마장"),TEXT("첫 공격 전 300 이상 이동하면 피해 2배"),11,
			{{23,4,105,1250},{36,6,107,1210},{51,9,110,1170},{73,13,113,1130},{99,18,116,1090}}},
		{TEXT("서리 마법사"),TEXT("서리 첨탑"),TEXT("피격 대상의 이동 속도를 2초간 절반으로 감소"),10,
			{{16,3,363,1300},{24,5,378,1250},{35,7,393,1200},{48,11,408,1150},{67,16,423,1100}}},
		{TEXT("거인 사냥꾼"),TEXT("망치 전당"),TEXT("한 명의 최대 체력이 60 이상인 적에게 피해 2배"),10,
			{{26,4,88,1400},{41,6,90,1350},{60,9,92,1300},{88,14,94,1250},{120,19,96,1200}}},
		// Local school units can only be raised at tiers 3-5.
		{TEXT("천문술사"),TEXT("연구탑"),TEXT("거리 300 이상에서 사격 피해 2배"),12,
			{{},{},{38,8,460,1300},{50,12,475,1250},{68,17,490,1200}}},
		{TEXT("서약 기사"),TEXT("성당"),TEXT("주변 아군이 받을 피해의 3분의 1을 대신 받음"),12,
			{{},{},{98,6,95,1000},{142,9,98,960},{195,13,100,920}}},
		{TEXT("혼불 무당"),TEXT("제단"),TEXT("양쪽 전사자 한 명당 피해 +5% (최대 +100%)"),12,
			{{},{},{42,8,316,1100},{60,12,328,1050},{82,16,340,1000}}},
		{TEXT("균열 검사"),TEXT("공방"),TEXT("전투 시작 직후 가장 먼 적 곁으로 순간이동"),12,
			{{},{},{53,10,95,850},{76,14,99,820},{105,19,102,790}}},
		{TEXT("가시멧돼지"),TEXT("밀밭"),TEXT("근접 공격으로 잃은 체력의 20%를 반사"),9,
			{{19,3,85,1200},{31,5,87,1160},{48,7,89,1120},{72,10,91,1080},{99,14,93,1040}}},
		{TEXT("수정 골렘"),TEXT("광산과 발굴지"),TEXT("체력이 절반을 넘으면 원거리 피해 절반"),11,
			{{30,3,96,1400},{51,5,98,1370},{85,7,100,1340},{125,10,102,1310},{172,14,104,1280}}},
		{TEXT("벼락매"),TEXT("풍차와 연구소"),TEXT("표적 바로 옆 한 부대에 번개가 튀어 피해 50%"),11,
			{{15,3,317,1460},{24,5,329,1420},{37,7,341,1380},{49,10,353,1340},{67,14,365,1300}}},
		{TEXT("안개사슴"),TEXT("목장과 성소"),TEXT("적이 접근하면 한 번 안개 속으로 물러남"),10,
			{{14,3,243,1450},{23,5,255,1410},{35,8,267,1370},{48,11,279,1330},{68,16,291,1290}}}
	};
	static_assert(UE_ARRAY_COUNT(Profiles)==UE_ARRAY_COUNT(Companies)+UE_ARRAY_COUNT(Academies)+UE_ARRAY_COUNT(Beasts));
	static_assert(UE_ARRAY_COUNT(Profiles)==int(ECompany::MistStag));
	check(Kind>=ECompany::Ranger && Kind<=ECompany::MistStag);
	return Profiles[int(Kind)-1];
}

ECompany FRealm::Graduate(int City) const
{
	if (!Cities.IsValidIndex(City)) return ECompany::Regular;
	const auto& C=Cities[City];
	return C.Population>=3 && Works[City].Has(4) && C.School>=0 && C.School<int(UE_ARRAY_COUNT(Academies))
		? Academies[C.School] : ECompany::Regular;
}

bool FRealm::OffersUnit(int City,ECompany Kind) const
{
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly) return false;
	if (Kind==ECompany::Regular || Kind==Graduate(City)) return true;
	return Sites.ContainsByPredicate([=](const auto& Site){ return Site.Supplies(City,Kind); });
}

int FRealm::UnitCost(ECompany Kind)
{
	return Kind==ECompany::Regular ? FCityWorks::RecruitGold : CompanyInfo(Kind).Cost;
}

FString FRealm::UnitName(int City,int Tier,ECompany Kind,int School) const
{
	if (Kind!=ECompany::Regular) return CompanyInfo(Kind).Name;
	if (!Cities.IsValidIndex(City)) return {};
	const auto& C=Cities[City];
	return Lineage::Name(C.Family,Tier,Lineage::Valid(School) ? School : C.School);
}

const FRealmSite* FRealm::CampFor(ECompany Kind) const
{
	if (Kind<ECompany::Ranger || Kind>ECompany::Hunter) return nullptr;
	return Sites.FindByPredicate([Kind](const auto& S){ return S.Company==Kind; });
}

double FRealm::SiteSpace(FVector2D At,double CastleGap) const
{
	double Space=FRealmGlobe::Pole-FMath::Abs(At.Y);
	for (const auto& Town:Cities) Space=FMath::Min(Space,FRealmGlobe::Distance(At,Town.At)-CastleGap);
	for (const auto& S:Sites)
	{
		Space=FMath::Min(Space,FRealmGlobe::Distance(At,S.At));
		if (S.Discovery==EDiscovery::Ferry || S.Wonder==EWonder::Ark)
			Space=FMath::Min(Space,FRealmGlobe::Distance(At,S.Landing));
	}
	for (const auto& H:Leaders) Space=FMath::Min(Space,FRealmGlobe::Distance(At,H.At));
	return Space;
}

// Place independent discoveries without changing the estate deal or extending its roads.
FVector2D FRealm::FindSite(FRandomStream& R,int City,bool Nearby) const
{
	const auto Center=Cities[City].At;
	FVector2D Best=Center;
	double Score=-DBL_MAX;
	for (int I=0;I<192;++I)
	{
		const bool Local=Nearby;
		const double Angle=(I%12+R.FRand())*UE_DOUBLE_PI/6.;
		const double Radius=Local ? R.FRandRange(2060.f,3080.f) : R.FRandRange(3600.f,5650.f);
		const FVector2D Offset(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius);
		if (Local && (Offset.Y<-1800 || Offset.Y>1080)) continue;
		const auto P=FRealmGlobe::Canonical(Center+Offset);
		if (EstateRegion(P)!=City || !Terrain.Dry(P,240)) continue;
		double Space=FMath::Min(1800.,SiteSpace(P,620.));
		if (Space<=Score) continue;
		if (Local)
		{
			// The first outpost can be cleared and the survivors brought home on day one.
			const auto Gate=Approach(City,Leaders[0].At);
			const auto Stop=Contact(P,Gate);
			if (TravelCost(Gate,Stop)+TravelCost(Stop,Approach(City,Stop))>Leaders[0].Reach()) continue;
		}
		for (const auto& Road:Roads)
			for (const auto& Point:Road.Points)
				Space=FMath::Min(Space,1020.+FVector2D::Distance(P,FRealmGlobe::Near(Point,P.X)));
		if (Space>Score) { Best=P; Score=Space; }
		if (Score>=1650 || (Local && Score>=1290)) break;
	}
	return Best;
}

void FRealm::BuildCamps(int32 Seed,FVector2D Outpost)
{
	FRandomStream R(Seed ^ 0x71b5e);
	TArray<ECompany,TInlineAllocator<8>> Deck;
	Deck.Append(Companies,UE_ARRAY_COUNT(Companies));
	for (int I=Deck.Num()-1;I>0;--I) Swap(Deck[I],Deck[R.RandRange(0,I)]);
	// Deal two of each range. The first one is always within sight of the starting castle.
	int Melee=0, Ranged=0, Dealt=0;
	for (auto Kind:Deck)
	{
		const auto& Info=CompanyInfo(Kind);
		int& Count=Info.Grades[0].Range>150 ? Ranged : Melee;
		if (Count==2) continue;
		++Count;
		const auto At=Dealt==0 ? Outpost : FindSite(R,Dealt-1,false);
		auto& S=Sites.AddDefaulted_GetRef();
		S.Name=Info.Camp;
		S.Benefit=FString(Info.Name)+TEXT(" 모집");
		S.At=At;
		S.Company=Kind;
		S.Guards=6+2*Dealt;
		if (++Dealt==4) break;
	}
}

// Leave slots and headcount already allocated to other attackers untouched.
void FRealm::SpawnVanguard(FBattlefront& Wave,int Reserved) const
{
	// Reserve one place within the same weekly headcount for the final commander.
	const int Night=Week();
	const bool Last=Owned()==Cities.Num();
	Wave.EnemyTotal-=int(Last);
	Wave.SpawnEnemies(Reserved+int(Last));
	Wave.EnemyTotal+=int(Last);
	if (Last)
	{
		const FUnitProfile Lord{1200,65,110,2900};
		Wave.Units.Add({INDEX_NONE,1,Wave.Units.Num(),ERaidKind::Raiders,Lord,0,Lord.Health,0,1});
		Wave.Units.Last().Company=ECompany::Warlord;
	}
	// A single specialist from week two. From week six a second, complementary group joins.
	static constexpr ECompany Main[]={ECompany::Ranger,ECompany::Warden,ECompany::Alchemist,ECompany::Shade};
	static constexpr ECompany Support[]={ECompany::Warden,ECompany::Alchemist,ECompany::Shade,ECompany::Ranger};
	const int Plan=(FMath::Max(Night,2)-2)%UE_ARRAY_COUNT(Main);
	const int Line=Wave.Units.Num()-int(Last)-int(Wave.Breakers>0);
	for (int I=0;I<Wave.Units.Num();++I)
	{
		auto& U=Wave.Units[I];
		if (I==Line-1 && Night>=2) U.Company=Main[Plan];
		if (I==Line-2 && Night>=6) U.Company=Support[Plan];
		if (I<Line && U.Company!=ECompany::Regular)
		{
			U.Stats=CompanyInfo(U.Company).Grades[0];
			U.HP=U.Initial*U.Stats.Health;
		}
		if (U.Company==ECompany::Regular) continue;
		const auto P=FBattlefront::Formation(I,Wave.Units.Num()+Reserved,false,U.Stats.Range>150);
		U.X=float(P.X); U.Y=float(P.Y);
	}
}
}
