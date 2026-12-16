// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Feedback/BVAnimNotify_AttackSound.h"

#include "EW/Contracts/BVUnitInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"


void UBVAnimNotify_AttackSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                       const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp) return;

	if (IBVUnitAnimation* Autobot = Cast<IBVUnitAnimation>(MeshComp->GetOwner()))
	{
		Autobot->PlayAttackSound();
	}
}
