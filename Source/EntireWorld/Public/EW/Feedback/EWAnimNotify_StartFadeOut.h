// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "EWAnimNotify_StartFadeOut.generated.h"

/**
 * 
 */
UCLASS()
class ENTIREWORLD_API UEWAnimNotify_StartFadeOut : public UAnimNotify
{
	GENERATED_BODY()

public:

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animationm, const FAnimNotifyEventReference& EventReference) override;
};
