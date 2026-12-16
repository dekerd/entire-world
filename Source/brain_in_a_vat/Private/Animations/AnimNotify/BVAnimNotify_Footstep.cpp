// Fill out your copyright notice in the Description page of Project Settings.


#include "Animations/AnimNotify/BVAnimNotify_Footstep.h"

#include "BVHero.h"
#include "Characters/BVUnitBase.h"

void UBVAnimNotify_Footstep::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{

	if (!MeshComp) return;

	if (ABVHero* MainPlayer = Cast<ABVHero>(MeshComp->GetOwner()))
	{
		MainPlayer->PlayFootstepSound();
	}
	else if (ABVUnitBase* Autobot = Cast<ABVUnitBase>(MeshComp->GetOwner()))
	{
		Autobot->PlayFootstepSound();
	}
}
