#include "EW/Economy/BVPlayerState.h"
#include "EW/Hero/BVHero.h"
#include "EW/Contracts/BVPlayerPorts.h"
#include "Components/PrimitiveComponent.h"
#include "AIController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "EW/Contracts/BVCollision.h"
#include "EW/Hero/BVItemData.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Damage.h"
#include "Components/WidgetComponent.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"

// EW: DP-EQUIP
bool ABVHero::EquipItem(class UBVItemData* ItemToEquip)
{
	if (!ItemToEquip || EquippedWeapons.Num() >= MAX_EQUIP_ITEM) return false;

	if (InventoryItems.Contains(ItemToEquip))
	{
		InventoryItems.RemoveSingle(ItemToEquip);
		EquippedWeapons.Add(ItemToEquip);
		WeaponCoolTime.Add(0.0f);

		OnInventoryUpdated.Broadcast();
		return true;
	}
	return false;
}

bool ABVHero::UnequipItem(class UBVItemData* ItemToUnequip)
{
	if (!ItemToUnequip) return false;

	int32 Index = EquippedWeapons.Find(ItemToUnequip);
	if (Index != INDEX_NONE)
	{
		EquippedWeapons.RemoveAt(Index);
		WeaponCoolTime.RemoveAt(Index);
		InventoryItems.Add(ItemToUnequip);

		OnInventoryUpdated.Broadcast();
		return true;
	}
	return false;
}

bool ABVHero::AddItemToInventory(class UBVItemData* ItemData)
{

	if (!ItemData) return false;

	if (ItemData->ItemType == EItemType::Weapon && EquippedWeapons.Num() < MAX_EQUIP_ITEM)
	{
		EquippedWeapons.Add(ItemData);
		WeaponCoolTime.Add(0.0f);
	}
	else
	{
		InventoryItems.Add(ItemData);
	}

	if (IBVWorldEvents* PlayerController = Cast<IBVWorldEvents>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PlayerController->PlayRandomItemPickupSound();
	}
	OnInventoryUpdated.Broadcast();

	return true;
}

// EW: DP-EQUIP
bool ABVHero::PurchaseItem(UBVItemData* Item, ABVPlayerState* Buyer)
{
	return IsValid(Item) && IsValid(Buyer) && Buyer->TryPurchase(Item->ItemPrice,
		[this, Item] { return AddItemToInventory(Item); });
}
