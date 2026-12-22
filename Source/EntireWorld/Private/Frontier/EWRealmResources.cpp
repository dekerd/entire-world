#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
FString FRealmFunds::RewardText() const
{
	FString Text;
	if (Gold) Text=FString::Printf(TEXT("+%d골드"),Gold);
	for (int I=0;I<Schools;++I)
	{
		if (!Tokens[I]) continue;
		if (!Text.IsEmpty()) Text+=TEXT("   ·   ");
		Text+=FString::Printf(TEXT("%s +%d"),Names[I],Tokens[I]);
	}
	return Text;
}

FRealmFunds FRealmSite::LiberationReward() const
{
	FRealmFunds Prize;
	if (!Estate()) return Prize;
	for (int I=0;I<FRealmFunds::Schools;++I)
		if (Kind==FRealmFunds::Sources[I])
		{
			Prize.Tokens[I]=1;
			return Prize;
		}
	// A field's stores support one recruit per five settlers, up to four.
	// Wounded guards do not change the reward for finally clearing the site.
	Prize.Gold=FCityWorks::RecruitGold*FMath::Min(4,Settlers/5);
	return Prize;
}

FRealmIncome FRealm::NextIncome() const
{
	FRealmIncome Day;
	Day.Growth.Init(0,Cities.Num());
	for (int City=0;City<Cities.Num();++City)
	{
		if (!Cities[City].Friendly) continue;
		const auto Daily=Yield(City);
		Day.Taxes+=Works[City].Income();
		Day.Funds.Gold+=Daily.Gold;
		Day.Growth[City]=Daily.Growth;
		for (int I=0;I<FRealmFunds::Schools;++I) Day.Funds.Tokens[I]+=Daily.Count(FRealmFunds::Sources[I]);
	}
	return Day;
}

void FRealm::Collect(const FRealmFunds& Funds)
{
	Wealth+=Funds.Gold;
	for (int I=0;I<FRealmFunds::Schools;++I) Tokens[I]+=Funds.Tokens[I];
}
}
