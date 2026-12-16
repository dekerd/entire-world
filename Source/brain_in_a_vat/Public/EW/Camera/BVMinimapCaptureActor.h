#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BVMinimapCaptureActor.generated.h"

class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

UCLASS()
class BRAIN_IN_A_VAT_API ABVMinimapCaptureActor : public AActor
{
	GENERATED_BODY()

public:
	ABVMinimapCaptureActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Minimap Capture")
	void CaptureMinimap();

	UFUNCTION(BlueprintPure, Category = "Minimap Capture")
	UTextureRenderTarget2D* GetRenderTarget() const { return MinimapRenderTarget; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneCaptureComponent2D> SceneCaptureComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture")
	bool bUsePlayerControllerFogSettings = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture")
	FVector2D MapCenter = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture", meta=(ClampMin="1.0"))
	float MapSize = 10000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture", meta=(ClampMin="100.0"))
	float CaptureHeight = 20000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture")
	TObjectPtr<UTextureRenderTarget2D> MinimapRenderTarget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture")
	bool bCreateTransientRenderTargetIfMissing = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture", meta=(ClampMin="128", ClampMax="4096"))
	int32 TransientRenderTargetSize = 1024;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture")
	bool bCaptureOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture")
	bool bCaptureOnConstructionInEditor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture|Hidden Actors")
	bool bHideStaticMeshActors = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture|Hidden Actors")
	bool bHideInstancedFoliage = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap Capture")
	TArray<TSubclassOf<AActor>> HiddenActorClasses;

protected:
	void UpdateCaptureSettings();
	void RefreshHiddenActors();
	void EnsureRenderTarget();
	FVector2D GetResolvedMapCenter() const;
	float GetResolvedMapSize() const;
};
