// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EW/City/BVBuildingBase.h"
#include "BVCityBase.generated.h"

class UBVCityData;
class ABVLane;
class ABVUnitBase;
class UNiagaraComponent;
class UNiagaraSystem;
class UDecalComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCaptureProgressChanged, float, NewProgress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCityDiscovered, ABVCityBase*, City);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCityTeamChanged, EBVTeam, PrevTeam, EBVTeam, NewTeam);

/**
 * ?먮졊 媛?ν븳 嫄곗젏(?꾩떆).
 * HP媛 0???섎㈃ ?뚭눼?섏? ?딄퀬, 留덉?留됱쑝濡??곕?吏瑜??낇엺 ??쇰줈 ?뚯쑀沅뚯씠 ?댁쟾?섍퀬 HP媛 ??쇰줈 ?뚮났?쒕떎.
 * Neutral ?곹깭?먯꽑 ?좊떅???ㅽ룿?섏? ?딅뒗??
 *
 * ?명똿? BuildingData ?щ’??UBVCityData(?먮뒗 ?곸냽??DA)瑜??좊떦?댁꽌 援ъ꽦.
 * UBVBuildingData??湲곕낯 ?꾨뱶(硫붿떆/?ㅽ꺈/SpawnUnit ?? + UBVCityData??city-specific ?꾨뱶 ?ъ슜.
 */
UCLASS()
class BRAIN_IN_A_VAT_API ABVCityBase : public ABVBuildingBase
{
	GENERATED_BODY()

public:
	ABVCityBase();

	// 점령이 발생한 직후 블루프린트 쪽 훅(이펙트, 사운드 등).
	UFUNCTION(BlueprintImplementableEvent, Category = "City")
	void OnCaptured(EBVTeam NewOwner);

	// 점령 진행도 변경 시 브로드캐스트. -1(Enemy 풀 점령) ~ 0(중립) ~ +1(Player 풀 점령).
	// 위젯 쪽에서 바인딩해 색/길이 갱신.
	UPROPERTY(BlueprintAssignable, Category = "City|Capture")
	FOnCaptureProgressChanged OnCaptureProgressChanged;

	// 점령 진행도 변경 시 브로드캐스트. -1(Enemy 풀 점령) ~ 0(중립) ~ +1(Player 풀 점령).
	// 위젯 쪽에서 바인딩해 색/길이 갱신.
	UPROPERTY(BlueprintAssignable, Category = "City|Capture")
	FOnCityTeamChanged OnCityTeamChanged;

	// ─── Discovery (안개 시야로 처음 발견됐는지) ──────────────
	// 처음 발견될 때만 공지/델리게이트 발사. true 이후엔 다시 false로 안 돌아감.
	UPROPERTY(BlueprintReadOnly, Category = "City|Discovery", meta = (HideInDetailPanel))
	bool bDiscoveredByPlayer = false;

	// 시작부터 발견된 상태로 둘 도시 (플레이어 본진 등). 공지는 안 띄움.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Discovery")
	bool bStartDiscovered = false;

	// 처음 발견될 때 1회 브로드캐스트. UI 패널의 "알려진 거점 리스트"가 바인딩.
	UPROPERTY(BlueprintAssignable, Category = "City|Discovery")
	FOnCityDiscovered OnCityDiscovered;

	// 한 번만 효과 발생(공지 + 델리게이트). 중복 호출은 no-op이라 호출 측에서 가드 불필요.
	void MarkDiscoveredByPlayer();

	// ─── Build / Garrison (DA 미러) ────────────────────────
	UPROPERTY(BlueprintReadOnly, Category = "City|Build", meta = (HideInDetailPanel))
	float BuildRadius = 1500.f;

	const TArray<TSubclassOf<ABVBuildingBase>>& GetBuildableBuildings() const { return BuildableBuildings; }
	bool CanCommission(FGenericTeamId Buyer, TSubclassOf<ABVBuildingBase> Building) const
	{
		return Buyer == GetGenericTeamId() && Building && BuildableBuildings.Contains(Building);
	}

private:
	UPROPERTY(BlueprintReadOnly, Category = "City|Build", meta = (AllowPrivateAccess = "true"))
	TArray<TSubclassOf<ABVBuildingBase>> BuildableBuildings;

public:

	// 빌드 모드 진입/종료 시 PlayerController가 호출. 반경 데칼만 토글.
	void SetBuildRadiusVisualVisible(bool bVisible);

	// 도시 중심에서 BuildRadius 안에 들어오는지 (XY 평면 기준).
	UFUNCTION(BlueprintPure, Category = "City|Build")
	bool IsLocationWithinBuildRadius(const FVector& WorldLoc) const;

	// 현재 점령 진행도. -1=Enemy, 0=중립, +1=Player.
	UFUNCTION(BlueprintPure, Category = "City|Capture")
	float GetCaptureProgress() const { return CaptureProgress; }

	// 팀 소유에 따라 머티리얼의 EmissionColor 벡터 파라미터를 바꿀 색.
	// HDR 허용 (예: FLinearColor(0.f, 0.3f, 2.f)로 bloom 강조).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Emission")
	FLinearColor PlayerEmissionColor = FLinearColor(0.1f, 0.4f, 2.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Emission")
	FLinearColor EnemyEmissionColor = FLinearColor(2.f, 0.2f, 0.2f, 1.f);

	// HDR 허용 (예: FLinearColor(0.f, 0.3f, 2.f)로 bloom 강조).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Emission")
	FLinearColor NeutralEmissionColor = FLinearColor(0.f, 0.f, 0.f, 1.f);

	// 점령자가 Player일 때 스폰 유닛이 따라갈 레인 (보통 Enemy 베이스로 향함).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Spawn Unit")
	TObjectPtr<ABVLane> PlayerTeamLane;

	// 점령자가 Player일 때 스폰 유닛이 따라갈 레인 (보통 Enemy 베이스로 향함).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Spawn Unit")
	TObjectPtr<ABVLane> EnemyTeamLane;

	// ─── Bottom VFX (런타임 캐시, DA에서 로드) ───
	// 바닥에 붙어 재생되는 Niagara 컴포넌트. Asset과 Scale은 DA에서 제공.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City|VFX")
	TObjectPtr<UNiagaraComponent> BottomVFXComponent;

	UPROPERTY(BlueprintReadOnly, Category = "City|VFX", meta = (HideInDetailPanel))
	TObjectPtr<UNiagaraSystem> PlayerCaptureBottomVFX;

	UPROPERTY(BlueprintReadOnly, Category = "City|VFX", meta = (HideInDetailPanel))
	TObjectPtr<UNiagaraSystem> EnemyCaptureBottomVFX;

	UPROPERTY(BlueprintReadOnly, Category = "City|VFX", meta = (HideInDetailPanel))
	float BottomVFXScale = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "City|VFX", meta = (HideInDetailPanel))
	FVector BottomVFXOffset = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "City|VFX", meta = (HideInDetailPanel))
	float BottomVFXDuration = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "City|VFX", meta = (HideInDetailPanel))
	float BottomVFXPlayRate = 1.f;

	// VFX 자동 정지용 타이머 핸들.
	FTimerHandle BottomVFXStopTimerHandle;

	// ??? Build Radius Visual ??????????????????????????????????
	// 빌드 모드 진입 시 도시 바닥에 표시되는 반경 데칼. 평소엔 숨김.
	// 사이즈는 BuildRadius * 2 (지름) 로 BeginPlay에서 한 번 세팅.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City|Build")
	TObjectPtr<UDecalComponent> BuildRadiusDecal;

	// BuildRadiusDecal에 입혀진 MID. 머티리얼 파라미터 조정용 캐시 (현재는 단순 토글만).
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BuildRadiusMID;

protected:
	virtual void BeginPlay() override;

	// 파괴 대신 풀피 복구만 수행. 점령은 CaptureProgress가 담당.
	virtual void HandleHealthDepleted() override;

	// 데미지 수신 시 점령 진행도에 반영.
	virtual void HandleDamageReceived(const AActor* Attacker, float DamageAmount) override;

	// 가해자 팀과 데미지량을 받아 진행도를 갱신하고, 풀 점령(±1) 도달 시 팀 전환.
	void ApplyCaptureDelta(EBVTeam AttackerTeam, float DamageAmount);

	// 현재 팀에 맞게 스폰 타이머를 재설정 (Neutral이면 정지).
	void ResetSpawnTimerForCurrentTeam();

	// 직접 Health 어트리뷰트를 MaxHealth 값으로 되돌린다.
	void RefillHealthToMax();

	// 현재 TeamType에 맞는 Emission 색을 머티리얼에 적용.
	void UpdateEmissionColorForCurrentTeam();

	// 현재 TeamType에 맞는 바닥 VFX(Niagara) 에셋/스케일을 컴포넌트에 반영.
	void UpdateBottomVFXForCurrentTeam();

	// 팀 전환 직후, 화면 중앙 점령 메시지를 PlayerController에 요청.
	// PrevTeam/NewTeam 조합으로 "점령/수복/탈환" 문구 자동 선택.
	void BroadcastCaptureAnnouncement(EBVTeam PrevTeam, EBVTeam NewTeam) const;

	// "거점 [name]을 발견했습니다." 공지를 PlayerController에 요청.
	void BroadcastDiscoveryAnnouncement() const;

	// City는 소유 팀에 맞는 레인을 주입해 유닛을 스폰한다.
	virtual void SpawnUnit() override;

	// BuildingData에 UBVCityData가 할당돼 있으면 그 포인터를 반환. 아니면 nullptr.
	const UBVCityData* GetCityData() const;

	// DA에서 읽어온 런타임 상태. BeginPlay에서 세팅됨.
	// 거점의 초기 소유 팀은 BuildingData->TeamType을 그대로 사용한다 (별도 필드 없음).
	UPROPERTY(BlueprintReadOnly, Category = "City", meta = (HideInDetailPanel))
	float PostCaptureInvulnSeconds = 0.f;

	// 풀 점령까지 필요한 누적 데미지 (DA에서 오버라이드). 0 이하는 금지.
	UPROPERTY(BlueprintReadOnly, Category = "City|Capture", meta = (HideInDetailPanel))
	float CaptureDamageTotal = 100.f;

	// 풀 점령까지 필요한 누적 데미지 (DA에서 오버라이드). 0 이하는 금지.
	UPROPERTY(BlueprintReadOnly, Category = "City|Capture", meta = (HideInDetailPanel))
	float CaptureProgress = 0.f;
};
