#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
int FBattlefront::Support(const FCity& C)
{
	// The city supplies a permanent contingent. Its local garrison remains available to visitors.
	return 4+(C.Population-1)+(C.UnitRank-1)+(C.School>=0 ? 1 : 0);
}

FFrontPower FBattlefront::Power(TConstArrayView<FCity> Cities) const
{
	FFrontPower Result;
	int Walls=0;
	for (const auto& C : Cities)
	{
		if (!C.Friendly) { ++Result.Enemies; continue; }
		Result.Allies+=Support(C);
		Walls+=C.Fort;
	}
	if (AssaultLeft>0) Result.Assault=FMath::Max(0,8-Walls);
	Result.Enemies+=Result.Assault;
	return Result;
}

EPhase FBattlefront::Step(float Seconds,const FFrontPower& Forces)
{
	// One point of sustained advantage moves the front by 0.06 percentage points per second.
	const double Surge=FMath::Min(Seconds,AssaultLeft);
	const double Balance=(Forces.Delta()+Forces.Assault)*double(Seconds)-Surge*Forces.Assault;
	Position=FMath::Clamp(Position+.06*Balance,0.,100.);
	AssaultLeft=FMath::Max(0.f,AssaultLeft-Seconds);
	return Position>=100 ? EPhase::Won : Position<=0 ? EPhase::Lost : EPhase::Playing;
}
}
