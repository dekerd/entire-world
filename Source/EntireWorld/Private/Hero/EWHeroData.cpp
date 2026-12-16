#include "EW/Hero/EWHeroData.h"

void UEWHeroData::CopyFromSourcePlayerData()
{
	CopyFromPlayerData(SourcePlayerData);
}

void UEWHeroData::CopyFromPlayerData(const UEWPlayerData* SourceData)
{
	if (!SourceData)
	{
		return;
	}

#if WITH_EDITOR
	Modify();
#endif

	PlayerName = SourceData->PlayerName;
	PlayerIcon = SourceData->PlayerIcon;
	Description = SourceData->Description;
	CharacterMesh = SourceData->CharacterMesh;
	AnimClass = SourceData->AnimClass;
	MeshRelativeRotation = SourceData->MeshRelativeRotation;
	CharacterScale = SourceData->CharacterScale;
	MeshGroundOffset = SourceData->MeshGroundOffset;
	CapsuleRadius = SourceData->CapsuleRadius;
	CapsuleHalfHeight = SourceData->CapsuleHalfHeight;
	MaxHealth = SourceData->MaxHealth;
	HealthRegen = SourceData->HealthRegen;
	MaxMana = SourceData->MaxMana;
	ManaRegen = SourceData->ManaRegen;
	Damage = SourceData->Damage;
	Defense = SourceData->Defense;
	AttackSpeed = SourceData->AttackSpeed;
	AttackRange = SourceData->AttackRange;
	MovementSpeed = SourceData->MovementSpeed;
	RotationRateYaw = SourceData->RotationRateYaw;
	JumpZVelocity = SourceData->JumpZVelocity;
	AirControl = SourceData->AirControl;
	BrakingDecelerationWalking = SourceData->BrakingDecelerationWalking;
	MinAnalogWalkSpeed = SourceData->MinAnalogWalkSpeed;
	VisionRadius = SourceData->VisionRadius;
	OverheadWidgetClass = SourceData->OverheadWidgetClass;

#if WITH_EDITOR
	MarkPackageDirty();
#endif
}
