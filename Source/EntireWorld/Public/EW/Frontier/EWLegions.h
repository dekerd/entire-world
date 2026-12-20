#pragma once

#include "CoreMinimal.h"

namespace EW::Frontier
{
enum class ERules : uint8 { Legions, Roads, Battlefront };
enum class EStage : uint8 { World, Formation, Live, Result };
enum class EClash : uint8 { Field, Siege, Defense, Camp };

struct FCompany
{
	int32 Origin = -1, Count = 0;
	FVector2D At=FVector2D::ZeroVector;
	int32 Tier = 1, School = -1;
	int32 Weight() const { return Tier + (Origin==5 || Origin==6 ? 1 : 0); }
};

struct FFormation
{
	static constexpr int32 Slots = 8;
	static FVector2D DefaultPosition(int32 Slot);
	FCompany Groups[Slots];
	FVector2D Commander{460,510};
	FFormation();
	int32 Total(bool Weighted=false) const;
	bool Regroup(int32 Slot);
};

struct FFighter
{
	FString Name;
	bool Ally, Hero, Tower;
	int32 Slot;
	FVector2D At;
	int32 HP, Vitality, Attack, Range;
	float Interval, Delay = .25f, Ward = 0, Haste = 0, Flash = 0;
	int32 MaxHP=HP;
	int32 Origin=INDEX_NONE, Tier=0, Rank=0;
	FVector2D Velocity=FVector2D::ZeroVector;
	int32 Count() const { return FMath::DivideAndRoundUp(HP,Vitality); }
};

struct FEffect
{
	FVector2D From, To;
	int32 Value;
	float Life;
};

struct FEncounter
{
	static constexpr double Width=920, Height=620, Radius=34, Front=380;
	static constexpr double Area[]={116,155,155,138};
	static constexpr int32 Cost[]={15,20,20,40};
	static constexpr float Recharge[]={3,7,7,10};
	static bool Valid(FVector2D Point)
	{
		return Point.X>=0 && Point.Y>=0 && Point.X<=Width && Point.Y<=Height;
	}
	static FVector2D Bound(FVector2D P)
	{
		return {FMath::Clamp(P.X,Radius,Width-Radius),FMath::Clamp(P.Y,Radius,Height-Radius)};
	}
	EStage Stage = EStage::World;
	EClash Kind = EClash::Field;
	FString Title;
	int32 Town=-1, Enemy=-1, Site=-1, Mana=0, Speed=1, Initial=0, Hostile=0;
	bool Won=false;
	float Elapsed=0, Cooldown[4]{}, MeteorTime=0;
	FVector2D Meteor=FVector2D::ZeroVector;
	FVector2D LastCast=FVector2D::ZeroVector;
	int32 LastSpell=-1;
	float CastTime=0;
	TArray<FFighter> Units;
	TArray<FEffect> Effects;
	bool Active() const { return Stage!=EStage::World; }
	bool Commanding(bool Ally=true) const;
	int32 Survivors(bool Ally) const;
	int32 FighterAt(FVector2D At) const;
	bool Placement(int32 Unit,FVector2D To,int32& SwapWith) const;
	bool Arrange(int32 Unit,FVector2D To);
	bool Ready(int32 Index) const;
	bool CanCast(int32 Index,FVector2D Point) const;
	bool Begin();
	bool Spell(int32 Index,FVector2D Point);
	bool Tick(float Seconds);
private:
	double Remainder=0;
	void StepBattle(float Seconds);
	void Blast(FVector2D Point,int32 Damage,double Range);
	void Hurt(FFighter& Unit,int32 Damage,FVector2D From);
	void Evaluate();
	void MoveUnits(float Seconds);
};
}
