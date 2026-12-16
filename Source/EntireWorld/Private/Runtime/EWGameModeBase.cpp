// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Runtime/EWGameModeBase.h"
#include "EW/Hero/EWHero.h"
#include "EW/Orders/EWPlayerController.h"
#include "EW/Economy/EWPlayerState.h"
#include "Kismet/GameplayStatics.h"

AEWGameModeBase::AEWGameModeBase()
{
	// PlayerState
	PlayerStateClass = AEWPlayerState::StaticClass();
}

// EW: DP-BOOT
void AEWGameModeBase::GameOver(uint8 LosingTeam)
{
	UGameplayStatics::SetGamePaused(GetWorld(), true);
}
