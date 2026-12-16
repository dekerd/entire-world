// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GenericTeamAgentInterface.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "EW/Combat/EWCombatAttributeSet.h"
#include "EW/Contracts/EWSelectableInterface.h"
#include "EW/Forces/EWUnitStats.h"
#include "EW/Contracts/EWTeam.h"
#include "EWCharacterBase.generated.h"

class UWidgetComponent;
class UEWHealthComponent;
class UDataTable;
class UEWStaticHoverRingComponent;
class UEWSelectionHighlightComponent;

UCLASS()
class ENTIREWORLD_API AEWCharacterBase : public ACharacter,
											public IGenericTeamAgentInterface,
											public IEWSelectableInterface
{
	GENERATED_BODY()

// Initialization
public:
	AEWCharacterBase();
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

// Team Setting
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Team")
	EEWTeam TeamType = EEWTeam::Neutral;
	
	public:
	EEWTeam GetTeam() const { return TeamType; }
	virtual FGenericTeamId GetGenericTeamId() const override { return FGenericTeamId((uint8)TeamType); }
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override { TeamType = (EEWTeam)NewTeamID.GetId(); }
	
// Name
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data")
	FText UnitName = FText::FromString(TEXT("Default Unit Name"));
protected:

// Mouse-hovering effect (지상 링으로 표시) — UEWStaticHoverRingComponent에 위임.
public:
	virtual bool IsSelectable_Implementation() const override;
	virtual void SetSelected_Implementation(bool bInSelected) override;
	virtual void SetHovered_Implementation(bool bInHovered) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI|Hover")
	TObjectPtr<UEWStaticHoverRingComponent> StaticHoverRingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI|Selection")
	TObjectPtr<UEWSelectionHighlightComponent> SelectionHighlightComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	bool bIsHovered = false;


// Sound Effects
public:
	void PlayInteractionSound();

protected:
	UPROPERTY(EditAnywhere, Category="Audio")
	TArray<TObjectPtr<class USoundBase>> InteractionSound;

	UPROPERTY(EditAnywhere, Category="Audio")
	float InteractionSoundVolume = 1.0f;

// Supply (보급) — 매 초 감소, 0 도달 시 Health가 대신 깎임.
// ASC(EWCombatAttributeSet::Supply/Health)가 없는 캐릭터(주로 Hero)는 타이머가 no-op으로 동작.
protected:
	// 매 초 감소시킬 보급량. 0 이하로 두면 보급 감쇠 완전 off.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Supply", meta = (ClampMin = "0.0"))
	float SupplyDecayPerSecond = 1.0f;

	// Supply가 0에 닿았을 때 매 초 Health에 적용할 데미지. 0 이하로 두면 아사 비활성.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Supply", meta = (ClampMin = "0.0"))
	float StarvationDamagePerSecond = 5.0f;

	FTimerHandle SupplyTickTimerHandle;

	// 1초마다 호출. ASC/CombatAttributeSet이 없으면 skip. 있으면 Supply 감소 후, 0이면 Health 감소.
	void HandleSupplyTick();
};
