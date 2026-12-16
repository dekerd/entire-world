// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EW/Contracts/BVAnnouncerEvent.h"
#include "BVPlayerAudioComponent.generated.h"

class UAudioComponent;
class USoundBase;

UENUM(BlueprintType)
enum class EBVUISoundEvent : uint8
{
	GenericOpen UMETA(DisplayName = "Generic Open"),
	GenericClose UMETA(DisplayName = "Generic Close"),
	InventoryOpen UMETA(DisplayName = "Inventory Open"),
	InventoryClose UMETA(DisplayName = "Inventory Close"),
	ConstructionMenuOpen UMETA(DisplayName = "Construction Menu Open"),
	ConstructionMenuClose UMETA(DisplayName = "Construction Menu Close"),
	QuestPageOpen UMETA(DisplayName = "Quest Page Open"),
	QuestPageClose UMETA(DisplayName = "Quest Page Close"),
	SkillTreeOpen UMETA(DisplayName = "Skill Tree Open"),
	SkillTreeClose UMETA(DisplayName = "Skill Tree Close")
};

UCLASS(BlueprintType, Blueprintable, ClassGroup=(Audio), meta=(BlueprintSpawnableComponent))
class BRAIN_IN_A_VAT_API UBVPlayerAudioComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBVPlayerAudioComponent();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StartAutoAudio();

	UFUNCTION(BlueprintCallable, Category = "Audio|BGM")
	void PlayBackgroundMusic();

	UFUNCTION(BlueprintCallable, Category = "Audio|Announcer")
	void PlayAnnouncerVoice(EBVAnnouncerEvent EventType);

	UFUNCTION(BlueprintCallable, Category = "Audio|Pickup")
	void PlayGoldPickupSound();

	UFUNCTION(BlueprintCallable, Category = "Audio|Pickup")
	void PlayRandomItemPickupSound();

	UFUNCTION(BlueprintCallable, Category = "Audio|Discovery")
	void PlayCityDiscoveredSound();

	UFUNCTION(BlueprintCallable, Category = "Audio|UI")
	void PlayUISound(EBVUISoundEvent EventType);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|BGM")
	bool bAutoPlayBGM = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|BGM")
	TArray<TObjectPtr<USoundBase>> BGMPlaylist;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|BGM")
	float BGMVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|BGM")
	float BGMFadeInDuration = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|BGM")
	float BGMFadeInTargetVolume = 0.5f;

	UPROPERTY()
	TObjectPtr<UAudioComponent> BGMComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Pickup")
	TArray<TObjectPtr<USoundBase>> ItemPickupSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Pickup")
	float ItemPickupSoundVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Pickup")
	TObjectPtr<USoundBase> GoldPickupSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Pickup")
	float GoldPickupSoundVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Pickup")
	float GoldPickupSoundPitch = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|UI")
	TMap<EBVUISoundEvent, TObjectPtr<USoundBase>> UISounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|UI")
	float UISoundVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|UI")
	float UISoundPitch = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|UI")
	bool bFallbackToGenericUISounds = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Discovery")
	TArray<TObjectPtr<USoundBase>> CityDiscoveredSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Discovery")
	float CityDiscoveredSoundVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Discovery")
	float CityDiscoveredSoundPitch = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio|Announcer")
	TMap<EBVAnnouncerEvent, TObjectPtr<USoundBase>> AnnouncerVoices;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio|Announcer")
	float BaseAttackVoiceCooldown = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio|Announcer")
	TMap<EBVAnnouncerEvent, float> AnnouncerCooldowns;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio|Announcer")
	float AnnouncerVolumeMultiplier = 2.0f;

	float LastBaseAttackVoiceTime = -100.0f;

	TMap<EBVAnnouncerEvent, float> LastAnnouncerPlayTime;
};
