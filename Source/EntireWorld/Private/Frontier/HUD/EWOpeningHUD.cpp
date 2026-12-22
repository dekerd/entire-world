#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "GameFramework/PlayerController.h"

using namespace EW::Frontier;

// EW: DP-REALM-HUD
void AEWFrontierHUD::DeploymentInput(FKey Key,TOptional<FVector2D> Pointer)
{
	using namespace EW::Frontier::HUD;
	auto& M=Board->Realm.GetValue();
	auto* Trial=M.Review.Current();
	const auto& B=M.DisplayBattle().Battle;
	const auto& Order=B.OpeningOrder();
	auto MarkFirst=[&](int Source,int Slot)
	{
		if (Trial) M.Review.Select(Source,Slot);
		else M.OrderOpening(Source,Slot);
	};
	if (Trial && Key==EKeys::Escape && (B.Stage!=ERoundStage::Draft || (!Order.Active() && RealmUI.OpeningSlot<0)))
	{
		M.Review.Close();
		RealmUI.OpeningSlot=INDEX_NONE;
		RealmUI.Targets.Reset();
		return;
	}
	const bool Right=Key==EKeys::RightMouseButton;
	if (Key==EKeys::Escape || (Right && RealmUI.DeploySlot>=0))
	{
		if (RealmUI.DeploySlot<0 && Order.Active() && (RealmUI.OpeningSlot<0 || RealmUI.OpeningSlot==Order.Source))
			MarkFirst(Order.Source,Order.Target);
		RealmUI.DeploySlot=RealmUI.OpeningSlot=INDEX_NONE;
		return;
	}
	if (!Right && Key!=EKeys::LeftMouseButton) return;
	float X,Y;
	if (Pointer) Mouse=*Pointer;
	else if (PlayerOwner->GetMousePosition(X,Y)) Mouse={(X-Left)/Scale,(Y-Top)/Scale};
	else return;
	if (Right)
	{
		const int Mark=RealmUI.OpeningMarkAt(Mouse);
		if (Mark<0) RealmUI.OpeningSlot=INDEX_NONE;
		else if (RealmUI.OpeningSlot>=0) MarkFirst(RealmUI.OpeningSlot,Mark);
		else if (Order.Active() && Mark==Order.Target) MarkFirst(Order.Source,Mark);
		return;
	}
	RealmUI.DeploySlot=INDEX_NONE;
	const int Index=RealmUI.Targets.FindLastByPredicate([this](const auto& Hit){return Hit.Bounds.IsInside(Mouse);});
	if (Index<0) { RealmUI.OpeningSlot=INDEX_NONE; return; }
	const auto& Hit=RealmUI.Targets[Index];
	if (Trial)
	{
		if (Hit.Action==ERealmAction::LeaveReview) M.Review.Close();
		else if (Hit.Action==ERealmAction::ReviewBattle) M.OpenReview();
		else if (Hit.Action==ERealmAction::ReviewSpeed) M.Review.ToggleSpeed();
		else if (Hit.Action==ERealmAction::BeginFight) M.Review.Play();
		else if (Hit.Action==ERealmAction::Position && B.Stage==ERoundStage::Draft)
		{
			RealmUI.OpeningSlot=Hit.A;
			return;
		}
		else return;
		RealmUI.OpeningSlot=INDEX_NONE;
		RealmUI.Targets.Reset();
		return;
	}
	if (Hit.Action==ERealmAction::BeginFight)
	{
		if (M.ConfirmDeployment()) RealmUI.OpeningSlot=INDEX_NONE;
		return;
	}
	if (Hit.Action!=ERealmAction::Position) return;
	const int I=B.UnitAtSlot(true,Hit.A);
	if (I<0) return;
	RealmUI.OpeningSlot=INDEX_NONE;
	RealmUI.DeploySlot=Hit.A;
	RealmUI.DeployPress=Mouse;
	RealmUI.GrabOffset=Hit.B ? FRealmField::Project(B.Units[I].At())-Mouse : FVector2D::ZeroVector;
}

namespace
{
FString OpeningResult(const FOpeningOrder& Order)
{
	using R=FOpeningOrder::EResult;
	switch (Order.Result)
	{
	case R::TargetLost: return TEXT("첫 표적이 쓰러져 다른 적을 노립니다");
	case R::SourceLost: return TEXT("지정한 아군이 첫 공격 전에 쓰러졌습니다");
	case R::Betrayed: return TEXT("적의 시선에 홀려 아군을 공격했습니다");
	default: break;
	}
	const auto Lead=Order.Result==R::Flanked ? TEXT("측면 돌파") :
		Order.Result==R::Intercepted ? TEXT("다른 적이 가로막음") : TEXT("첫 표적");
	if (!Order.Hits) return FString(Lead)+TEXT("   ·   추가 피해 없음");
	return FString::Printf(TEXT("%s   ·   %d개 부대에 %d 피해"),Lead,Order.Hits,Order.Damage);
}
}

void AEWFrontierHUD::DrawOpening(const FBattlefront& B)
{
	if (B.Stage==ERoundStage::Report) return;
	using namespace EW::Frontier::HUD;
	using Field=FRealmField;
	const auto& Order=B.OpeningOrder();
	const bool Placing=B.Stage==ERoundStage::Draft;
	auto Tip=[&](FString Text,FLinearColor Tint)
	{
		Plate(474,736,652,36,Base,Border,7);
		Label(800,754,MoveTemp(Text),18,Tint,1);
	};
	auto Ring=[&](FVector2D Center,FVector2D Radius,FLinearColor Tint,float Weight)
	{
		const int Steps=Radius.X>64 ? 44 : 26;
		auto Prev=Center+FVector2D(Radius.X,0);
		for (int I=1;I<=Steps;++I)
		{
			const double Angle=I*UE_TWO_PI/Steps;
			const auto Next=Center+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*Radius;
			Line(Prev.X,Prev.Y,Next.X,Next.Y,Tint,Weight);
			Prev=Next;
		}
	};
	if (!Placing && !Order.Active())
	{
		if (Order.Source<0 || B.FightSeconds-Order.ResolvedAt>1.8f) return;
		Tip(OpeningResult(Order),Order.Result==FOpeningOrder::EResult::Hit ? Gold : Paper);
		const double T=(B.FightSeconds-Order.ResolvedAt)/.55;
		if (T>=0 && T<1)
			Ring(Field::Project(Order.Impact),FVector2D(45,22)*(1+T),Ink(0xffda89,1-T),3);
		return;
	}
	if (Placing && (!B.HasOpeningChoice() || RealmUI.MovingStack(Mouse))) return;
	const int Selected=Placing ? RealmUI.OpeningSlot : INDEX_NONE;
	const int Hover=Selected>=0 ? RealmUI.OpeningMarkAt(Mouse) : INDEX_NONE;
	const bool Preview=Hover>=0 && (Selected!=Order.Source || Hover!=Order.Target);
	const int From=Preview ? Selected : Order.Source;
	const int To=Preview ? Hover : Order.Target;
	const int I=B.UnitAtSlot(true,From);
	const int J=B.UnitAtSlot(false,To);
	if (I<0 || J<0 || (Selected>=0 && Selected!=From))
	{
		if (Placing) Tip(Selected<0 ? TEXT("첫 표적 지정   ·   아군 한 부대를 클릭한 뒤 적을 우클릭") :
			Order.Active() ? TEXT("다른 적을 우클릭하면 기존 지시를 바꿉니다") :
			TEXT("먼저 공격할 적을 우클릭   ·   첫 공격 뒤에는 자동 전투"),Paper);
		return;
	}
	const auto& U=B.Units[I];
	const int AimIndex=B.OpeningTarget(U,To);
	if (!B.Units.IsValidIndex(AimIndex)) return;
	const auto Source=Field::Project(U.At());
	const auto Mark=Field::Project(B.Units[J].At());
	const auto& Victim=B.Units[AimIndex];
	const auto Target=Field::Project(Victim.At());
	const auto Tint=Preview ? Ally : Gold;
	Ring(Source,{41,19},Tint,2.5f);
	Ring(Mark,{43,21},Tint,3);
	Gem(Mark.X,Mark.Y+32,6,Tint);
	if (!Placing) return;

	// Only join two actual stacks. No path or line follows the pointer across the field.
	const auto Axis=(Target-Source).GetSafeNormal();
	const FVector2D Side(-Axis.Y,Axis.X);
	const auto Start=Source+Axis*44,End=Target-Axis*47;
	Line(Start.X,Start.Y,End.X,End.Y,Ink(0x16111b,.65f),5);
	Line(Start.X,Start.Y,End.X,End.Y,Tint,2);
	for (int Sign:{-1,1})
	{
		const auto Wing=End-Axis*15+Side*(8*Sign);
		Line(End.X,End.Y,Wing.X,Wing.Y,Tint,3);
	}
	if (J!=AimIndex) Ring(Target,{45,23},Enemy,3);

	const bool Far=(U.AimAt(Victim)-U.At()).SizeSquared()>U.ReachSquared();
	const double Radius=U.BlastRadius();
	const bool Lightning=U.Company==ECompany::StormHawk;
	const int Arc=Lightning ? B.ArcTarget(AimIndex) : INDEX_NONE;
	if (Radius>0)
		Ring(Target,Field::Project(Victim.At()+FVector2D(Radius,Radius))-Target,Tint,2);
	int Count=1;
	for (int K=0;K<B.Units.Num();++K)
	{
		const auto& Other=B.Units[K];
		if (K==AimIndex || Other.Friendly() || (K!=Arc && (!Radius || (Other.At()-Victim.At()).SizeSquared()>Radius*Radius))) continue;
		const auto Pt=Field::Project(Other.At());
		++Count;
		if (K==Arc) Line(Target.X,Target.Y,Pt.X,Pt.Y,Ink(0x85cdff),3);
		Ring(Pt,{38,18},Tint,2);
	}
	FString Reason;
	if (J!=AimIndex) Reason=Victim.Stats.Skill==ECitySkill::Hold ? TEXT("수비병이 대신 막음") : TEXT("접전 중인 적이 먼저");
	else if (U.Stats.Skill==ECitySkill::Hook) Reason=TEXT("첫 공격만 지정   ·   꼬리손은 가장 먼 적에게");
	else if (U.Stats.Skill==ECitySkill::Flank) Reason=TEXT("측면 돌파 시 후열 우선");
	else if (Far) Reason=TEXT("사거리까지 이동");
	else if (U.Stats.Skill==ECitySkill::Moonfall) Reason=TEXT("주문 준비 후 발사");
	else Reason=TEXT("사거리 안");
	if (Radius>0 || Lightning) Reason+=FString::Printf(TEXT("   ·   현재 대형에서 %d개 부대"),Count);
	const auto Action=Preview ? (Order.Active() ? TEXT("우클릭으로 변경") : TEXT("우클릭으로 지정")) :
		Selected==From ? TEXT("같은 적 우클릭으로 해제") : TEXT("Esc로 해제");
	Tip(Reason+TEXT("   ·   ")+Action,Tint);
}
