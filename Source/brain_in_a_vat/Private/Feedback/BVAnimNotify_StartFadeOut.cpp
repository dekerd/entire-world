// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Feedback/BVAnimNotify_StartFadeOut.h"
#include "EW/Forces/BVUnitBase.h"

void UBVAnimNotify_StartFadeOut::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp) return;

	if (ABVUnitBase* Autobot = Cast<ABVUnitBase>(MeshComp->GetOwner()))
	{
		Autobot->StartFadeOut();
	}
}
