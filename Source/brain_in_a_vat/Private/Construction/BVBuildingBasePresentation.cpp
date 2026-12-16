#include "EW/Construction/BVBuildingBase.h"
#include "EW/Feedback/BVStaticHoverRingComponent.h"
#include "EW/Feedback/BVSelectionHighlightComponent.h"
#include "EW/Orders/BVPlayerController.h"
#include "EW/City/BVCityBase.h"
#include "EngineUtils.h"
#include "Components/WidgetComponent.h"
#include "Components/BoxComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "EW/Contracts/BVCollision.h"
#include "EW/Forces/UnitStats.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Combat/GASTags.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInterface.h"

void ABVBuildingBase::InitDynamicMaterials()
{
	DynamicMaterials.Reset();

	if (!StaticMeshComponent) return;

	const int32 NumMaterials = StaticMeshComponent->GetNumMaterials();
	DynamicMaterials.Reserve(NumMaterials);

	// 인스턴스별 위상 오프셋. 머티리얼이 PhaseOffset 파라미터를 쓰면 펄스가 건물마다 어긋남.
	// 0~TwoPi 범위: sin/cos 기반 펄스에 그대로 더해 쓰기 좋음.
	const float InstancePhaseOffset = FMath::FRandRange(0.f, UE_TWO_PI);

	for (int32 Index = 0; Index < NumMaterials; ++Index)
	{
		UMaterialInterface* SourceMat = StaticMeshComponent->GetMaterial(Index);
		if (!SourceMat) continue;

		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(SourceMat, this);
		if (!MID) continue;

		MID->SetScalarParameterValue(PhaseOffsetParamName, InstancePhaseOffset);

		StaticMeshComponent->SetMaterial(Index, MID);
		DynamicMaterials.Add(MID);
	}
}

void ABVBuildingBase::SetEmissionColor(const FLinearColor& InColor)
{
	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (MID)
		{
			MID->SetVectorParameterValue(EmissionColorParamName, InColor);
		}
	}
}

void ABVBuildingBase::ApplyOwningCityEmissionColor()
{
	// 도시 자신은 자체 UpdateEmissionColorForCurrentTeam에서 색을 잡으므로 여기서 건드리지 않는다.
	if (Cast<ABVCityBase>(this)) return;

	ABVCityBase* City = OwningCity.Get();
	if (!City) return;

	FLinearColor Target;
	switch (TeamType)
	{
	case EBVTeam::Player: Target = City->PlayerEmissionColor;  break;
	case EBVTeam::Enemy:  Target = City->EnemyEmissionColor;   break;
	default:              Target = City->NeutralEmissionColor; break;
	}

	SetEmissionColor(Target);
}

void ABVBuildingBase::SetSelected_Implementation(bool bInSelected)
{
	bIsHovered = bInSelected;
	HoverTargetValue = bInSelected ? 1.f : 0.f;

	if (SelectionHighlightComponent)
	{
		SelectionHighlightComponent->SetSelected(bInSelected, TeamType);
	}

	if (StaticHoverRingComponent)
	{
		StaticHoverRingComponent->SetHovered(false, TeamType);
	}

	if (!bInSelected) return;

	// 호버 시작 시점에 팀 색을 고정. attitude가 아닌 실제 팀 ID로 판정
	// (attitude는 점령용으로 중립을 적대로 취급해서 색 오인 유발).
	EBVTeam ViewerTeam = EBVTeam::None;
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (IGenericTeamAgentInterface* TeamAgentPC = Cast<IGenericTeamAgentInterface>(PC))
		{
			ViewerTeam = static_cast<EBVTeam>(TeamAgentPC->GetGenericTeamId().GetId());
		}
	}

	// 아군=녹, 적=적, 중립=청.
	if (TeamType == EBVTeam::Neutral)
	{
		HoverTintColor = FLinearColor(0.2f, 0.6f, 1.f);
	}
	else if (TeamType == ViewerTeam)
	{
		HoverTintColor = FLinearColor(0.2f, 1.f, 0.4f);
	}
	else
	{
		HoverTintColor = FLinearColor(1.f, 0.25f, 0.25f);
	}

	// 첫 프레임에 MID가 준비되어 있지 않았다면(호버 직전까지 로드 지연) 지금 만들어둠.
	if (!HoverRingMID && HoverRingDecal && !HoverRingMaterial.IsNull())
	{
		if (UMaterialInterface* Src = HoverRingMaterial.LoadSynchronous())
		{
			HoverRingMID = UMaterialInstanceDynamic::Create(Src, this);
			HoverRingDecal->SetDecalMaterial(HoverRingMID);
		}
	}
}

void ABVBuildingBase::SetHovered_Implementation(bool bInHovered)
{
	if (SelectionHighlightComponent)
	{
		SelectionHighlightComponent->SetHovered(bInHovered, TeamType);
	}
}

void ABVBuildingBase::UpdateHoverAnim(float DeltaTime)
{
	// Hover ring 렌더링은 StaticHoverRingComponent가 전담. 여기서는 interp 값만 유지.
	HoverCurrentValue = FMath::FInterpTo(HoverCurrentValue, HoverTargetValue, DeltaTime, HoverEaseSpeed);

	// 기존 Decal(HoverRingDecal)은 BP 호환성 유지용으로 남아있지만 visibility를 항상 꺼둠.
	if (HoverRingDecal && HoverRingDecal->IsVisible())
	{
		HoverRingDecal->SetVisibility(false);
		HoverRingDecal->SetHiddenInGame(true);
	}
}
