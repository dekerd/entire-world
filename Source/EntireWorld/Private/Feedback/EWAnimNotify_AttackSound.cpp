// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Feedback/EWAnimNotify_AttackSound.h"

#include "EW/Contracts/EWUnitInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"


void UEWAnimNotify_AttackSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                       const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp) return;

	if (IEWUnitAnimation* Autobot = Cast<IEWUnitAnimation>(MeshComp->GetOwner()))
	{
		Autobot->PlayAttackSound();
	}
}
