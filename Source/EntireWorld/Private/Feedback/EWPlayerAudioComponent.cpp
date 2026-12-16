// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Feedback/EWPlayerAudioComponent.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

UEWPlayerAudioComponent::UEWPlayerAudioComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// EW: DP-CUES
void UEWPlayerAudioComponent::BeginPlay()
{
	Super::BeginPlay();

	StartAutoAudio();
}

void UEWPlayerAudioComponent::StartAutoAudio()
{
	if (bAutoPlayBGM)
	{
		PlayBackgroundMusic();
	}
}

void UEWPlayerAudioComponent::PlayBackgroundMusic()
{
	if (BGMComponent) return;
	if (BGMPlaylist.Num() == 0) return;

	const int32 RandomIndex = FMath::RandRange(0, BGMPlaylist.Num() - 1);
	if (!BGMPlaylist[RandomIndex]) return;

	const float SoundDuration = BGMPlaylist[RandomIndex]->GetDuration();
	const float RandomStartTime = FMath::FRandRange(0.f, SoundDuration / 2);
	BGMComponent = UGameplayStatics::CreateSound2D(this, BGMPlaylist[RandomIndex], BGMVolume, 1.0f, 0.0f, nullptr, true);
	if (BGMComponent)
	{
		BGMComponent->FadeIn(BGMFadeInDuration, BGMFadeInTargetVolume, RandomStartTime);
	}
}

void UEWPlayerAudioComponent::PlayAnnouncerVoice(EEWAnnouncerEvent EventType)
{
	UWorld* World = GetWorld();
	if (!World) return;

	const float CurrentTime = World->GetTimeSeconds();

	if (EventType == EEWAnnouncerEvent::BaseUnderAttack)
	{
		if (CurrentTime - LastBaseAttackVoiceTime < BaseAttackVoiceCooldown)
		{
			return;
		}
		LastBaseAttackVoiceTime = CurrentTime;
	}
	else
	{
		if (const float* Cooldown = AnnouncerCooldowns.Find(EventType))
		{
			const float* LastTime = LastAnnouncerPlayTime.Find(EventType);
			if (LastTime && CurrentTime - *LastTime < *Cooldown)
			{
				return;
			}
			LastAnnouncerPlayTime.Add(EventType, CurrentTime);
		}
	}

	if (TObjectPtr<USoundBase>* FoundSound = AnnouncerVoices.Find(EventType))
	{
		if (*FoundSound)
		{
			UGameplayStatics::PlaySound2D(this, *FoundSound, AnnouncerVolumeMultiplier);
		}
	}
}

void UEWPlayerAudioComponent::PlayGoldPickupSound()
{
	if (GoldPickupSound)
	{
		UGameplayStatics::PlaySound2D(this, GoldPickupSound, GoldPickupSoundVolume, GoldPickupSoundPitch);
	}
}

void UEWPlayerAudioComponent::PlayRandomItemPickupSound()
{
	if (ItemPickupSounds.Num() == 0) return;

	const int32 RandomIndex = FMath::RandRange(0, ItemPickupSounds.Num() - 1);
	if (ItemPickupSounds[RandomIndex])
	{
		UGameplayStatics::PlaySound2D(this, ItemPickupSounds[RandomIndex], ItemPickupSoundVolume);
	}
}

void UEWPlayerAudioComponent::PlayCityDiscoveredSound()
{
	if (CityDiscoveredSounds.Num() == 0) return;

	const int32 RandomIndex = FMath::RandRange(0, CityDiscoveredSounds.Num() - 1);
	if (CityDiscoveredSounds[RandomIndex])
	{
		UGameplayStatics::PlaySound2D(this, CityDiscoveredSounds[RandomIndex], CityDiscoveredSoundVolume, CityDiscoveredSoundPitch);
	}
}

void UEWPlayerAudioComponent::PlayUISound(EEWUISoundEvent EventType)
{
	USoundBase* SoundToPlay = nullptr;
	if (TObjectPtr<USoundBase>* FoundSound = UISounds.Find(EventType))
	{
		SoundToPlay = FoundSound->Get();
	}

	if (!SoundToPlay && bFallbackToGenericUISounds)
	{
		const EEWUISoundEvent FallbackEvent =
			(EventType == EEWUISoundEvent::InventoryClose ||
			 EventType == EEWUISoundEvent::ConstructionMenuClose ||
			 EventType == EEWUISoundEvent::QuestPageClose ||
			 EventType == EEWUISoundEvent::SkillTreeClose)
				? EEWUISoundEvent::GenericClose
				: EEWUISoundEvent::GenericOpen;

		if (TObjectPtr<USoundBase>* FallbackSound = UISounds.Find(FallbackEvent))
		{
			SoundToPlay = FallbackSound->Get();
		}
	}

	if (SoundToPlay)
	{
		UGameplayStatics::PlaySound2D(this, SoundToPlay, UISoundVolume, UISoundPitch);
	}
}
