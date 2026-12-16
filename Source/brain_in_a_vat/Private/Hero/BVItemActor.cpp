// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Hero/BVItemActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "EW/Hero/BVHero.h"
#include "EW/Hero/BVItemData.h"
#include "EW/Contracts/BVCollision.h"

// Sets default values
ABVItemActor::ABVItemActor()
{

	PrimaryActorTick.bCanEverTick = true;

	// Sphere Component
	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
	RootComponent = SphereComponent;
	SphereComponent->InitSphereRadius(100.f);
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SphereComponent->SetGenerateOverlapEvents(true);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionObjectType(ECC_Item);
	SphereComponent->SetCanEverAffectNavigation(false);
	
	SphereComponent->SetCollisionResponseToChannel(ECC_MouseHover, ECR_Block);
	SphereComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	SphereComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	SphereComponent->SetCollisionResponseToChannel(ECC_Player, ECR_Overlap);
	SphereComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	
	// Mesh
	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(RootComponent);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// 아이템 메시는 월드 데칼(City 빌드 반경 등)을 받지 않음. 지면에만 깔리게.
	MeshComponent->SetReceivesDecals(false);

	// Auto-Rotation Component
	RotatingComponent = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("RotatingMovementComponent"));
	RotatingComponent->RotationRate = FRotator(0.f, RotationRate, 0.f);
	
}

// Called when the game starts or when spawned
void ABVItemActor::BeginPlay()
{
	Super::BeginPlay();

	ApplyItemData();
	InitialRelativeLocation = MeshComponent->GetRelativeLocation();
	// AddUniqueDynamic: BeginPlay가 어떤 이유로 중복 호출되어도 같은 핸들러가 두 번 등록되지 않도록 가드.
	// 일반 AddDynamic은 SparseDynamicDelegate에서 중복 등록 시 ensure를 발생시킨다.
	SphereComponent->OnComponentBeginOverlap.AddUniqueDynamic(this, &ABVItemActor::OnOverlapBegin);
}

void ABVItemActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyItemData();
}

void ABVItemActor::SetItemData(UBVItemData* NewItemData)
{
	ItemData = NewItemData;
	ApplyItemData();
}

void ABVItemActor::ApplyItemData()
{
	if (!ItemData)
	{
		return;
	}

	BobbingAmplitude = ItemData->BobbingAmplitude;
	BobbingFrequency = ItemData->BobbingFrequency;
	RotationRate = ItemData->RotationRate;
	DropPopHeight = ItemData->DropPopHeight;
	DropPopDuration = ItemData->DropPopDuration;
	DropScatterRadius = ItemData->DropScatterRadius;
	DropPickupDelay = ItemData->DropPickupDelay;

	if (RotatingComponent)
	{
		RotatingComponent->RotationRate = FRotator(0.f, RotationRate, 0.f);
	}

	if (MeshComponent)
	{
		if (ItemData->PickupMesh)
		{
			MeshComponent->SetStaticMesh(ItemData->PickupMesh);
		}

		MeshComponent->SetRelativeLocation(ItemData->PickupMeshRelativeLocation);
		MeshComponent->SetRelativeRotation(ItemData->PickupMeshRelativeRotation);
		MeshComponent->SetRelativeScale3D(ItemData->PickupMeshScale);
		InitialRelativeLocation = MeshComponent->GetRelativeLocation();
	}

	if (SphereComponent)
	{
		float NewRadius = ItemData->PickupCollisionRadiusOverride;
		if (NewRadius <= 0.f && ItemData->PickupMesh)
		{
			const FBox MeshBounds = ItemData->PickupMesh->GetBoundingBox();
			const FVector Extent = MeshBounds.GetExtent() * ItemData->PickupMeshScale.GetAbs();
			NewRadius = Extent.GetMax() + ItemData->PickupCollisionPadding;
		}

		if (NewRadius > 0.f)
		{
			SphereComponent->SetSphereRadius(NewRadius);
		}
	}
}

void ABVItemActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DropPickupDelayRemaining > 0.f)
	{
		DropPickupDelayRemaining = FMath::Max(0.f, DropPickupDelayRemaining - DeltaTime);
	}

	if (bIsDropPopping)
	{
		DropPopElapsed += DeltaTime;
		const float Alpha = FMath::Clamp(DropPopElapsed / FMath::Max(DropPopDuration, KINDA_SMALL_NUMBER), 0.f, 1.f);

		FVector NewActorLocation = FMath::Lerp(DropPopStartLocation, DropPopEndLocation, Alpha);
		NewActorLocation.Z += FMath::Sin(Alpha * PI) * DropPopHeight;
		SetActorLocation(NewActorLocation);

		if (Alpha >= 1.f)
		{
			bIsDropPopping = false;
			SetActorLocation(DropPopEndLocation);
		}
	}

	RunningTime += DeltaTime;
	float DeltaZ = FMath::Sin(RunningTime * BobbingFrequency) * BobbingAmplitude;

	FVector NewLocation = InitialRelativeLocation;
	NewLocation.Z += DeltaZ;

	MeshComponent->SetRelativeLocation(NewLocation);
}

void ABVItemActor::PlayDropPop(const FVector& DropOrigin, float ScatterRadiusOverride)
{
	const float ScatterRadius = ScatterRadiusOverride >= 0.f ? ScatterRadiusOverride : DropScatterRadius;
	const FVector2D RandomCircle = FMath::RandPointInCircle(ScatterRadius);

	DropPopStartLocation = DropOrigin + FVector(0.f, 0.f, 25.f);
	DropPopEndLocation = DropOrigin + FVector(RandomCircle.X, RandomCircle.Y, 25.f);
	DropPopElapsed = 0.f;
	bIsDropPopping = true;
	DropPickupDelayRemaining = DropPickupDelay;

	SetActorLocation(DropPopStartLocation);

	if (MeshComponent)
	{
		InitialRelativeLocation = MeshComponent->GetRelativeLocation();
	}
}

void ABVItemActor::SetHovered_Implementation(bool bInHovered)
{
	bIsHovered = bInHovered;
	ApplySelectionVisual();
}

void ABVItemActor::SetSelected_Implementation(bool bInSelected)
{
	bIsSelected = bInSelected;
	ApplySelectionVisual();
}

void ABVItemActor::ApplySelectionVisual()
{
	if (MeshComponent)
	{
		const bool bShouldHighlight = bIsSelected || bIsHovered;
		MeshComponent->SetRenderCustomDepth(bShouldHighlight);
		MeshComponent->SetCustomDepthStencilValue(bShouldHighlight ? 1 : 0);
	}
}

void ABVItemActor::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                  UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ABVHero* Player = Cast<ABVHero>(OtherActor))
	{
		if (DropPickupDelayRemaining > 0.f)
		{
			return;
		}

		Player->AddItemToInventory(ItemData);
		Destroy();
	}
}
