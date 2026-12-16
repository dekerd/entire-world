// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EWGameModeBase.generated.h"


/**
 *
 */
UCLASS()
class ENTIREWORLD_API AEWGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:

	AEWGameModeBase();

	void GameOver(uint8 LosingTeam);
};
