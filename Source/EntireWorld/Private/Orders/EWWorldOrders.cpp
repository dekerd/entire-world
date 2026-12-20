#include "EW/Orders/EWPlayerController.h"
#include "EW/Hud/EWHUDShortcutBarWidget.h"
#include "EnhancedInputComponent.h"
#include "EWWorld.hpp"

namespace EW::Orders
{
using namespace core_architecture_World;

class FPlayerOrders final : public Engine_PlayerOrders
{
	TWeakObjectPtr<AEWPlayerController> Player;

	template<class F>
	Delivery Send(F Apply)
	{
		auto* Target = Player.Get();
		if (Target) Apply(*Target);
		return Delivery(Delivery::Arg_delivered{Target != nullptr});
	}

public:
	explicit FPlayerOrders(AEWPlayerController& Owner) : Player(&Owner) {}

	ControllerState ReadInputState() const override
	{
		const auto* P = Player.Get();
		return ControllerState(ControllerState::Arg_labels{P && P->bOverheadWidgetsVisible},
			ControllerState::Arg_waiting{P && P->bPendingAttackMoveCommand},
			ControllerState::Arg_dragging{P && P->bIsDragSelecting});
	}

	Delivery PanCamera(const PanAxis& Input) override
	{
		return Send([&](auto& P) { P.OnCameraPan(FVector2D(Input.x.value(),Input.y.value())); });
	}

	Delivery ZoomCamera(const WheelAxis& Input) override
	{
		return Send([&](auto& P) { P.OnCameraZoom(static_cast<float>(Input.delta.value())); });
	}

	Delivery CenterCamera() override { return Send([](auto& P) { P.OnCameraCenterPressed(); }); }
	Delivery FocusBattle() override { return Send([](auto& P) { P.OnFocusLastCombatPressed(); }); }
	Delivery FocusHome() override { return Send([](auto& P) { P.OnFocusFirstCityPressed(); }); }
	Delivery FocusCapture() override { return Send([](auto& P) { P.OnFocusSecondCityPressed(); }); }
	Delivery SelectLeader() override { return Send([](auto& P) { P.OnSelectHeroPressed(); }); }
	Delivery MoveUnits() override { return Send([](auto& P) { P.MoveToLocation(); }); }
	Delivery ArmAttack() override { return Send([](auto& P) { P.OnAttackMovePressed(); }); }
	Delivery StopUnits() override { return Send([](auto& P) { P.OnStopCommandPressed(); }); }
	Delivery StartSelection() override { return Send([](auto& P) { P.OnSelectPressed(); }); }
	Delivery FinishSelection() override { return Send([](auto& P) { P.OnSelectReleased(); }); }
	Delivery ChooseBuilding() override { return Send([](auto& P) { P.OnBuildKeyPressed(); }); }
	Delivery PlaceBuilding() override { return Send([](auto& P) { P.OnBuildClick(); }); }
	Delivery ToggleBag() override { return Send([](auto& P) { P.ApplyToggleInventoryUI(); }); }
	Delivery ToggleQuest() override { return Send([](auto& P) { P.ApplyToggleQuestPageUI(); }); }
	Delivery ToggleSkills() override { return Send([](auto& P) { P.ApplyToggleSkillTreeUI(); }); }
	Delivery Dismiss() override { return Send([](auto& P) { P.ApplyCloseCurrentUI(); }); }
	Delivery ToggleLabels() override { return Send([](auto& P) { P.ApplyToggleOverheadWidgets(); }); }
};

static void Bind(UEnhancedInputComponent& Input, const UInputAction* Action, ETriggerEvent Trigger,
	std::function<Delivery()> Callback)
{
	if (Action) Input.BindActionValueLambda(Action,Trigger,
		[Callback=std::move(Callback)](const FInputActionValue&) { Callback(); });
}
}

struct AEWPlayerController::FWorldBindings
{
	core_architecture_World::Screen_WorldMap Map;
	explicit FWorldBindings(AEWPlayerController& Player)
		: Map(core_architecture_World::screen_WorldMap(core_architecture_World::bind({std::make_shared<EW::Orders::FPlayerOrders>(Player)}))) {}
};

void AEWPlayerController::InitializeControls()
{
	WorldBindings = MakeShared<FWorldBindings>(*this);
}

bool AEWPlayerController::AreOverheadWidgetsVisible() const
{
	return Controls().Map.Status().labels;
}

void AEWPlayerController::ToggleInventoryUI() { Controls().Map.InventoryButton(); }
void AEWPlayerController::ToggleQuestPageUI() { Controls().Map.QuestButton(); }
void AEWPlayerController::ToggleSkillTreeUI() { Controls().Map.SkillButton(); }
void AEWPlayerController::CloseCurrentUI() { Controls().Map.CloseButton(); }
void AEWPlayerController::ToggleOverheadWidgets() { Controls().Map.LabelsButton(); }

// EW: DP-INPUT
void AEWPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	auto* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input) return;
	const auto& Map = Controls().Map;
	if (CameraPanAction)
	{
		Input->BindActionValueLambda(CameraPanAction,ETriggerEvent::Triggered,
			[Pan=Map.PanButton](const FInputActionValue& Value)
			{
				const FVector2D V = Value.Get<FVector2D>();
				if (V.ContainsNaN()) return;
				Pan(core_architecture_World::PanAxis(core_architecture_World::PanAxis::Arg_x{core_architecture_World::Axis::parse(V.X)},
					core_architecture_World::PanAxis::Arg_y{core_architecture_World::Axis::parse(V.Y)}));
			});
	}
	if (CameraZoomAction)
	{
		Input->BindActionValueLambda(CameraZoomAction,ETriggerEvent::Triggered,
			[Zoom=Map.ZoomButton](const FInputActionValue& Value)
			{
				const float Delta = Value.Get<float>();
				if (FMath::IsFinite(Delta))
					Zoom(core_architecture_World::WheelAxis(core_architecture_World::WheelAxis::Arg_delta{core_architecture_World::Axis::parse(Delta)}));
			});
	}
	EW::Orders::Bind(*Input,CameraCenterAction,ETriggerEvent::Started,Map.CenterButton);
	EW::Orders::Bind(*Input,FocusLastCombatAction,ETriggerEvent::Started,Map.LastBattleButton);
	EW::Orders::Bind(*Input,FocusFirstCityAction,ETriggerEvent::Started,Map.FirstCityButton);
	EW::Orders::Bind(*Input,FocusSecondCityAction,ETriggerEvent::Started,Map.SecondCityButton);
	EW::Orders::Bind(*Input,SelectHeroAction,ETriggerEvent::Started,Map.HeroButton);
	EW::Orders::Bind(*Input,MoveAction,ETriggerEvent::Started,Map.MoveButton);
	EW::Orders::Bind(*Input,AttackMoveAction,ETriggerEvent::Started,Map.AttackButton);
	EW::Orders::Bind(*Input,StopCommandAction,ETriggerEvent::Started,Map.StopButton);
	EW::Orders::Bind(*Input,SelectAction,ETriggerEvent::Started,Map.PressButton);
	EW::Orders::Bind(*Input,SelectAction,ETriggerEvent::Completed,Map.ReleaseButton);
	EW::Orders::Bind(*Input,SelectAction,ETriggerEvent::Canceled,Map.ReleaseButton);
	EW::Orders::Bind(*Input,BuildAction,ETriggerEvent::Started,Map.BuildButton);
	EW::Orders::Bind(*Input,BuildClickAction,ETriggerEvent::Started,Map.PlaceButton);
	EW::Orders::Bind(*Input,InventoryAction,ETriggerEvent::Started,Map.InventoryButton);
	EW::Orders::Bind(*Input,CloseUIAction,ETriggerEvent::Started,Map.CloseButton);
	EW::Orders::Bind(*Input,ToggleOverheadWidgetsAction,ETriggerEvent::Started,Map.LabelsButton);
}

void AEWPlayerController::HandleHUDShortcutRequested(EEWHUDShortcut Shortcut)
{
	MarkUIClickConsumed();
	const auto& Map = Controls().Map;
	switch (Shortcut)
	{
	case EEWHUDShortcut::Inventory: Map.InventoryButton(); break;
	case EEWHUDShortcut::QuestPage: Map.QuestButton(); break;
	case EEWHUDShortcut::SkillTree: Map.SkillButton(); break;
	default: break;
	}
}
