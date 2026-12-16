#pragma once

#include "CoreMinimal.h"
#include "EW/Forces/EWUnitBase.h"
#include "EWHero.generated.h"

class UEWItemData;
class UEWHeroData;
class UEWPlayerData;
class UEWCombatAttributeSet;
class UEWHealthComponent;
class UAIPerceptionStimuliSourceComponent;
struct FOnAttributeChangeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryUpdated);

UCLASS()
class ENTIREWORLD_API AEWHero : public AEWUnitBase
{
	GENERATED_BODY()

public:
	AEWHero();

	virtual void Tick(float DeltaTime) override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

// Selection
public:
	virtual void SetSelected_Implementation(bool bInSelected) override;
	virtual void SetHovered_Implementation(bool bInHovered) override;

// GAS / Stats
public:
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual bool IsUnitDead() const override;
	virtual float GetUnitVisionRadius() const override;
	virtual UEWHealthComponent* GetUnitHealthComponent() const override;
	virtual void IssueUnitMoveCommand(const FVector& Destination) override;
	virtual void IssueUnitAttackMoveCommand(const FVector& Destination) override;
	virtual void StopUnitCommand() override;

	UFUNCTION(BlueprintPure, Category = "GAS")
	UEWHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hero|Data")
	TObjectPtr<UEWHeroData> HeroData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hero|Data", meta = (DeprecatedProperty, DeprecationMessage = "Use HeroData instead. Kept only for legacy DA_PlayerData migration."))
	TObjectPtr<UEWPlayerData> PlayerData;

	const UEWPlayerData* GetResolvedHeroData() const;

	UFUNCTION(BlueprintCallable, Category = "Player|Data")
	void ApplyInitStatFromDataAsset();

	UFUNCTION(BlueprintCallable, Category = "Player|Data")
	void ApplyPresentationFromDataAsset();

	void HandleDeath();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAIPerceptionStimuliSourceComponent> StimuliSourceComponent;

private:
	FDelegateHandle MovementSpeedChangedDelegateHandle;

	void BindMovementSpeedAttribute();
	void UnbindMovementSpeedAttribute();
	void ApplyMovementSpeedToMovementComponent(float NewMovementSpeed);
	void HandleMovementSpeedChanged(const FOnAttributeChangeData& Data);

// Inventory and Weapons
public:
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool EquipItem(UEWItemData* ItemToEquip);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool UnequipItem(UEWItemData* ItemToUnequip);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	const TArray<UEWItemData*>& GetEquippedWeapons() const { return EquippedWeapons; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void EquipWeapon(UEWItemData* NewWeapon) { CurrentWeapon = NewWeapon; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItemToInventory(UEWItemData* ItemData);
	bool PurchaseItem(UEWItemData* Item, class AEWPlayerState* Buyer);

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryUpdated OnInventoryUpdated;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	const TArray<UEWItemData*>& GetInventoryItems() const { return InventoryItems; }

	uint8 MAX_EQUIP_ITEM = 8;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<TObjectPtr<UEWItemData>> EquippedWeapons;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UEWItemData> CurrentWeapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<TObjectPtr<UEWItemData>> InventoryItems;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<float> WeaponCoolTime;

// Attack
protected:
	UPROPERTY(EditAnywhere, Category = "Combat")
	TObjectPtr<class USphereComponent> VisionSphere;

	float FireInterval = 1.0f;
	float TimeSinceLastShot = 0.0f;
	float GlobalFireTimer = 0.0f;
	const float MinFireInterval = 0.2f;

	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> EnemiesInRange;

	UFUNCTION()
	void OnVisionRadiusBeginOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void OnVisionRadiusEndOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	void AutoFire(float DeltaSecond);
	AActor* FindNearestEnemyInRange() const;
	void FireDefaultLaserBeam(float DeltaSecond);
	void FireWeapons(float DeltaSecond, int32 WeaponIndex);
	void FireDefaultMissile(UEWItemData* ItemData, AActor* Target);

// Sound Effects
public:
	void PlayRandomMoveSound();
	virtual void PlayFootstepSound() override;

protected:
	UPROPERTY(EditAnywhere, Category = "Audio")
	TArray<TObjectPtr<class USoundBase>> MoveSounds;

	UPROPERTY(EditAnywhere, Category = "Audio")
	float MoveSoundCooldown = 5.0f;

	float LastMoveSoundTime = -10.0f;
};
