#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "Engine/Texture2D.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

namespace
{
int NextSupplyCity(const FRealm& M,int First,int Step,int Hero=INDEX_NONE)
{
	int FirstSchool=INDEX_NONE, Cheapest=INDEX_NONE, BestRate=MAX_int32;
	const int Count=M.Cities.Num();
	for (int I=0;I<Count;++I)
	{
		const int Id=(First+Step*I+Count)%Count;
		if (!M.Cities[Id].Friendly || M.Graduate(Id)==ECompany::Regular) continue;
		if (Hero<0) return Id;
		const auto Offer=M.FieldOrder(Hero,EFieldService::Muster,Id);
		if (Offer.Ready() && Offer.Freight<BestRate)
		{
			Cheapest=Id;
			BestRate=Offer.Freight;
			if (BestRate==M.DeliveryFee) return Id;
		}
		if (FirstSchool<0) FirstSchool=Id;
	}
	return Cheapest>=0 ? Cheapest : FirstSchool;
}
}

void AEWFrontierHUD::RealmTreasuryInput(const EW::Frontier::HUD::FRealmHit& Hit)
{
	using namespace EW::Frontier::HUD;
	auto& M=Board->Realm.GetValue();
	auto& T=RealmUI.Treasury;
	if (Hit.Action==RA::Stock)
	{
		if (RealmUI.Page!=RP::Map && RealmUI.Page!=RP::City) return;
		T={};
		T.Hero=M.HasHero(RealmUI.Hero) && RealmUI.Page==RP::Map ? RealmUI.Hero : RealmUI.ActiveHero;
		if (!M.HasHero(T.Hero)) T.Hero=0;
		T.City=NextSupplyCity(M,RealmUI.InCity() ? RealmUI.City : 0,1,T.Hero);
		RealmUI.ReturnTo=RealmUI.Page;
		RealmUI.Page=RP::Stock;
		RealmUI.Targets.Reset();
		return;
	}
	if (RealmUI.Page!=RP::Stock || !M.HasHero(T.Hero)) return;
	switch (Hit.Action)
	{
	case RA::SupplyHero:
		if (!M.HasHero(Hit.A)) return;
		T.Hero=Hit.A;
		T.Steps=T.Troops=0;
		T.City=NextSupplyCity(M,FMath::Max(0,T.City),1,T.Hero);
		break;
	case RA::SupplyCity:
		if (!M.Cities.IsValidIndex(Hit.A) || !M.Cities[Hit.A].Friendly || M.Graduate(Hit.A)==ECompany::Regular) return;
		T.City=Hit.A;
		T.Troops=0;
		break;
	case RA::SupplyAmount:
		if (Hit.A==0 && T.March.Ready()) T.Steps=FMath::Clamp(T.March.Amount+Hit.B,1,T.March.Limit);
		if (Hit.A==1 && T.Muster.Ready()) T.Troops=FMath::Clamp(T.Muster.Amount+Hit.B,1,T.Muster.Limit);
		break;
	case RA::FindSource:
		if (Hit.B<0 || M.ResourceSite(T.Hero,Hit.A)!=Hit.B) return;
		RealmUI.CloseWindow(true);
		RealmUI.ActiveHero=T.Hero;
		RealmUI.Site=Hit.B;
		RealmUI.Hero=INDEX_NONE;
		RealmUI.FocusTown=RealmUI.MarchSelected=false;
		if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(M.Sites[Hit.B].At);
		break;
	case RA::BuyMarch:
	case RA::BuyMuster:
	{
		const bool March=Hit.Action==RA::BuyMarch;
		const auto& Order=March ? T.March : T.Muster;
		if (!M.Supply(Order))
		{
			T.Steps=T.Troops=0;
			break;
		}
		const auto& H=M.Leaders[Order.Hero];
		FString Memo=March ? TEXT("이동력 +")+Num(Order.Amount) :
			M.UnitName(Order.City,Order.Tier,ECompany::Regular,Order.School)+TEXT(" +")+Num(Order.Amount)+TEXT("   ·   ")+
			FRealmFunds::Names[Order.School]+TEXT(" −")+Num(Order.Amount);
		M.Notify(H.Name+TEXT("   ·   ")+Memo+TEXT("   ·   −")+GoldAmount(Order.Gold));
		RealmUI.CloseWindow(true);
		RealmUI.ActiveHero=RealmUI.Hero=Order.Hero;
		RealmUI.Site=INDEX_NONE;
		RealmUI.FocusTown=RealmUI.MarchSelected=false;
		if (auto* PC=Cast<AEWFrontierController>(PlayerOwner)) PC->LookAtMap(H.At);
		break;
	}
	default: return;
	}
	RealmUI.Targets.Reset();
}

void AEWFrontierHUD::RealmTreasury()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	auto& T=RealmUI.Treasury;
	if (!M.HasHero(T.Hero)) { RealmUI.CloseWindow(); return; }
	const auto& H=M.Leaders[T.Hero];
	const auto Next=M.NextIncome();
	const int Bonus=Next.Funds.Gold-Next.Taxes;

	Sheet(128,124,1344,690,Gold);
	Label(182,180,TEXT("공유 금고"),30,Gold);
	Label(828,180,TEXT("원정 보급"),27,Gold);
	RealmButton(1372,157,52,46,TEXT("×"),RA::Back);
	Rect(180,226,1242,1,Rule);
	Rect(784,254,1,512,Rule);

	Icon(8,212,285,54);
	Label(260,278,GoldAmount(M.Wealth),27,Paper);
	Label(633,275,TEXT("다음 턴   +")+GoldAmount(Next.Funds.Gold),21,Ally,1);
	Label(633,311,TEXT("세금 ")+Num(Next.Taxes)+TEXT("   ·   생산 ")+Num(Bonus),16,Muted,1);
	Rect(183,343,560,1,Rule);
	Label(186,373,TEXT("학파 자원"),17,Muted);
	Label(394,373,TEXT("보유"),16,Muted,1);
	Label(480,373,TEXT("다음 턴"),16,Muted,1);
	Label(643,373,TEXT("알려진 획득처"),16,Muted,1);
	for (int I=0;I<FRealmFunds::Schools;++I)
	{
		const float Y=426+62*I;
		const int Id=M.ResourceSite(T.Hero,I);
		Icon(4+I,205,Y,37);
		Label(239,Y,FRealmFunds::Names[I],20,Schools[I]);
		Label(299,Y,FRealmFunds::Branches[I],16,Muted);
		Label(394,Y,Num(M.Tokens[I]),21,Paper,1);
		Label(480,Y,TEXT("+")+Num(Next.Funds.Tokens[I]),19,Next.Funds.Tokens[I]>0 ? Ally : Muted,1);
		if (Id>=0) RealmButton(537,Y-20,206,40,M.Sites[Id].Name+TEXT("   ›"),RA::FindSource,I,Id);
		else Label(643,Y,FString(FRealmFunds::Places[I])+(Next.Funds.Tokens[I] ? TEXT(" 확보") : TEXT(" 미발견")),16,Muted,1);
	}
	Rect(183,654,560,1,Rule);
	Label(183,683,TEXT("학파 영지를 해방하면 자원 1개, 이주 후 매 턴 1개"),17,Paper);
	int Row=0;
	for (int I=0;I<2;++I)
	{
		const auto& S=M.Sites[I];
		if (S.Taken) Label(183,722+34*Row++,S.Name+TEXT("    ")+S.Benefit,16,Ally);
	}
	if (!Row) Label(183,727,TEXT("학파 건설과 원정 중 정규병 충원에 사용합니다."),16,Muted);

	T.March=M.FieldOrder(T.Hero,EFieldService::March,INDEX_NONE,T.Steps);
	T.Muster=M.FieldOrder(T.Hero,EFieldService::Muster,T.City,T.Troops);
	const int Site=T.March.Site;
	const bool Here=Site>=0;
	const bool Spent=Here && (H.SuppliedDay==M.Round || M.Sites[Site].SuppliedDay==M.Round);
	CommanderPortrait(T.Hero,882,297,47,Here ? Ally : Border);
	Label(951,277,H.Name,24,Paper);
	Label(951,315,TEXT("이동 ")+Num(H.Movement)+TEXT(" / ")+Num(H.MaxMovement())+TEXT("     직속 ")+Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),17,Muted);
	if (M.HeroCount>1)
	{
		RealmButton(1316,274,46,42,TEXT("‹"),RA::SupplyHero,(T.Hero+M.HeroCount-1)%M.HeroCount);
		RealmButton(1376,274,46,42,TEXT("›"),RA::SupplyHero,(T.Hero+1)%M.HeroCount);
	}
	Plate(828,364,594,47,Well,Here && !Spent ? Teal : Rule,4);
	const FString Where=Here ? M.Sites[Site].Name+TEXT("   ·   ")+(Spent ? T.March.Block : FString(TEXT("오늘 한 가지를 선택할 수 있습니다"))) :
		FString(TEXT("영지를 해방하고 그곳에서 보급을 받으세요."));
	Label(1125,387,Where,18,Here && !Spent ? Ally : Muted,1);

	const auto Quantity=[&](const FFieldOrder& Q,int Index,float Y)
	{
		if (!Q.Ready()) return;
		if (Q.Limit>1)
		{
			RealmButton(1082,Y-20,40,40,TEXT("−"),RA::SupplyAmount,Index,-1,0,Q.Amount>1);
			RealmButton(1184,Y-20,40,40,TEXT("+"),RA::SupplyAmount,Index,1,0,Q.Amount<Q.Limit);
		}
		Label(1153,Y,Num(Q.Amount),22,Paper,1);
	};
	const auto& A=T.March;
	Label(831,460,TEXT("이동력 회복"),22,Paper);
	Label(831,495,TEXT("1점당 ")+GoldAmount(M.MarchRate)+TEXT("   ·   최대 +")+
		Num(Here && M.Sites[Site].City>=0 ? M.SettledSteps : M.FieldSteps),16,Muted);
	Quantity(A,0,475);
	if (A.Ready()) RealmButton(1244,450,178,50,GoldAmount(A.Gold)+TEXT(" 사용"),RA::BuyMarch,0,0,0,true,true);
	else if (Here && !Spent) Label(1329,475,A.Block,18,Muted,1);
	Rect(828,533,594,1,Rule);

	const auto& B=T.Muster;
	Label(831,579,TEXT("정규병 충원"),22,Paper);
	if (M.Cities.IsValidIndex(T.City))
	{
		const auto& C=M.Cities[T.City];
		const int Prev=NextSupplyCity(M,T.City-1,-1), NextCity=NextSupplyCity(M,T.City+1,1);
		if (NextCity!=T.City)
		{
			RealmButton(1090,559,43,40,TEXT("‹"),RA::SupplyCity,Prev);
			RealmButton(1379,559,43,40,TEXT("›"),RA::SupplyCity,NextCity);
		}
		Label(1256,579,C.Name,19,Gold,1);
		UnitCard(UnitArt(C.Family,C.Population,ECompany::Regular,C.School),861,648,66,Gold);
		RealmCopy(906,637,168,M.UnitName(T.City,C.Population,ECompany::Regular,C.School),18,Paper);
		Label(906,667,Num(C.Population)+TEXT("단계"),16,Muted);
		Quantity(B,1,649);
		if (B.Ready()) RealmButton(1244,624,178,50,GoldAmount(B.Gold)+TEXT(" 사용"),RA::BuyMuster,0,0,0,true,true);
		else if (Here && !Spent) Label(1254,649,B.Block,17,Muted,1);
		const int N=B.Ready() ? B.Amount : 1;
		const FString Cost=B.Ready() ? TEXT("합계    ") : TEXT("1명당    ");
		const int Fee=M.FreightRate(T.City,Site);
		const FString Delivery=Fee>0 ? GoldAmount(N*Fee) : Num(M.DeliveryFee)+TEXT("~")+GoldAmount(3*M.DeliveryFee);
		Label(831,712,Cost+TEXT("주민 ")+Num(N)+TEXT("명   ·   ")+FRealmFunds::Names[C.School]+TEXT(" ")+Num(N)+
			TEXT("개   ·   모집 ")+GoldAmount(N*M.UnitCost(ECompany::Regular))+TEXT(" + 수송 ")+Delivery,16,Paper);
	}
	else
	{
		Label(831,636,TEXT("도시를 3단계로 발전시켜 학파를 여세요."),18,Muted);
		Label(831,682,TEXT("1명당    주민 1명   ·   학파 자원 1개   ·   거리별 ")+Num(M.UnitCost(ECompany::Regular)+M.DeliveryFee)+TEXT("~")+
			GoldAmount(M.UnitCost(ECompany::Regular)+3*M.DeliveryFee),17,Paper);
	}
	Rect(828,738,594,1,Rule);
	if (B.Ready() && B.Amount==M.Tokens[B.School] && !Next.Funds.Tokens[B.School])
		Label(831,765,FString(TEXT("충원 후 "))+FRealmFunds::Names[B.School]+TEXT(" 0개   ·   매 턴 생산 없음"),17,Gold);
	else Label(831,765,TEXT("영웅과 영지마다 하루 한 번   ·   이주하면 이동력 보급 한도 +")+
		Num(M.SettledSteps-M.FieldSteps),16,Muted);
}
