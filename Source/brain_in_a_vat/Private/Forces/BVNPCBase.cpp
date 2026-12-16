// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Forces/BVNPCBase.h"
#include "EW/Contracts/BVPlayerPorts.h"
#include "Kismet/GameplayStatics.h"


// Sets default values
ABVNPCBase::ABVNPCBase()
{
	PrimaryActorTick.bCanEverTick = false;

	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	
}

// EW: DP-NPC
void ABVNPCBase::Interact(class ABVHero* Interactor)
{
	PlayInteractionSound();

	if (IBVMenuActions* BVPC = Cast<IBVMenuActions>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
	{
		BVPC->OpenShopUI(this);
	}
}

// Called when the game starts or when spawned
void ABVNPCBase::BeginPlay()
{
	Super::BeginPlay();
	
}


