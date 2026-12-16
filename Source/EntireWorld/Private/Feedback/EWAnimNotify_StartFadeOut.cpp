// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Feedback/EWAnimNotify_StartFadeOut.h"
#include "EW/Contracts/EWUnitInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

void UEWAnimNotify_StartFadeOut::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp) return;

	if (IEWUnitAnimation* Autobot = Cast<IEWUnitAnimation>(MeshComp->GetOwner()))
	{
		Autobot->StartFadeOut();
	}
}
