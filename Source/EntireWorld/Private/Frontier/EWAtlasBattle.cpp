#include "EW/Frontier/EWRealmAtlas.h"

namespace EW::Frontier
{
namespace
{
using MonsterSkill=ECitySkill;
bool Weighed(const FFrontUnit& Judge,const FFrontUnit& Target)
{
	const int Limit=Judge.Stats.Empowered ? 50 : 35;
	return int64(Target.HP)*100<=int64(Target.Initial)*Target.Stats.Health*Limit;
}

int InFront(const FFrontUnit& U)
{
	return FMath::Min(FUnitProfile::FrontRank,U.Count());
}

int MonsterBit(ECitySkill Type)
{
	return 1<<(int(Type)-int(ECitySkill::Fold));
}

int Projected(const FFrontUnit& U,const FFrontIntent& O)
{
	return FMath::Max(0,U.HP+O.Healing-O.Damage);
}
}

void FBattlefront::RecordMonster(const TCHAR* Caption,int Value,int Score)
{
	if (Score<=Monsters.Peak) return;
	Monsters.Peak=Score;
	MonsterHighlight=FString(Caption)+FString::FromInt(Value);
}

void FMonsterBattle::Signal(FVector2D From,FVector2D To,const TCHAR* Text,bool Allied)
{
	Signals.Add({From,To,Text,Allied});
}

void FMonsterBattle::Gift(EProvince Province,FVector2D At)
{
	Triggered|=1<<int(Province);
	Signal(At,At,Atlas::Domain(Province).Gift,true);
}

FVector2D FFrontUnit::AimAt(const FFrontUnit& Other) const
{
	auto Point=Other.At();
	if (Stats.Skill==ECitySkill::Horizon && FMath::Abs(Point.Y-Y)>FBattlefront::HalfDepth)
		Point.Y+=Point.Y<Y ? 2*FBattlefront::HalfDepth : -2*FBattlefront::HalfDepth;
	return Point;
}

double FFrontUnit::PriorityOf(const FFrontUnit& Other) const
{
	const double Gap=(AimAt(Other)-At()).SizeSquared();
	// Only the choice changes. A judge must still approach on foot and can be intercepted.
	if (Stats.Skill==ECitySkill::Judgement && Gap<=390.*390. && Weighed(*this,Other)) return Gap-400.*400.;
	return Gap;
}

void FBattlefront::BeginMonsters()
{
	auto& M=Monsters;
	M.Enabled=M.Boons || M.Magnet || M.Whistle || M.SecondLife;
	FFrontUnit* Longest=nullptr;
	for (auto& U:Units)
	{
		if (U.Stats.Skill>=ECitySkill::Fold) M.Enabled=true;
		U.Branch.Start=U.At();
		if (U.Company==ECompany::Regular && Lineage::Bound(U.Tier,U.Stats.School)>=0 &&
			Lineage::Path(U.Stats.Family,U.Stats.School)) M.Enabled=Lineages.Active=true;
		if (!U.Friendly() && (!Longest || Longest->Stats.Range<U.Stats.Range)) Longest=&U;
	}
	if (M.Whistle && Longest) Longest->Hesitate=true;
}

int FBattlefront::MonsterPower(FFrontUnit& U,const FFrontUnit& Target,int Power)
{
	const auto Type=U.Stats.Skill;
	if (Type==MonsterSkill::Iron && U.Teeth>0) Power+=(Power*U.Teeth+2)/5;
	if (Type==MonsterSkill::Judgement && Weighed(U,Target))
	{
		Power*=2;
		Monsters.Signal(U.At(),Target.At(),TEXT("심장 재판"),U.Friendly());
	}
	if (Type==MonsterSkill::Horizon && FMath::Abs(Target.Y-U.Y)>HalfDepth)
	{
		if (U.Stats.Empowered) Power+=(Power+1)/2;
		Monsters.Signal(U.At(),Target.At(),TEXT("하늘바다"),U.Friendly());
	}
	if (U.StoredDream>0)
	{
		Power+=U.StoredDream;
		U.StoredDream=0;
		Monsters.Signal(U.At(),Target.At(),TEXT("꿈 돌려주기"),U.Friendly());
	}
	return Power;
}

// A stored dream and newly grown teeth can only be spent on later ticks.
// This keeps the order of the two armies from deciding who gets a boost.
void FBattlefront::MonsterGuard(TArrayView<FFrontIntent> Orders,int Target,const FFrontUnit& Source,int& Damage,bool Contact)
{
	auto& V=Units[Target];
	if (Damage<=0) return;
	if (V.PaperGuard)
	{
		Damage=0;
		V.PaperGuard=false;
		Monsters.Signal(Source.At(),V.At(),TEXT("종이 대역"),V.Friendly());
		return;
	}
	if (V.Stats.Skill==MonsterSkill::Iron && Contact)
	{
		++Orders[Target].Teeth;
		Orders[Target].NativeTarget=UnitAtSlot(Source.Friendly(),Source.Slot);
	}
	if (V.Stats.Skill!=MonsterSkill::Dream || V.UsedTrait) return;
	V.UsedTrait=true;
	Orders[Target].NativeTarget=UnitAtSlot(Source.Friendly(),Source.Slot);
	const int Eat=FMath::Min(Damage,InFront(V)*(V.Stats.Empowered ? 13 : 8));
	int Friend=Target;
	double Best=DBL_MAX;
	for (int J=0;J<Units.Num();++J)
	{
		if (J==Target || Units[J].Friendly()!=V.Friendly()) continue;
		const double D=(Units[J].At()-V.At()).SizeSquared();
		if (D<Best) { Best=D; Friend=J; }
	}
	if (V.Friendly()) RecordMonster(TEXT("바쿠가 삼킨 피해   "),Eat,Eat);
	Damage-=Eat;
	Orders[Friend].Dream+=Eat;
	Monsters.Signal(V.At(),Units[Friend].At(),TEXT("꿈 먹기"),V.Friendly());
}

int FBattlefront::HookTarget(const FFrontUnit& Holder) const
{
	if (Holder.Stats.Skill!=ECitySkill::Hook || Holder.HP<=0) return INDEX_NONE;
	int Target=INDEX_NONE;
	double Best=-1.;
	for (int J=0;J<Units.Num();++J)
	{
		const auto& V=Units[J];
		if (V.HP<=0) continue;
		if (V.Friendly()==Holder.Friendly())
		{
			// One rope per side. Break a tie by slot, even after array compaction.
			if (V.Stats.Skill==ECitySkill::Hook && (V.Count()>Holder.Count() ||
				(V.Count()==Holder.Count() && V.Slot<Holder.Slot))) return INDEX_NONE;
			continue;
		}
		const double D=(V.At()-Holder.At()).SizeSquared();
		if (D>Best) { Best=D; Target=J; }
	}
	return Target;
}

int FBattlefront::HookDirection(const FFrontUnit& Holder,const FFrontUnit& Other)
{
	if (Holder.Count()==Other.HookWeight() || (Holder.At()-Other.At()).SizeSquared()<=FMath::Square(HookGap)) return 0;
	const bool Win=Holder.Count()>Other.HookWeight();
	if ((Win ? Other : Holder).Company==ECompany::Warlord) return 0;
	return Win ? 1 : -1;
}

void FBattlefront::MonsterOrders(TArrayView<FFrontIntent> Orders,float Delta)
{
	auto& M=Monsters;
	for (auto& S:M.Signals) S.Time-=Delta;
	M.Signals.RemoveAll([](const auto& S){ return S.Time<=0; });
	// Every formation's basic attack and walking destination are already known.
	// Collect movement before checking the whale's mouth, independent of slot order.
	auto CanMove=[&](int J)
	{
		return !Orders[J].Displaced && Units[J].Company!=ECompany::Warlord;
	};
	auto Pull=[&](int J,FVector2D To,double Distance,double Gap)
	{
		const auto D=To-Orders[J].At;
		const double Step=FMath::Min(Distance,D.Size()-Gap);
		if (Step<=0 || !CanMove(J)) return false;
		Orders[J].At+=D.GetSafeNormal()*Step;
		Orders[J].Displaced=true;
		return true;
	};
	for (int I=0;I<Units.Num();++I)
	{
		auto& U=Units[I];
		const auto& Act=Orders[I];
		const auto Type=U.Stats.Skill;
		if (Type<MonsterSkill::Fold || Act.Betray || Act.Waiting) continue;
		const bool Ally=U.Friendly();
		int& Spent=M.Spent[int(Ally)];
		if (Spent & MonsterBit(Type)) continue;
		if (Type==MonsterSkill::Hook && FightSeconds>=HookTime)
		{
			const int Target=HookTarget(U);
			if (Target<0) continue;
			Spent|=MonsterBit(Type);
			const auto& V=Units[Target];
			const int Weight=V.HookWeight();
			const bool Win=U.Count()>Weight;
			const int Light=Win ? Target : I, Heavy=Win ? I : Target;
			const bool Moved=U.Count()!=Weight && Pull(Light,Orders[Heavy].At,U.Stats.Empowered ? 650. : 430.,HookGap);
			if (Moved) Orders[I].NativeTarget=Target;
			M.Signal(U.At(),V.At(),!Moved ? TEXT("팽팽한 줄") : Win ? TEXT("꼬리손") : TEXT("역으로 끌려감"),Ally);
			if (Win && Moved && Ally && M.Ready(EProvince::Ocean))
			{
				const auto Center=Orders[Target].At;
				M.Gift(EProvince::Ocean,Center);
				for (int J=0;J<Units.Num();++J)
					if (!Units[J].Friendly() && J!=Target && (Units[J].At()-V.At()).SizeSquared()<=350.*350.)
						Pull(J,Center,460.,FriendlySpacing);
			}
		}
		if (Type==MonsterSkill::Stilt && CanMove(I))
		{
			int Patient=INDEX_NONE;
			double Best=FMath::Square(U.Stats.Empowered ? 650. : 390.);
			for (int J=0;J<Units.Num();++J)
			{
				const auto& V=Units[J];
				if (J==I || V.Friendly()!=Ally || V.HP*2>V.Initial*V.Stats.Health || !CanMove(J)) continue;
				const double D=(V.At()-U.At()).SizeSquared();
				if (D<=Best) { Best=D; Patient=J; }
			}
			if (Patient<0) continue;
			Spent|=MonsterBit(Type);
			Orders[I].NativeTarget=Patient;
			Swap(Orders[I].At,Orders[Patient].At);
			Orders[I].Displaced=Orders[Patient].Displaced=true;
			M.Signal(U.At(),Units[Patient].At(),TEXT("문턱 넘기"),Ally);
			if (Ally && M.Ready(EProvince::Peaks))
			{
				Units[Patient].PaperGuard=true;
				M.Gift(EProvince::Peaks,Orders[Patient].At);
			}
		}
		if (!Act.Opening || Act.StrikeAt<0 || (Type!=MonsterSkill::Fold && Type!=MonsterSkill::Story)) continue;
		const auto& V=Units[Act.StrikeAt];
		const bool Fold=Type==MonsterSkill::Fold;
		int Other=INDEX_NONE;
		double Best=Fold ? 115. : 300.*300.;
		for (int J=0;J<Units.Num();++J)
		{
			const auto& W=Units[J];
			if (W.Friendly()==Ally || J==Act.StrikeAt) continue;
			if (Fold)
			{
				if (!CanMove(J) || FMath::Abs(V.Y-W.Y)>(U.Stats.Empowered ? 300 : 180)) continue;
				const double Depth=(W.X-V.X)*(V.X>=U.X ? 1 : -1);
				if (Depth>Best) { Best=Depth; Other=J; }
			}
			else
			{
				const double D=(W.At()-V.At()).SizeSquared();
				if (D<Best) { Best=D; Other=J; }
			}
		}
		if (Other<0) continue;
		Spent|=MonsterBit(Type);
		Orders[I].NativeTarget=Act.StrikeAt;
		if (Fold) Pull(Other,Orders[Act.StrikeAt].At,Length,FriendlySpacing+2);
		else M.Threads.Add({V.Friendly(),V.Slot,Units[Other].Slot,U.Stats.Empowered ? 55 : 35});
		M.Signal(Units[Other].At(),V.At(),Fold ? TEXT("접힌 산길") : TEXT("이야기실"),Ally);
	}
	for (int I=0;I<Units.Num();++I)
	{
		auto& U=Units[I];
		const auto& Act=Orders[I];
		if (Act.Betray || Act.Waiting) continue;
		const auto Type=U.Stats.Skill;
		const bool Ally=U.Friendly();
		if (Type==MonsterSkill::Maw && !U.UsedTrait)
		{
			const double Radius=U.Stats.Empowered ? 235. : 185.;
			TArray<int,TInlineAllocator<Slots>> Inside;
			for (int J=0;J<Units.Num();++J)
				if (Units[J].Friendly()!=Ally && (Orders[J].At-Act.At).SizeSquared()<=Radius*Radius) Inside.Add(J);
			if (Inside.Num()>=2)
			{
				if (Ally) RecordMonster(TEXT("한입에 덮친 부대   "),Inside.Num(),Inside.Num()*InFront(U)*U.Stats.Attack);
				U.UsedTrait=true;
				Orders[I].NativeTarget=Inside[0];
				M.Signal(Act.At,Act.At,TEXT("갈비 덫"),Ally);
				for (int J:Inside) QueueDamage(Orders,U,J,InFront(U)*U.Stats.Attack,Type);
			}
		}
		if (Act.StrikeAt<0) continue;
		const auto& V=Units[Act.StrikeAt];
		if (Type==MonsterSkill::Ember && Act.Opening)
		{
			M.Flames.Add({V.At(),Ally,FMath::Max(1,(Act.Strength+2)/4),U.Stats.Empowered ? 175 : 130,FightSeconds+1});
			M.Signal(U.At(),V.At(),TEXT("불눈"),Ally);
		}
		if (Type==MonsterSkill::Thorn)
		{
			const auto Ray=(V.At()-U.At()).GetSafeNormal();
			int Pierce=INDEX_NONE;
			double Best=330.;
			for (int J=0;J<Units.Num();++J)
			{
				if (J==Act.StrikeAt || Units[J].Friendly()==Ally) continue;
				const auto Offset=Units[J].At()-V.At();
				const double Depth=FVector2D::DotProduct(Offset,Ray);
				if (Depth<=0 || Depth>=Best || (Offset-Depth*Ray).SizeSquared()>68.*68.) continue;
				Pierce=J;
				Best=Depth;
			}
			if (Pierce!=INDEX_NONE)
			{
				QueueDamage(Orders,U,Pierce,(Act.Strength*(U.Stats.Empowered ? 9 : 6)+5)/10,Type);
				Strikes.Last().From=V.At();
				if (!U.UsedTrait) M.Signal(V.At(),Units[Pierce].At(),TEXT("꼬리 가시"),Ally);
				U.UsedTrait=true;
			}
		}
		if (Type==MonsterSkill::Hydra && U.Count()<U.Initial)
		{
			const int Heads=FMath::Min(2,U.Initial-U.Count());
			int Previous=INDEX_NONE;
			for (int H=0;H<Heads;++H)
			{
				int Extra=INDEX_NONE;
				double Best=200.*200.;
				for (int J=0;J<Units.Num();++J)
				{
					if (J==Previous || J==Act.StrikeAt || Units[J].Friendly()==Ally) continue;
					const double D=(Units[J].At()-U.At()).SizeSquared();
					if (D<Best) { Best=D; Extra=J; }
				}
				if (Extra<0) break;
				Previous=Extra;
				if (Ally)
				{
					++M.ExtraHits;
					RecordMonster(TEXT("히드라의 추가 타격   "),M.ExtraHits,M.ExtraHits*U.Stats.Attack);
				}
				QueueDamage(Orders,U,Extra,(Act.Strength*(U.Stats.Empowered ? 3 : 2)+2)/4,Type);
				if (!U.UsedTrait) M.Signal(U.At(),Units[Extra].At(),TEXT("갈라지는 목"),Ally);
				U.UsedTrait=true;
			}
		}
	}
	ForestOrders(Orders);
	for (auto& Fire:M.Flames)
	{
		if (Fire.Next>FightSeconds+.0001f) continue;
		Fire.Next+=1;
		--Fire.Pulses;
		// The fire belongs to the ground after the shooter dies. It is still ranged damage.
		const FFrontUnit Flame{Fire.Allied ? 0 : INDEX_NONE,1,INDEX_NONE,ERaidKind::Unknown,
			{1,Fire.Power,Fire.Radius+200,1000},float(Fire.Center.X),1,float(Fire.Center.Y)};
		for (int J=0;J<Units.Num();++J)
			if (Units[J].Friendly()!=Fire.Allied && (Orders[J].At-Fire.Center).SizeSquared()<=FMath::Square(Fire.Radius))
				QueueDamage(Orders,Flame,J,Fire.Power,MonsterSkill::Ember);
	}
	M.Flames.RemoveAll([](const auto& Flame){return Flame.Pulses<=0;});
	// Each army can spin one thread. Sample both wounds before writing either one.
	for (int I=M.Threads.Num()-1;I>=0;--I)
	{
		const auto Link=M.Threads[I];
		const int A=UnitAtSlot(Link.Allied,Link.A), B=UnitAtSlot(Link.Allied,Link.B);
		if (A<0 || B<0) { M.Threads.RemoveAt(I); continue; }
		const int P=FMath::Min(Units[A].HP,Orders[A].Damage);
		const int Q=FMath::Min(Units[B].HP,Orders[B].Damage);
		auto Share=[&](int From,int To,int Wound)
		{
			if (!Wound) return;
			const int Pain=FMath::Max(1,(Wound*Link.Percent+50)/100);
			Orders[To].Damage+=Pain;
			if (!Link.Allied)
			{
				M.SharedWounds+=Pain;
				RecordMonster(TEXT("이야기실로 옮긴 피해   "),M.SharedWounds,M.SharedWounds);
			}
			Strikes.Add({Units[From].At(),Units[To].At(),Pain,!Link.Allied,false,0,ECompany::Regular,false,0,false,true,MonsterSkill::Story});
		};
		Share(A,B,P);
		Share(B,A,Q);
	}
}

void FBattlefront::MonsterBoon(TArrayView<FFrontIntent> Orders)
{
	auto& M=Monsters;
	ForestBoon(Orders);
	auto Nearest=[&](int I,bool Allied)
	{
		int Pick=INDEX_NONE;
		double Best=DBL_MAX;
		for (int J=0;J<Units.Num();++J)
		{
			if (J==I || Units[J].Friendly()!=Allied || Projected(Units[J],Orders[J])<=0) continue;
			const double D=(Units[J].At()-Units[I].At()).SizeSquared();
			if (D<Best) { Best=D; Pick=J; }
		}
		return Pick;
	};
	// Interventions happen before recording actual losses. No revival is counted as a negative death.
	for (int I=0;I<Units.Num();++I)
	{
		auto& U=Units[I];
		auto& O=Orders[I];
		if (!U.Friendly()) continue;
		if (!Projected(U,O) && M.SecondLife)
		{
			M.SecondLife=false;
			O.Damage=U.HP+O.Healing-1;
			M.Signal(U.At(),U.At(),TEXT("내일의 잠"),true);
		}
		if (O.StrikeAt>=0 && M.Ready(EProvince::Crown))
		{
			M.Gift(EProvince::Crown,U.At());
			U.Cooldown=0;
		}
		const int After=Projected(U,O);
		if (After>0 && After*2<=U.Initial*U.Stats.Health && After<U.HP && M.Ready(EProvince::March))
		{
			M.Gift(EProvince::March,U.At());
			O.Healing+=(U.HP-After+1)/2;
		}
		const int Remaining=Projected(U,O);
		if (Remaining>(U.Count()-1)*U.Stats.Health) continue;
		if (M.Magnet)
		{
			M.Magnet=false;
			for (auto& Friend:Units) if (Friend.Friendly()) ++Friend.Stats.Attack;
			M.Signal(U.At(),U.At(),TEXT("자석 이빨"),true);
		}
		if (M.Ready(EProvince::Foundry))
		{
			const int Other=Nearest(I,true);
			if (Other<0) continue;
			const int Enemy=Nearest(Other,false);
			if (Enemy<0) continue;
			const auto& Friend=Units[Other];
			M.Gift(EProvince::Foundry,Friend.At());
			QueueDamage(Orders,Friend,Enemy,InFront(Friend)*Friend.Stats.Attack,ECitySkill::Iron);
		}
	}
	for (int I=0;I<Units.Num();++I)
	{
		auto& U=Units[I];
		const auto& O=Orders[I];
		U.StoredDream+=O.Dream;
		if (O.Teeth && U.Teeth<(U.Stats.Empowered ? 5 : 3))
		{
			U.Teeth=FMath::Min(U.Teeth+O.Teeth,U.Stats.Empowered ? 5 : 3);
			M.Signal(U.At(),U.At(),TEXT("쇠 먹기"),U.Friendly());
		}
		if (!U.Friendly() && Projected(U,O)==0 && M.Ready(EProvince::Night))
		{
			const int Chase=Nearest(I,false);
			if (Chase<0) continue;
			const auto To=Orders[Chase].At;
			M.Gift(EProvince::Night,To);
			M.Flames.Add({To,true,FMath::Clamp(U.Initial*U.Stats.Attack/3,4,35),150,FightSeconds+1});
		}
	}
}
}
