// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Feedback/BVAnimNotify_Footstep.h"

#include "EW/Hero/BVHero.h"
#include "EW/Forces/BVUnitBase.h"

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
