// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EW/Forces/EWCharacterBase.h"
#include "EWNPCBase.generated.h"

UCLASS()
class ENTIREWORLD_API AEWNPCBase : public AEWCharacterBase
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AEWNPCBase();

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	virtual void Interact(class AEWHero* Interactor);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|UI")
	TObjectPtr<class UTexture2D> NPCPortrait;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Shop")
	TArray<TObjectPtr<class UEWItemData>> ShopItems;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
};
