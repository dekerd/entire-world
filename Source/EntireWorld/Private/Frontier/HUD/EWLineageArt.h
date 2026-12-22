#pragma once

#include "EWHUDStyle.h"

// Bounds are measured on the original transparent sheets. A wide wing can
// extend beyond a nominal quarter, so divide on the actual alpha gutters.
namespace EW::Frontier::HUD
{
struct FBranchSheet
{
	int Family;
	const TCHAR* File;
	FBodyTile Cells[Lineage::Schools*Lineage::Steps];
};

inline constexpr FBodyTile GroveTiles[]={
			{33,6,313,336},{380,6,686,336},{734,7,1080,340},{1142,8,1438,340},
			{10,382,309,695},{360,356,703,714},{726,357,1085,719},{1132,367,1436,709},
			{8,778,355,1042},{355,731,719,1066},{723,722,1083,1078},{1165,725,1382,1076}
};
inline constexpr FBranchSheet BranchSheets[]={
	{19, TEXT("Line19.png"), {
			{55,10,326,296},{411,12,666,298},{775,2,1028,302},{1130,1,1424,297},
			{42,306,326,649},{384,338,697,647},{770,313,1075,653},{1117,333,1425,647},
			{18,655,345,1057},{354,667,720,1057},{720,668,1086,1057},{1086,679,1422,1050}
	}},
	{20, TEXT("Line20.png"), {
			{11,4,334,306},{376,8,681,283},{743,4,1073,294},{1110,11,1443,301},
			{12,323,355,644},{365,314,714,648},{731,319,1085,646},{1098,332,1436,648},
			{4,671,325,1079},{325,660,710,1082},{730,662,1074,1061},{1074,672,1445,1078}
	}},
	{21, TEXT("Line21.png"), {
			{7,25,358,308},{375,32,695,302},{734,63,1061,297},{1089,17,1444,308},
			{8,330,355,646},{364,330,709,645},{727,329,1087,644},{1089,343,1444,645},
			{1,668,361,1056},{361,650,715,1058},{717,669,1086,1060},{1086,665,1446,1059}
	}}
};
inline constexpr int SheetIndex(int Family)
{
	for (int I=0;I<int(UE_ARRAY_COUNT(BranchSheets));++I)
		if (BranchSheets[I].Family==Family) return I;
	return INDEX_NONE;
}
}
