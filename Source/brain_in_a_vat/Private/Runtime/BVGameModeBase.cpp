// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Runtime/BVGameModeBase.h"
#include "EW/Hero/BVHero.h"
#include "EW/Orders/BVPlayerController.h"
#include "EW/Economy/BVPlayerState.h"
#include "Kismet/GameplayStatics.h"

ABVGameModeBase::ABVGameModeBase()
{
	// PlayerState
	PlayerStateClass = ABVPlayerState::StaticClass();
}

// EW: DP-BOOT
void ABVGameModeBase::GameOver(uint8 LosingTeam)
{
	UGameplayStatics::SetGamePaused(GetWorld(), true);
}
