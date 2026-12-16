// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Forces/EWNPCBase.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "Kismet/GameplayStatics.h"


// Sets default values
AEWNPCBase::AEWNPCBase()
{
	PrimaryActorTick.bCanEverTick = false;

	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	
}

// EW: DP-NPC
void AEWNPCBase::Interact(class AEWHero* Interactor)
{
	PlayInteractionSound();

	if (IEWMenuActions* EWPC = Cast<IEWMenuActions>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
	{
		EWPC->OpenShopUI(this);
	}
}

// Called when the game starts or when spawned
void AEWNPCBase::BeginPlay()
{
	Super::BeginPlay();
	
}


