// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Feedback/BVAnimNotify_StartFadeOut.h"
#include "EW/Contracts/BVUnitInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

void UBVAnimNotify_StartFadeOut::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp) return;

	if (IBVUnitAnimation* Autobot = Cast<IBVUnitAnimation>(MeshComp->GetOwner()))
	{
		Autobot->StartFadeOut();
	}
}
