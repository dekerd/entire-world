#pragma once

#include "EW/Frontier/EWRealmAtlas.h"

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
inline constexpr int FieldArtStart=UnitArtStart+FCity::Families*FCity::Tiers;
inline constexpr int CastleArtStart=FieldArtStart+4;
inline constexpr int CompanyArtStart=CastleArtStart+FCity::Families;
inline constexpr int CompanyArt(ECompany Kind) { return CompanyArtStart+int(Kind)-1; }
inline constexpr int AtlasUnits=400;
inline constexpr int AtlasCastles=460;
inline constexpr int AtlasOriginal=(AtlasCastles-AtlasUnits)/FCity::Tiers;
inline constexpr int GroveStart=Atlas::First+AtlasOriginal;
inline constexpr int GroveNatives=480, BranchArtStart=500;
inline constexpr int BranchSize=Lineage::Schools*Lineage::Steps;
inline constexpr bool LegendaryArt(int Id)
{
	return (Id>=AtlasUnits && Id<AtlasCastles) || (Id>=GroveNatives && Id<GroveNatives+2*(Atlas::End-GroveStart)) ||
		(Id>=BranchArtStart && Id<BranchArtStart+Atlas::End*BranchSize);
}
inline FVector2D HavenUV(int Family,FVector2D UV)
{
	if (!Atlas::HasArt(Family)) return UV;
	const int Tile=(Family-Atlas::First)%4;
	return {double(Tile%2)*.5+.002+FMath::Clamp(UV.X,0.,1.)*.496,
		double(Tile/2)*.5+.002+FMath::Clamp(UV.Y,0.,1.)*.496};
}
inline constexpr int UnitArt(int Origin,int Tier,ECompany Kind=ECompany::Regular,int School=INDEX_NONE)
{
	if (Kind!=ECompany::Regular) return CompanyArt(Kind);
	if (Origin>=0 && Origin<Atlas::End)
	{
		if (Origin>=GroveStart && Tier<Lineage::FirstTier) return GroveNatives+(Origin-GroveStart)*2+Tier-1;
		if (Origin>=GroveStart && !Lineage::Valid(School)) School=Origin==19 ? 0 : Origin==20 ? 1 : 2;
		const int Branch=Lineage::Bound(Tier,School);
		if (Branch>=0) return BranchArtStart+Origin*BranchSize+(Tier-Lineage::FirstTier)*Lineage::Schools+Branch;
	}
	if (Atlas::HasArt(Origin)) return AtlasUnits+(Origin-Atlas::First)*FCity::Tiers+Tier-1;
	return UnitArtStart+Origin*FCity::Tiers+Tier-1;
}
inline constexpr int RaidArt(ERaidKind Kind)
{
	return FieldArtStart+(Kind==ERaidKind::Unknown ? 1 : int(Kind));
}
// Pixel boundaries in the original sheets, including weapons and mount silhouettes.
struct FBodyTile { int Left, Top, Right, Bottom; };
inline constexpr FBodyTile CompanyTiles[]={
	{16,4,454,482},{533,0,964,476},{1050,8,1485,484},{4,542,500,1017},
	{48,1,555,611},{644,1,1231,605},{24,614,570,1247},{692,608,1195,1249},
	{69,0,565,590},{666,0,1158,590},{74,600,575,1237},{675,610,1208,1233},
	{0,12,625,555},{641,0,1253,590},{0,610,615,1250},{621,611,1253,1238},
	{503,574,1011,933},{1011,513,1534,1016}};
static_assert(UE_ARRAY_COUNT(CompanyTiles)==int(ECompany::Warlord));
inline const FIntPoint BodySheetSizes[]={{1122,1402},{1254,1254},{2021,778}};
inline constexpr int BodySheet(int Id)
{
	return Id>=FieldArtStart ? 2 : Id>=UnitArt(4,1) ? 1 : 0;
}
inline constexpr FBodyTile BodyTiles[]={
	{34,43,213,327},{239,2,417,327},{460,31,647,327},{652,3,864,327},{880,1,1108,327},
	{37,382,201,651},{228,379,423,651},{434,355,632,651},{640,349,860,651},{861,331,1119,651},
	{3,691,201,987},{210,694,410,987},{439,685,628,987},{648,665,851,987},{855,653,1119,987},
	{1,1044,204,1372},{205,998,412,1372},{413,998,629,1372},{630,998,847,1372},{848,994,1120,1375},
	{17,53,246,385},{260,41,476,385},{495,41,710,385},{716,1,971,385},{972,2,1252,385},
	{17,439,208,773},{261,431,479,773},{487,409,723,773},{727,426,965,773},{973,388,1247,773},
	{2,828,216,1210},{231,832,471,1210},{475,818,684,1210},{691,806,933,1210},{936,788,1246,1210},
	{2,10,514,730},{556,27,984,730},{988,56,1466,730},{1474,14,2019,730}
};
static_assert(UE_ARRAY_COUNT(BodyTiles)==CastleArtStart-UnitArtStart);
inline const FBox2D SiegeBounds({256,164},{1344,736});
inline constexpr float TownDockTop=596.f;
inline FBox2D UnitBounds(bool HasTiers)
{
	return FBox2D({450,HasTiers ? 122. : 236.},{1150,664});
}
inline const FLinearColor Schools[] = {Ink(0x8bcaff),Ink(0xffdb91),Ink(0xc8a0fe),Ink(0x96df99)};
inline FString Num(int32 N) { return FString::FromInt(N); }
inline FString GoldAmount(int32 N) { return Num(N)+TEXT("골드"); }
inline FString GoldCost(int32 N) { return TEXT("(")+GoldAmount(N)+TEXT(")"); }
inline FString Tenths(double Value)
{
	const int32 Scaled=FMath::RoundToInt(Value*10.);
	return Scaled%10 ? Num(Scaled/10)+TEXT(".")+Num(Scaled%10) : Num(Scaled/10);
}
inline FString Clock(float T) { return FString::Printf(TEXT("%02d:%02d"),int32(T)/60,int32(T)%60); }
inline bool Ended(EPhase P) { return P == EPhase::Won || P == EPhase::Lost; }
}
