#include "EW/Frontier/EWRealmLineage.h"
#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
bool Lineage::FBattle::Fired(int Family,int School,bool Allied) const
{
	return Events.ContainsByPredicate([=](const FEvent& E)
	{
		return E.Allied==Allied && E.Family==Family && E.School==School;
	});
}

const Lineage::FEvent* Lineage::FBattle::Best(bool Allied) const
{
	const FEvent* Pick=nullptr;
	for (const auto& E:Events)
		if (E.Allied==Allied && (!Pick || E.Tier>Pick->Tier)) Pick=&E;
	return Pick;
}

// Indices are valid only for this simultaneous combat step. Anything persistent
// (a delayed arrow, a bond, a recorded cast) uses allegiance and formation slot.
struct FLineageOrders
{
	using A=Lineage::EAction;
	using T=Lineage::ETrigger;
	using FGroup=TArray<int,TInlineAllocator<FBattlefront::Slots>>;
	struct FCast
	{
		int I, Target, Patient, Power;
		const Lineage::FPath* Path;
	};
	struct FPending
	{
		int Shield=0;
		bool Reflect=false, Marked=false;
	};

	FBattlefront& B;
	TArray<FFrontUnit>& Units;
	TArrayView<FFrontIntent> Orders;
	Lineage::FBattle& State;
	TArray<FPending,TInlineAllocator<2*FBattlefront::Slots>> Pending;
	TArray<FCast,TInlineAllocator<2*FBattlefront::Slots>> Ready;
	int Deaths=0;
	bool Moved=false;
	explicit FLineageOrders(FBattlefront& Battle,TArrayView<FFrontIntent> Actions)
		: B(Battle), Units(Battle.Units), Orders(Actions), State(Battle.Lineages)
	{
		Pending.SetNum(Units.Num());
	}
	int HP(int J) const
	{
		return FMath::Max(0,Units[J].HP+Orders[J].Healing-Orders[J].Damage);
	}
	int Missing(int J) const
	{
		return FMath::Max(0,Units[J].Count()*Units[J].Stats.Health-HP(J));
	}
	int Casualties(int J) const
	{
		return Units[J].Count()-FMath::DivideAndRoundUp(HP(J),Units[J].Stats.Health);
	}
	static int Power(int Strength,int Percent)
	{
		return FMath::Max(1,(Strength*Percent+50)/100);
	}

	template <typename Filter,typename Score>
	int Choose(Filter Accept,Score Value) const
	{
		int Best=INDEX_NONE;
		double Cost=DBL_MAX;
		for (int J=0;J<Units.Num();++J)
		{
			if (!Accept(J)) continue;
			const double V=Value(J);
			if (Best<0 || V<Cost || (V==Cost && Units[J].Slot<Units[Best].Slot))
			{
				Best=J;
				Cost=V;
			}
		}
		return Best;
	}
	FGroup Around(bool Allied,FVector2D At,double Radius,int Exclude=INDEX_NONE) const
	{
		FGroup Found;
		for (int J=0;J<Units.Num();++J)
		{
			if (J!=Exclude && Units[J].Friendly()==Allied && (Orders[J].At-At).SizeSquared()<=Radius*Radius)
				Found.Add(J);
		}
		Found.Sort([&](int J,int K)
		{
			const double Left=(Orders[J].At-At).SizeSquared(),Right=(Orders[K].At-At).SizeSquared();
			return Left==Right ? Units[J].Slot<Units[K].Slot : Left<Right;
		});
		return Found;
	}
	int Injured(int I,bool OtherOnly,double Radius=DBL_MAX) const
	{
		return Choose([&](int J)
		{
			return (!OtherOnly || I!=J) && Units[I].Friendly()==Units[J].Friendly() &&
				(Units[J].At()-Units[I].At()).Size()<=Radius;
		},[&](int J)
		{
			// First prevent an imminent wipe. Otherwise prefer the biggest wound.
			return -(HP(J)<=0 ? 1000000. : 0.)-Missing(J);
		});
	}

	bool Prepare(int I,const Lineage::FPath& Path,FCast& Out) const
	{
		const auto& U=Units[I];
		const auto& O=Orders[I];
		if (O.Betray || O.Waiting) return false;
		const bool Side=U.Friendly();
		const int Shot=O.StrikeAt;
		int Patient=INDEX_NONE;
		int Target=Shot;
		const auto Enemy=[&](int J){ return Units[J].Friendly()!=Side; };
		const auto NearbyEnemy=[&](int J){ return (Units[J].At()-U.At()).SizeSquared(); };
		const auto HasPartner=[&](int J,double Radius)
		{
			return Units.ContainsByPredicate([&](const FFrontUnit& V)
			{
				return &V!=&Units[J] && V.Friendly()==Units[J].Friendly() &&
					(V.At()-Units[J].At()).SizeSquared()<=Radius*Radius;
			});
		};
		bool Trigger=false;
		switch (Path.When)
		{
		case T::Strike: Trigger=Shot>=0 && U.Branch.Attacks==1; break;
		case T::Again: Trigger=Shot>=0 && U.Branch.Attacks==2; break;
		case T::Pair: Trigger=Shot>=0 && HasPartner(I,280.); break;
		case T::Cluster: Trigger=Shot>=0 && HasPartner(Shot,220.); break;
		case T::Lone: Trigger=Shot>=0 && !HasPartner(Shot,220.); break;
		case T::Far: Trigger=Shot>=0 && (U.AimAt(Units[Shot])-U.At()).SizeSquared()>=280.*280.; break;
		case T::Near:
			Target=Choose(Enemy,NearbyEnemy);
			Trigger=Target>=0 && NearbyEnemy(Target)<=175.*175.;
			break;
		case T::Hit: case T::Wound:
			Trigger=O.Damage>0 && (Path.When==T::Hit || HP(I)*2<=U.Initial*U.Stats.Health);
			Target=O.StruckBy;
			break;
		case T::Rescue: case T::Aim:
			Patient=Choose([&](int J)
			{
				if (Units[J].Friendly()!=Side || Orders[J].Damage<=0) return false;
				if (Path.When==T::Rescue) return I!=J && NearbyEnemy(J)<=320.*320.;
				return Units[J].Stats.Range>150;
			},[&](int J){return double(HP(J))/(Units[J].Stats.Health*Units[J].Initial);});
			Trigger=Patient>=0;
			if (Trigger) Target=Orders[Patient].StruckBy;
			break;
		case T::Loss: case T::Kill:
			for (int J=0;J<Units.Num();++J)
			{
				if (Path.When==T::Loss ? (!Enemy(J) && Casualties(J)>0) : (Enemy(J) && !HP(J)))
				{
					Trigger=true;
					if (Path.When==T::Loss) Target=Orders[J].StruckBy;
					break;
				}
			}
			break;
		case T::Cull: Trigger=Shot>=0 && Units[Shot].HP*2<=Units[Shot].Initial*Units[Shot].Stats.Health; break;
		case T::Edge: Trigger=Shot>=0 && FMath::Abs(U.Y)>=FBattlefront::HalfDepth-100.; break;
		case T::Charge: Trigger=Shot>=0 && U.Distance>=250.f; break;
		case T::Heavy: Trigger=Shot>=0 && Units[Shot].Count()>=U.Count(); break;
		case T::Shift: Trigger=Moved; break;
		case T::Bell: Trigger=B.FightSeconds>=2.9999f; break;
		case T::CloseShot: Trigger=Shot>=0 && (U.AimAt(Units[Shot])-U.At()).SizeSquared()<=200.*200.; break;
		case T::Alone: Trigger=Shot>=0 && !HasPartner(I,260.); break;
		case T::Trap:
			Trigger=O.NativeTarget>=0;
			if (Trigger && Enemy(O.NativeTarget)) Target=O.NativeTarget;
			else if (Trigger) Patient=O.NativeTarget;
			break;
		default: break;
		}
		if (!Trigger) return false;
		if (Target<0 || !Enemy(Target) || (Path.When==T::Kill && HP(Target)==0))
		{
			Target=Choose([&](int J){return Enemy(J) && HP(J)>0;},NearbyEnemy);
			if (Target<0) Target=Choose(Enemy,NearbyEnemy);
		}
		if (Target<0) return false;
		if (Patient<0) Patient=Injured(I,false);
		const int Strength=FMath::Min(FUnitProfile::FrontRank,U.Count())*U.Stats.Attack;
		Out={I,Target,Patient,Strength,&Path};
		return true;
	}

	void Gather()
	{
		Deaths=B.AlliedLosses+B.EnemyLosses;
		for (int I=0;I<Units.Num();++I)
		{
			Deaths+=Casualties(I);
			Moved|=Orders[I].Displaced;
		}
		for (int I=0;I<Units.Num();++I)
		{
			const auto& U=Units[I];
			const auto& S=U.Stats;
			if (U.Company!=ECompany::Regular || Lineage::Bound(U.Tier,S.School)<0 || State.Fired(S.Family,S.School,U.Friendly())) continue;
			const auto* Path=Lineage::Path(S.Family,S.School);
			FCast Cast{};
			if (!Path || !Prepare(I,*Path,Cast)) continue;
			auto* Existing=Ready.FindByPredicate([&](const FCast& E)
			{
				const auto& V=Units[E.I];
				return V.Friendly()==U.Friendly() && V.Stats.Family==S.Family && V.Stats.School==S.School;
			});
			if (!Existing) { Ready.Add(Cast); continue; }
			const auto& V=Units[Existing->I];
			if (U.Tier>V.Tier || (U.Tier==V.Tier && (U.Count()>V.Count() || (U.Count()==V.Count() && U.Slot<V.Slot)))) *Existing=Cast;
		}
	}

	void Schedule(const FCast& Cast,A Kind,int Percent,int Hits,float Wait)
	{
		const auto& U=Units[Cast.I];
		State.Timers.Add({Kind,U.Friendly(),U.Slot,Units[Cast.Target].Slot,Percent ? Power(Cast.Power,Percent) : 0,Hits,
			B.FightSeconds+Wait,Orders[Cast.Target].At});
	}

	void Ongoing()
	{
		for (auto& Effect:State.Timers)
		{
			if (Effect.Next>B.FightSeconds+.0001f) continue;
			Effect.Next+=1.f;
			--Effect.Remaining;
			const bool Area=Effect.Kind==A::Mine || Effect.Kind==A::Fire;
			const int Target=B.UnitAtSlot(!Effect.Allied,Effect.Target);
			// Rollbacks and the outgoing tide arrive after the original displacement.
			// The first follows a slot, the second stays on the ground.
			if (Effect.Kind==A::Rewind)
			{
				if (Target>=0)
				{
					Pull(Target,Units[Target].Branch.Start,345.,0.);
					B.Monsters.Signal(Units[Target].At(),Orders[Target].At,Lineage::ActionName(Effect.Kind),Effect.Allied);
				}
				continue;
			}
			if (Effect.Kind==A::Ebb)
			{
				const auto Found=Around(!Effect.Allied,Effect.Point,265.);
				for (int K=0;K<FMath::Min(3,Found.Num());++K)
				{
					const int J=Found[K];
					const auto Away=(Orders[J].At-Effect.Point).GetSafeNormal();
					const auto D=Away.IsNearlyZero() ? FVector2D(Effect.Allied ? 1 : -1,0) : Away;
					if (Move(J,D*230.)) B.Monsters.Signal(Effect.Point,Orders[J].At,Lineage::ActionName(Effect.Kind),Effect.Allied);
				}
				continue;
			}
			const double Radius=Effect.Kind==A::Mine ? 155. : 135.;
			// A launched attack keeps its origin after its caster has fallen.
			const FFrontUnit Source{Effect.Allied ? 0 : INDEX_NONE,1,Effect.Source,ERaidKind::Unknown,
				{1,Effect.Damage,320,1000},float(Effect.Point.X),1,float(Effect.Point.Y)};
			for (int J=0;J<Units.Num();++J)
			{
				if (Units[J].Friendly()==Effect.Allied) continue;
				if (Area ? (Orders[J].At-Effect.Point).SizeSquared()>Radius*Radius : J!=Target) continue;
				B.QueueDamage(Orders,Source,J,Effect.Damage,ECitySkill::None);
				B.Monsters.Signal(Effect.Point,Orders[J].At,Lineage::ActionName(Effect.Kind),Effect.Allied);
			}
		}
		State.Timers.RemoveAll([](const auto& E){return E.Remaining<=0;});
		if (State.Bonds.IsEmpty()) return;
		// Sample all sources once. Intersecting silk strands never feed each other.
		TArray<int,TInlineAllocator<2*FBattlefront::Slots>> Wounds;
		for (int J=0;J<Units.Num();++J) Wounds.Add(FMath::Min(Units[J].HP,Orders[J].Damage));
		for (int K=State.Bonds.Num()-1;K>=0;--K)
		{
			const auto& Link=State.Bonds[K];
			const int First=B.UnitAtSlot(Link.Allied,Link.First),Second=B.UnitAtSlot(Link.Allied,Link.Second);
			if (First<0 || Second<0 || B.FightSeconds>Link.Until+.0001f) { State.Bonds.RemoveAt(K); continue; }
			for (int From:{First,Second})
			{
				if (Wounds[From]<=0) continue;
				const int To=First==From ? Second : First;
				const int Echo=Power(Wounds[From],30);
				Orders[To].Damage+=Echo;
				B.Strikes.Add({Units[From].At(),Units[To].At(),Echo,!Link.Allied,false,0,ECompany::Regular,false,0,false,true});
			}
		}
	}

	bool Move(int J,FVector2D Delta)
	{
		if (J<0 || Orders[J].Displaced || Units[J].Company==ECompany::Warlord || Delta.IsNearlyZero()) return false;
		Orders[J].At+=Delta;
		Orders[J].Displaced=true;
		return true;
	}
	void Pull(int J,FVector2D Destination,double Step,double Gap=85.)
	{
		const auto Vector=Destination-Orders[J].At;
		const double Length=FMath::Min(Step,Vector.Size()-Gap);
		if (Length>0.) Move(J,Vector.GetSafeNormal()*Length);
	}
	void Restore(int I,int J,int Amount)
	{
		if (J<0) return;
		const int Lost=FMath::Max(0,Units[J].Count()*Units[J].Stats.Health-Units[J].HP-Orders[J].Healing+Orders[J].Damage);
		const int Real=FMath::Min(Amount,Lost);
		if (Real<=0) return;
		Orders[J].Healing+=Real;
		B.Strikes.Add({Units[I].At(),Units[J].At(),0,Units[I].Friendly(),true,0,ECompany::Regular,false,Real});
	}
	void CastOne(const FCast& C,A Action)
	{
		const int I=C.I,Tgt=C.Target;
		auto& U=Units[I];
		auto& V=Units[Tgt];
		const bool Ally=U.Friendly();
		const FVector2D Here=Orders[I].At, There=Orders[Tgt].At;
		const auto Enemy=[&](int J){return Ally!=Units[J].Friendly();};
		const auto Friend=[&](int J){return Ally==Units[J].Friendly() && J!=I;};
		const auto Distance=[&](int J){return (Orders[J].At-Here).SizeSquared();};
		const auto Nearest=[&](){return Choose(Friend,Distance);};
		const auto Scale=[&](int Percent){return Power(C.Power,Percent);};
		const auto Hit=[&](int J,int Percent)
		{
			if (J<0) return;
			B.QueueDamage(Orders,U,J,Scale(Percent),ECitySkill::None);
		};
		const auto Group=[&](bool Side,FVector2D Point,double Radius,int Max,int Exclude,auto Apply)
		{
			const auto Found=Around(Side,Point,Radius,Exclude);
			for (int K=0;K<FMath::Min(Found.Num(),Max);++K) Apply(Found[K]);
		};
		switch (Action)
		{
		case A::Pulse: Hit(Tgt,55); break;
		case A::Burst: Group(!Ally,There,155.,3,-1,[&](int J){ Hit(J,35); }); break;
		case A::Arc: Group(!Ally,There,290.,1,Tgt,[&](int J){ Hit(J,65); }); break;
		case A::Pierce:
		{
			const auto Ray=(There-Here).GetSafeNormal();
			const auto Depth=[&](int J){return FVector2D::DotProduct(Orders[J].At-There,Ray);};
			const int Behind=Choose([&](int J)
			{
				return Enemy(J) && Depth(J)>0 && (Orders[J].At-There-Ray*Depth(J)).SizeSquared()<=78.*78.;
			},Depth);
			Hit(Behind,90);
			break;
		}
		case A::Mine: Schedule(C,Action,85,1,1.f); break;
		case A::Mirror:
		{
			const FVector2D Point(There.X,-There.Y);
			Hit(Choose(Enemy,[&](int J){return (Orders[J].At-Point).SizeSquared();}),60);
			break;
		}
		case A::Volley: for (int J=0;J<Units.Num();++J) if (Enemy(J)) Hit(J,25); break;
		case A::Seeker: Schedule(C,Action,80,1,1.2f); break;
		case A::Mark: Pending[Tgt].Marked=true; break;
		case A::Snipe: Hit(Choose(Enemy,[&](int J){return -Distance(J);}),70); break;
		case A::Sweep: Group(!Ally,Here,225.,3,-1,[&](int J){ Hit(J,50); }); break;
		case A::Ward: if (C.Patient>=0) Pending[C.Patient].Shield+=Scale(85); break;
		case A::Wall:
			Pending[I].Shield+=Scale(45);
			Group(Ally,Here,320.,2,I,[&](int J){ Pending[J].Shield+=Scale(45); });
			break;
		case A::Mercy: Restore(I,Injured(I,false),Scale(80)); break;
		case A::Chorus:
			for (auto& W:Units) if (W.Friendly()==Ally) W.Cooldown=FMath::Max(0.f,W.Cooldown-.7f);
			break;
		case A::Pledge: ++State.Pledges[int(Ally)]; break;
		case A::Salute:
		{
			const int Other=Nearest();
			if (Other>=0) Units[Other].Branch.Blessing+=Scale(70);
			break;
		}
		case A::Dome: for (int J=0;J<Units.Num();++J) if (!Enemy(J)) Pending[J].Shield+=Scale(45); break;
		case A::Refuge:
		{
			const int Other=Injured(I,true);
			if (Other>=0 && !Orders[I].Displaced && !Orders[Other].Displaced)
			{
				Swap(Orders[I].At,Orders[Other].At);
				Orders[I].Displaced=Orders[Other].Displaced=true;
			}
			break;
		}
		case A::Mend: for (int J=0;J<Units.Num();++J) if (!Enemy(J)) Restore(I,J,Scale(45)); break;
		case A::Shove: Move(Tgt,(There-Here).GetSafeNormal()*195.); break;
		case A::Draw: Pull(Tgt,Here,225.); break;
		case A::Collapse: Group(!Ally,There,500.,2,Tgt,[&](int J){ Pull(J,There,315.,FBattlefront::FriendlySpacing); }); break;
		case A::Blink: Move(I,There-Here+(There-Here).GetSafeNormal()*110.); break;
		case A::Rewind: Schedule(C,Action,0,1,1.5f); break;
		case A::Ebb: Schedule(C,Action,0,1,1.f); break;
		case A::Retreat: Move(I,(Here-There).GetSafeNormal()*195.); break;
		case A::Delay: V.Cooldown+=1.2f; break;
		case A::Hush: Group(!Ally,There,235.,3,-1,[&](int J){ Units[J].Cooldown+=.8f; }); break;
		case A::Snare: Group(!Ally,There,235.,3,-1,[&](int J){ Orders[J].Frost=true; }); break;
		case A::Reset:
			if (U.Cooldown>0.f) U.Cooldown=0.f;
			else U.Branch.Reload=true;
			break;
		case A::Refire:
		{
			const int J=Choose(Friend,[&](int K){return -Units[K].Cooldown;});
			if (J>=0) Units[J].Cooldown=0.f;
			break;
		}
		case A::Rift:
		{
			const int J=Choose([&](int K){return Enemy(K) && Units[K].Stats.Range>150 && !Orders[K].Displaced;},
				[&](int K){return -Distance(K);});
			if (J>=0) Pull(J,Here,310.);
			break;
		}
		case A::Venom: Schedule(C,Action,20,3,1.f); break;
		case A::Price:
		{
			const int Left=HP(I);
			if (Left>1) Orders[I].Damage+=FMath::Min(Left-1,Power(Left,8));
			Hit(Tgt,105);
			break;
		}
		case A::Reap: Hit(Tgt,int64(HP(Tgt))*100<=int64(V.Initial)*V.Stats.Health*35 ? 130 : 40); break;
		case A::Curse: V.Branch.Cursed=true; break;
		case A::Feast:
		{
			const int Weak=Choose([&](int J){return Enemy(J) && HP(J)>0;},[&](int J){return HP(J);});
			if (Weak<0) break;
			const int Before=HP(Weak);
			Hit(Weak,55);
			Restore(I,I,Before-HP(Weak));
			break;
		}
		case A::Grief: Hit(Tgt,FMath::Clamp(35+Deaths*5,35,120)); break;
		case A::Thorn: Pending[I].Reflect=true; break;
		case A::Fire: Schedule(C,Action,25,3,1.f); break;
		case A::Silk:
		{
			const auto Others=Around(!Ally,There,350.,Tgt);
			if (Others.Num()) State.Bonds.Add({!Ally,V.Slot,Units[Others[0]].Slot,B.FightSeconds+4.f});
			break;
		}
		case A::Hunt:
		{
			int Skip=INDEX_NONE;
			for (int K=0;K<2;++K)
			{
				Skip=Choose([&](int J){return Enemy(J) && J!=Skip && HP(J)>0;},
					[&](int J){return double(HP(J))/(Units[J].Stats.Health*Units[J].Initial);});
				if (Skip<0) break;
				Hit(Skip,50);
			}
			break;
		}
		case A::Torrent:
		{
			const double Mid=FBattlefront::Length*.5;
			Group(!Ally,{Ally ? FBattlefront::Length : 0.f,0.},FBattlefront::Length,FBattlefront::Slots,-1,[&,Hits=0](int J) mutable
			{
				if (Hits<3 && (Ally ? Orders[J].At.X>=Mid : Orders[J].At.X<=Mid)) { Hit(J,55); ++Hits; }
			});
			break;
		}
		case A::Dust:
			Group(!Ally,There,295.,2,Tgt,[&](int J){Move(J,(Orders[J].At-There).GetSafeNormal()*190.);});
			break;
		case A::Count: checkNoEntry(); break;
		}
	}

	void Commit()
	{
		// All reactions see the same opening blows. A mark or reflection earned
		// now is reserved for a later tick; a rescue can stop this tick's blow.
		for (const auto& Cast:Ready)
		{
			const auto& U=Units[Cast.I];
			const auto& S=U.Stats;
			State.Events.Add({S.Family,S.School,U.Tier,U.Slot,U.Friendly(),B.FightSeconds});
			for (int K=0;K<=U.Tier-Lineage::FirstTier;++K) CastOne(Cast,Cast.Path->Actions[K]);
			B.Monsters.Signal(U.At(),Orders[Cast.Target].At,Cast.Path->Ability,U.Friendly());
		}
		for (int I=0;I<Units.Num();++I)
		{
			auto& U=Units[I];
			auto& S=U.Branch;
			auto& O=Orders[I];
			const auto& Gain=Pending[I];
			S.Marked|=Gain.Marked;
			S.Reflect|=Gain.Reflect;
			if (Gain.Shield)
			{
				// A seal cannot spend charges on a wound already closed this tick.
				const int Absorb=FMath::Min(Gain.Shield,FMath::Max(0,O.Damage-O.Healing));
				O.Damage-=Absorb;
				S.Shield+=Gain.Shield-Absorb;
				B.Monsters.Signal(U.At(),U.At(),TEXT("보호막"),U.Friendly());
			}
			auto& Left=State.Pledges[int(U.Friendly())];
			if (Left>0 && HP(I)==0)
			{
				--Left;
				O.Damage=U.HP+O.Healing-1;
				B.Monsters.Signal(U.At(),U.At(),TEXT("서약 · 생존"),U.Friendly());
			}
		}
	}
};

void FBattlefront::ResolveLineages(TArrayView<FFrontIntent> Orders)
{
	FLineageOrders Stepper(*this,Orders);
	Stepper.Ongoing();
	Stepper.Gather();
	Stepper.Commit();
}
}
