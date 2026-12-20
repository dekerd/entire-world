#pragma once

#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier::HUD
{
inline const FVector2D Battlefield(340.,100.);
inline constexpr float MiniWidth = 268.f;
inline const FVector2D MiniCenter(157,811);
inline const float DockTop=MiniCenter.Y-MiniWidth/4-42;
inline const float DockBottom=MiniCenter.Y+MiniWidth/4+7;
inline const FBox2D MiniBounds(FVector2D(16,737),FVector2D(298,885));

inline FLinearColor Ink(uint32 RGB, float Alpha = 1)
{
	FLinearColor C = FLinearColor::FromSRGBColor(FColor(RGB>>16,RGB>>8,RGB));
	C.A = Alpha;
	return C;
}
inline const auto Base=Ink(0x101827,.98f), Border=Ink(0x897451), Gold=Ink(0xfad18b);
inline const auto Paper=Ink(0xfff6e4), Dark=Ink(0x080e19), Muted=Ink(0xa4b6cb);
inline const auto Ally=Ink(0x6aecd5), Enemy=Ink(0xff927c), Teal=Ink(0x14615f), Red=Ink(0x8c3036);
inline const auto Rule=Ink(0x384659), Well=Ink(0x0a111e), Mist=Ink(0x192537,0);
inline constexpr int SpellArt=12, UnitArtStart=16;
inline constexpr int UnitArt(int Origin,int Tier)
{
	return UnitArtStart+Origin*FCity::Tiers+Tier-1;
}
inline const FBox2D SiegeBounds({256,164},{1344,736});
inline const FBox2D ExchangeBounds({360,238},{1240,662});
inline FBox2D UnitBounds(bool HasTiers)
{
	return FBox2D({450,HasTiers ? 122. : 236.},{1150,664});
}
inline const FLinearColor Schools[] = {Ink(0x8bcaff),Ink(0xffdb91),Ink(0xc8a0fe),Ink(0x96df99)};
inline FString Num(int32 N) { return FString::FromInt(N); }
inline FString Clock(float T) { return FString::Printf(TEXT("%02d:%02d"),int32(T)/60,int32(T)%60); }
inline bool Ended(EPhase P) { return P == EPhase::Won || P == EPhase::Lost; }
}
