#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
FRealm::FRealm()
{
	auto Add=[this](FString Name,FVector2D Position,int Tier,int Guard,float PeriodSeconds,bool Friendly)
	{
		FCity City;
		City.Name=Name;
		City.Family=Cities.Num();
		City.At=Position;
		City.Population=Tier;
		Residents[City.Family]=InitialResidents[City.Family]=Tier;
		City.Guard=Guard;
		City.BasePeriod=PeriodSeconds;
		City.Friendly=Friendly;
		City.Fort=Friendly ? 1 : 0;
		City.Health=City.MaxHealth();
		Cities.Add(City);
	};
	Add(TEXT("브랜포드"),{428,509},4,46,5,true);
	Add(TEXT("달샘"),{1297,561},2,14,7,false);
	Add(TEXT("돌마루"),{890,299},3,32,6,true);
	Leaders[0]={TEXT("레온"),{603,467},{},{},8};
	Leaders[1]={TEXT("세린"),{1064,485},{},{},6};
	Sites[0]={TEXT("제재소"),TEXT("인구 성장 비용 20% 감소"),{211,302},9};
	Sites[1]={TEXT("채석장"),TEXT("성벽 강화 비용 20% 감소"),{1090,224},12};
	Sites[2]={TEXT("별빛 성소"),TEXT("태양의 성배  ·  유물 +1"),{803,548},18};
	Sites[3]={TEXT("늑대 소굴"),TEXT("늑대 처치  ·  레벨 +1  ·  부적 +1"),{614,177},15};
	Lines[0].Name=TEXT("서부 전선");
	Lines[1].Name=TEXT("북부 전선");
	Lines[1].Gate=2;
	Lines[0].Threat=25;
	Lines[1].Threat=20;
	Allocate(0,0,19);
	Allocate(2,0,6);
	Allocate(0,1,9);
	Allocate(2,1,12);
}

int FRealm::Owned() const
{
	int N=0;
	for (const auto& C : Cities) N+=C.Friendly;
	return N;
}

int FRealm::Reserve(int City) const
{
	return Cities[City].Guard-Lines[0].Battle.Levy[City]-Lines[1].Battle.Levy[City];
}

float FRealm::Period(int City) const
{
	const auto& C=Cities[City];
	return C.BasePeriod*(C.School==3 ? .75f : 1.f)/(1+.12f*(Residents[City]-InitialResidents[City]));
}

int FRealm::Cost(int City,int Upgrade) const
{
	const auto& C=Cities[City];
	if (Upgrade==0) return (30+20*Residents[City])*(Sites[0].Taken ? 4 : 5)/5;
	if (Upgrade==1) return (35+25*C.Fort)*(Sites[1].Taken ? 4 : 5)/5;
	return Upgrade==2 ? C.UpgradeCost() : 30;
}

bool FRealm::Invest(int City,int Upgrade)
{
	if (Phase!=ERoundStage::Manage || !Cities.IsValidIndex(City) || Upgrade<0 || Upgrade>6) return false;
	auto& C=Cities[City];
	const int Price=Cost(City,Upgrade);
	if (!C.Friendly || Price<=0 || Price>Wealth) return false;
	if (Upgrade>=3)
	{
		if (C.School>=0 || !Tokens[Upgrade-3]) return false;
		C.School=Upgrade-3;
		--Tokens[C.School];
	}
	else if (!Upgrade) ++Residents[City];
	else if (Upgrade==1) { ++C.Fort; C.Health=C.MaxHealth(); }
	else ++C.UnitRank;
	Wealth-=Price;
	return true;
}

int FDefense::Sent() const
{
	int N=0;
	for (int Count : Battle.Levy) N+=Count;
	return N;
}

int FDefense::Survivors(bool Friendly) const
{
	int N=0;
	for (const auto& U : Battle.Units) if (U.Friendly()==Friendly) N+=U.Count();
	return N;
}

bool FRealm::Allocate(int City,int Front,int Amount)
{
	if (Phase!=ERoundStage::Manage || !Cities.IsValidIndex(City) || !Cities[City].Friendly || !FMath::IsWithinInclusive(Front,0,1)) return false;
	auto& B=Lines[Front].Battle;
	if (Amount<0 || Amount>Reserve(City)+B.Levy[City]) return false;
	B.Levy[City]=Amount;
	B.Ranks[City]=Amount ? 1 : 0;
	return true;
}

bool FRealm::Attack(int Count)
{
	if (Phase!=ERoundStage::Manage || Expedition || Cities[1].Friendly || Count<=0 || Count>Reserve(2) || Remaining<12) return false;
	Cities[2].Guard-=Count;
	Expedition=Count;
	March=12;
	return true;
}

void FRealm::CompleteMarch()
{
	auto& C=Cities[1];
	if (Expedition>C.Guard)
	{
		C.Guard=Expedition-C.Guard;
		C.Friendly=true;
		Notify(TEXT("달샘 해방  ·  달빛 술사를 전선에 보낼 수 있습니다"));
	}
	else
	{
		C.Guard-=Expedition;
		Notify(TEXT("원정 실패  ·  달샘 수비군이 감소했습니다"));
	}
	Expedition=0;
	March=0;
}

void FCommander::Move(FVector2D Destination,float Seconds)
{
	From=At;
	To=Destination;
	Duration=Remaining=Seconds;
}

static int TravelTime(FVector2D A,FVector2D B)
{
	return FMath::CeilToInt(FVector2D::Distance(A,B)/13.);
}

int FRealm::ETA(int Hero,int Front) const
{
	const auto& H=Leaders[Hero];
	const auto Gate=Cities[Lines[Front].Gate].At;
	if (H.Site>=0 || H.Delivering) return FMath::CeilToInt(H.Remaining)+TravelTime(H.To,Gate);
	return H.Front==Front ? FMath::CeilToInt(H.Remaining) : TravelTime(H.At,Gate);
}

bool FRealm::Available(int Site) const
{
	return Site>=0 && Site<4 && !Sites[Site].Taken && Leaders[0].Site!=Site && Leaders[1].Site!=Site;
}

bool FRealm::Explore(int Hero,int Site)
{
	if (Phase!=ERoundStage::Manage || Hero<0 || Hero>1 || !Available(Site)) return false;
	auto& H=Leaders[Hero];
	if (H.Site>=0 || H.Delivering) return false;
	H.Site=Site;
	H.Move(Sites[Site].At,Sites[Site].Seconds);
	return true;
}

bool FRealm::Assign(int Hero,int Front)
{
	if (Phase!=ERoundStage::Manage || Hero<0 || Hero>1 || Front<0 || Front>1) return false;
	auto& H=Leaders[Hero];
	if (Leaders[1-Hero].Front==Front) return false;
	if (H.Delivering) return false;
	H.Front=H.Front==Front ? -1 : Front;
	if (H.Site<0)
	{
		H.Remaining=0;
		if (H.Front>=0)
		{
			const auto Target=Cities[Lines[Front].Gate].At;
			H.Move(Target,TravelTime(H.At,Target));
		}
	}
	return true;
}

bool FRealm::CanOffer(int Hero) const
{
	const auto& H=Leaders[Hero];
	return H.Chalice && H.Site<0 && !H.Delivering && H.At.Equals(Cities[0].At,1.);
}

bool FRealm::Offer(int Hero)
{
	if (Phase!=ERoundStage::Manage || Hero<0 || Hero>1) return false;
	auto& H=Leaders[Hero];
	if (!H.Chalice || H.Site>=0 || H.Delivering) return false;
	if (CanOffer(Hero))
	{
		H.Chalice=false;
		Cities[0].Population=5;
		Notify(TEXT("브랜포드 전설 승급  ·  태양 성기사"));
	}
	else
	{
		H.Front=-1;
		H.Delivering=true;
		H.Move(Cities[0].At,TravelTime(H.At,Cities[0].At));
	}
	return true;
}

void FRealm::UpdateHero(int Hero,float Seconds)
{
	auto& H=Leaders[Hero];
	if (H.Remaining<=0) return;
	H.Remaining=FMath::Max(0.f,H.Remaining-Seconds);
	H.At=FMath::Lerp(H.From,H.To,1.-H.Remaining/H.Duration);
	if (H.Remaining>.0001f) return;
	H.Remaining=0;
	H.At=H.To;
	if (H.Site>=0)
	{
		auto& S=Sites[H.Site];
		S.Taken=true;
		if (H.Site==2) { H.Chalice=true; ++Tokens[3]; }
		if (H.Site==3) { ++H.Level; ++Tokens[2]; }
		Notify(S.Name+TEXT("  ·  ")+S.Benefit);
		H.Site=-1;
	}
	if (H.Delivering) Notify(H.Name+TEXT("  ·  브랜포드 도착, 성배 봉헌 가능"));
	H.Delivering=false;
	if (H.Front>=0)
	{
		const auto Gate=Cities[Lines[H.Front].Gate].At;
		H.Move(Gate,TravelTime(H.At,Gate));
	}
}

void FRealm::Notify(FString Text)
{
	Notice=MoveTemp(Text);
	NoticeTime=3;
}

void FRealm::StartBattle()
{
	if (Phase!=ERoundStage::Manage) return;
	// A voluntary early start recalls troops that have not reached the siege.
	Cities[2].Guard+=Expedition;
	Expedition=0;
	Phase=ERoundStage::Fight;
	NoticeTime=0;
	for (int I=0;I<2;++I)
	{
		auto& L=Lines[I];
		auto& B=L.Battle;
		for (int H=0;H<2;++H)
			if (Leaders[H].Front==I && !ETA(H,I)) L.Leader=H;
		for (int J=0;J<Cities.Num();++J) Cities[J].Guard-=B.Levy[J];
		B.EnemyTotal=L.Threat;
		B.Breakers=4;
		B.Spawn(Cities);
		// Occupied Moonwell replaces one northern infantry stack at fixed wave size.
		if (I==1 && !Cities[1].Friendly)
		{
			auto& Moonwell=Cities[1];
			for (auto& U : B.Units)
			{
				if (U.Friendly() || U.Kind!=ERaidKind::Infantry || U.Initial>Moonwell.Guard) continue;
				Moonwell.Guard-=U.Initial;
				U.EnemyFamily=Moonwell.Family;
				U.Tier=Moonwell.Population;
				U.Stats=Moonwell.Recruits();
				U.HP=U.Stats.Health*U.Initial;
				U.X+=120;
				break;
			}
		}
		for (auto& U : B.Units)
		{
			if (!U.Friendly() && U.EnemyFamily<0)
			{
				U.Stats.Health*=3;
				U.Stats.Attack*=3;
				U.HP=U.Stats.Health*U.Initial;
			}
			else if (U.Friendly() && L.Leader>=0) U.Stats.Attack+=Leaders[L.Leader].Level/3;
		}
	}
}

bool FRealm::Cast(int Front)
{
	if (Phase!=ERoundStage::Fight || Front<0 || Front>1) return false;
	auto& L=Lines[Front];
	if (L.Battle.Stage!=ERoundStage::Fight || L.Leader<0 || L.SpellUsed) return false;
	L.SpellUsed=true;
	for (auto& U : L.Battle.Units)
	{
		if (L.Leader==0 && !U.Friendly()) U.Cooldown+=3;
		if (L.Leader==1 && U.Friendly()) U.Stats.Interval*=.65f;
	}
	Notify(L.Leader==0 ? TEXT("레온  ·  적 공격 3초 지연") : TEXT("세린  ·  아군 공격 간격 35% 감소"));
	return true;
}

void FRealm::Settle()
{
	for (auto& L : Lines)
		for (int I=0;I<Cities.Num();++I)
			Cities[I].Guard+=L.Battle.Levy[I]-L.Battle.Fallen[I];
	for (auto& L : Lines)
	{
		if (L.Held) continue;
		auto& C=Cities[L.Gate];
		const int Pressure=FMath::Max(0,L.Survivors(false)-4*C.Fort);
		L.Breached=Pressure>C.Guard;
		C.Friendly=!L.Breached;
		C.Guard=FMath::Abs(C.Guard-Pressure);
	}
	Phase=ERoundStage::Report;
}

void FRealm::Tick(float Seconds)
{
	if (!Started || Seconds<=0 || Phase==ERoundStage::Report) return;
	NoticeTime-=Seconds;
	if (Phase==ERoundStage::Fight)
	{
		bool Done=true;
		for (auto& L : Lines)
		{
			if (L.Battle.Stage==ERoundStage::Report) continue;
			const auto Result=L.Battle.Step(Seconds);
			if (Result==EPhase::Playing && L.Battle.FightSeconds<60) { Done=false; continue; }
			L.Held=Result==EPhase::Won;
			L.Battle.Stage=ERoundStage::Report;
		}
		if (Done) Settle();
		return;
	}
	Seconds=FMath::Min(Seconds,Remaining);
	Remaining-=Seconds;
	Taxes+=Seconds;
	while (Taxes>=5) { Taxes-=5; Wealth+=Income(); }
	for (int I=0;I<Cities.Num();++I)
	{
		auto& C=Cities[I];
		C.Production+=Seconds/Period(I);
		while (C.Production>=1.f-1.e-5f) { ++C.Guard; --C.Production; }
	}
	for (int I=0;I<2;++I) UpdateHero(I,Seconds);
	if (Expedition && (March-=Seconds)<=0) CompleteMarch();
	if (Remaining<=0) StartBattle();
}
}
