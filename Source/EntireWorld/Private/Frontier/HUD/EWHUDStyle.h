#pragma once

#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier::HUD
{
inline const FVector2D Battlefield(340.,100.);
inline constexpr float MiniWidth = 268.f;
inline const FVector2D MiniCenter(157,702);
inline const FBox2D MiniBounds(FVector2D(16,628),FVector2D(298,776));

inline FLinearColor Ink(uint32 RGB, float Alpha = 1)
{
	FLinearColor C = FLinearColor::FromSRGBColor(FColor(RGB>>16,RGB>>8,RGB));
	C.A = Alpha;
	return C;
}
inline const auto Base = Ink(0x102b2b,.96f), Border = Ink(0x907242), Gold = Ink(0xf0cc81);
inline const auto Paper = Ink(0xfff5df), Parchment = Ink(0xf9eed9), Dark = Ink(0x142727), Muted = Ink(0x6e5b41);
inline const auto Ally = Ink(0x50ffe6), Enemy = Ink(0xff9775), Teal = Ink(0x00584f), Red = Ink(0xa03222);
inline const FLinearColor Schools[] = {Ink(0x8bcaff),Ink(0xffdb91),Ink(0xc8a0fe),Ink(0x96df99)};
inline FString Num(int32 N) { return FString::FromInt(N); }
inline FString Clock(float T) { return FString::Printf(TEXT("%02d:%02d"),int32(T)/60,int32(T)%60); }
inline bool Ended(EPhase P) { return P == EPhase::Won || P == EPhase::Lost; }
}
