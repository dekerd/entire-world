#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "EW/Frontier/EWFrontierBoard.h"

using namespace EW::Frontier;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEWRealmMeetingTest,"EntireWorld.Map.FrontierMeeting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// EW: DP-FRONTIERTEST
bool FEWRealmMeetingTest::RunTest(const FString& Parameters)
{
	using O=FRealmObject;
	using E=ERealmEffect;
	using A=ERealmIntent;
	TArray<FCity> Towns;
	Towns.SetNum(3);
	Towns[0].At={0,0};
	Towns[1].At={-8200,1000};
	Towns[2].At={8300,800};
	const TArray<FSite> Camps={{{4000,0},0,0},{{1200,900},0,0},{{6300,600},0,0},{{6000,2000},0,0}};
	FRealm W(Towns,Camps,ERealmStart::NewGame,310);
	const FRealmPair Pair{O::Actor(0),O::Actor(1)};
	const FRealmPair Back{Pair.To,Pair.From};
	TestTrue(TEXT("Only hired heroes may meet"),W.Interact(Pair,A::Command)==E::None && !W.Together(0,0));
	W.Liberate(1);
	W.Started=true;
	auto& H=W.Leaders[0];
	auto& B=W.Leaders[1];
	H.Army.Put(0,{0,1,9});
	B.Army.Put(0,{1,2,3});
	H.Rested=1;
	B.Rested=2;
	B.At=H.At+FVector2D(1500,0);
	const int Unspent=B.Movement;
	const int Stock=W.Guard(0);
	TestTrue(TEXT("Cannot transfer remotely"),!W.PreviewMove(Pair,0,1).Limit &&
		W.Interact(Pair,A::MoveStack,4,0,1)==E::None);
	if (!TestTrue(TEXT("Move to partner using normal travel"),W.Interact(Pair,A::Command)==E::Meeting &&
		H.Remaining && !W.Together(0,1) && W.Interact(Back,A::Command)==E::None)) return false;
	auto Interruption=W;
	Interruption.Travel(1,B.At+FVector2D(1300,0));
	Interruption.Tick(5);
	TestFalse(TEXT("Do not exchange with a departed partner"),Interruption.Together(0,1));
	W.Tick(5);
	if (!TestTrue(TEXT("Exact meeting paid actual movement, no visit or rest"),W.Together(0,1) && W.Together(1,0) &&
		H.Movement<H.MaxMovement() && B.Movement==Unspent && H.Rested==1 && B.Rested==2)) return false;
	const double Reach=H.Reach();
	auto Third=W;
	if (!TestTrue(TEXT("Hire a distinct third commander"),Third.Interact({O::Town(0),O::Actor(2)},A::Hire,
		Third.Week(),Third.Taverns[0].Seats[0])==E::Done && Third.HeroCount==3)) return false;
	auto& Sender=Third.Leaders[0];
	auto& Receiver=Third.Leaders[1];
	auto& Passerby=Third.Leaders[2];
	Sender.Army.Put(4,{0,3,4,ECompany::Regular,1});
	Receiver.Army.Put(6,{0,3,2,ECompany::Regular,3});
	HUD::FSlotTransfer Transfer{Pair,4,6,4,Sender.Army[4],Receiver.Army[6]};
	const int Gold=Third.Wealth;
	Passerby.At=Sender.At+FVector2D(500,0);
	if (!TestTrue(TEXT("Another commander joins the same point"),Third.Travel(2,Sender.At))) return false;
	Third.Tick(4);
	TestTrue(TEXT("The selected pair remains fixed and different schools swap in full"),
		Third.Together(0,2) && Transfer.Preview(Third).Swap && Third.Interact(Transfer.Pair,A::MoveStack,
			Transfer.Amount,Transfer.From,Transfer.To)==E::Done && Sender.Army[4].School==3 &&
		Receiver.Army[6].School==1 && !Passerby.Total() && Third.Wealth==Gold && !Transfer.Preview(Third).Limit);
	TestTrue(TEXT("Neither travel nor transfer refreshes rest or the partner's movement"),
		Sender.Rested==1 && Receiver.Rested==2 && Sender.Reach()==Reach && Receiver.Movement==Unspent);
	TestFalse(TEXT("No testimony for a cancelled transfer"),W.Witness(ERealmWitness::Transfer)!=nullptr);
	TestTrue(TEXT("Transfer a partial stack and preserve the original city"),W.Interact(Pair,A::MoveStack,4,0,1)==E::Done &&
		H.Total()==5 && B.Total()==7 && B.Army[1].City==0 && B.Army[1].Count==4 && W.Guard(0)==Stock);
	const auto* Passed=W.Witness(ERealmWitness::Transfer,0);
	TestTrue(TEXT("Witnesses remember origin, sender, recipient and actual headcount"),
		Passed && Passed->Count==4 && Passed->Hero==0 && Passed->Other==1);
	auto Rescue=W;
	Rescue.Cities[0].Friendly=false;
	Rescue.Works[0].Garrison={};
	Rescue.Works[0].Garrison.Put(0,{0,2,6});
	TestTrue(TEXT("The new commander can call the transferred troops' home guard"),
		Rescue.SiegePlan(1,0).StoodDown.Total()==4 && Rescue.SiegePlan(0,0).StoodDown.Total()==5 &&
		Rescue.Interact(Back,A::MoveStack,4,1,0)==E::Done && !Rescue.SiegePlan(1,0).StoodDown.Total() &&
		Rescue.Guard(0)==6);
	TestTrue(TEXT("Swapping must exchange whole units"),W.Interact(Back,A::MoveStack,2,0,0)==E::None &&
		W.Interact(Back,A::MoveStack,3,0,0)==E::Done && H.Total()==3 && H.Army[0].City==1 &&
		B.Total()==9 && B.Army[0].City==0 && H.Reach()==Reach && H.Rested==1 && B.Rested==2);
	H.Army.Put(1,{1,2,H.Capacity()-H.Total()});
	TestTrue(TEXT("Both capacities apply in both directions"),!W.PreviewMove(Pair,0,0).Limit && !W.PreviewMove(Back,0,0).Limit &&
		!W.PreviewMove(Back,0,2).Limit && H.Total()==H.Capacity() && B.Total()==9);
	TestTrue(TEXT("Maximum handed over is remaining leadership"),W.PreviewMove(Pair,1,2).Limit==B.Capacity()-9 &&
		W.Interact(Pair,A::MoveStack,B.Capacity()-8,1,2)==E::None);
	H.Movement=0;
	TestTrue(TEXT("Meeting in place never grants extra steps"),W.Interact(Pair,A::Command)==E::Meeting && !H.Movement);
	B.At=H.At+FVector2D(1,0);
	TestTrue(TEXT("Even close heroes cannot transfer across a gap"),W.Interact(Pair,A::Command)==E::None && !W.PreviewMove(Pair,0,1).Limit);
	H.Movement=1;
	B.At=H.At+FVector2D(1500,0);
	TestTrue(TEXT("Move as far as affordable without opening exchange"),W.Interact(Pair,A::Command)==E::Moving);
	W.Tick(5);
	TestTrue(TEXT("Partial march never transfers remotely"),!W.Together(0,1) && !H.Movement && B.Total()==9);
	return true;
}
#endif
