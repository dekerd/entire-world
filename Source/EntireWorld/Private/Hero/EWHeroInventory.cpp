#include "EW/Economy/EWPlayerState.h"
#include "EW/Hero/EWHero.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "Components/PrimitiveComponent.h"
#include "AIController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "EW/Contracts/EWCollision.h"
#include "EW/Hero/EWItemData.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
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
bool AEWHero::EquipItem(class UEWItemData* ItemToEquip)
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

bool AEWHero::UnequipItem(class UEWItemData* ItemToUnequip)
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

bool AEWHero::AddItemToInventory(class UEWItemData* ItemData)
{

	if (!ItemData) return false;

	if (ItemData->ItemType == EEWItemType::Weapon && EquippedWeapons.Num() < MAX_EQUIP_ITEM)
	{
		EquippedWeapons.Add(ItemData);
		WeaponCoolTime.Add(0.0f);
	}
	else
	{
		InventoryItems.Add(ItemData);
	}

	if (IEWWorldEvents* PlayerController = Cast<IEWWorldEvents>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PlayerController->PlayRandomItemPickupSound();
	}
	OnInventoryUpdated.Broadcast();

	return true;
}

// EW: DP-EQUIP
bool AEWHero::PurchaseItem(UEWItemData* Item, AEWPlayerState* Buyer)
{
	return IsValid(Item) && IsValid(Buyer) && Buyer->TryPurchase(Item->ItemPrice,
		[this, Item] { return AddItemToInventory(Item); });
}
