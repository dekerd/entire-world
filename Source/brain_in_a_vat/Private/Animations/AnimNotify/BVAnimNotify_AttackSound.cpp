// Fill out your copyright notice in the Description page of Project Settings.


#include "BVAnimNotify_AttackSound.h"

#include "Characters/BVUnitBase.h"


void UBVAnimNotify_AttackSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                       const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp) return;

	if (ABVUnitBase* Autobot = Cast<ABVUnitBase>(MeshComp->GetOwner()))
	{
		Autobot->PlayAttackSound();
	}
}
