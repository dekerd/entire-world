#include "EW/City/EWCityBase.h"
#include "AbilitySystemComponent.h"
#include "EW/Contracts/EWPlayerPorts.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Components/WidgetComponent.h"
#include "EW/Combat/EWCombatAttributeSet.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

void AEWCityBase::HandleHealthDepleted()
{
	// 새 점령 시스템(CaptureProgress tug-of-war)에선 HP=0은 점령과 무관.
	// 그냥 풀피로 복구해 파괴 로직을 돌지 않게 함.
	RefillHealthToMax();
	PreviousHealthRatio = 1.f;
}

void AEWCityBase::HandleDamageReceived(const AActor* Attacker, float DamageAmount)
{
	// Super가 RecordDamageFrom(Attacker)를 호출해 LastDamagerTeam 갱신.
	Super::HandleDamageReceived(Attacker, DamageAmount);

	if (DamageAmount <= 0.f) return;

	ApplyCaptureDelta(LastDamagerTeam, DamageAmount);
}

// EW: DP-CAPTURE
void AEWCityBase::ApplyCaptureDelta(EEWTeam AttackerTeam, float DamageAmount)
{
	if (CaptureDamageTotal <= 0.f) return;

	// 그냥 풀피로 복구해 파괴 로직을 돌지 않게 함.
	float Delta = DamageAmount / CaptureDamageTotal;
	if (AttackerTeam == EEWTeam::Player)
	{
		// +방향 (초록)
	}
	else if (AttackerTeam == EEWTeam::Enemy)
	{
		Delta = -Delta;
	}
	else
	{
		return;
	}

	const float OldProgress = CaptureProgress;
	CaptureProgress = FMath::Clamp(CaptureProgress + Delta, -1.f, 1.f);

	// 팀 전환 판정. 현재 소유 상태에 따라 임계치가 다름:
	// 가해자 팀에 따라 진행도 방향 결정. 그 외 팀(None/Neutral)은 점령 영향 없음.
	//  - Player 소유 (progress > 0): Enemy 공격으로 progress가 0 이하로 떨어지면 즉시 Enemy 점령
	//  - Enemy  소유 (progress < 0): Player 공격으로 progress가 0 이상으로 올라오면 즉시 Player 점령
	// 즉, 재점령은 "한 번의 HP 총량 소진"만으로 이뤄짐.
	EEWTeam NewOwner = TeamType;

	switch (TeamType)
	{
	case EEWTeam::Neutral:
		if      (CaptureProgress >=  1.f - KINDA_SMALL_NUMBER) NewOwner = EEWTeam::Player;
		else if (CaptureProgress <= -1.f + KINDA_SMALL_NUMBER) NewOwner = EEWTeam::Enemy;
		break;

	case EEWTeam::Player:
		// Enemy가 공격해서 progress를 0 이하로 끌어내리면 Enemy로 바로 전환.
		if (CaptureProgress <= KINDA_SMALL_NUMBER) NewOwner = EEWTeam::Enemy;
		break;

	case EEWTeam::Enemy:
		//  - Neutral: 진행도가 ±1에 도달해야 해당 팀으로 최초 점령
		if (CaptureProgress >= -KINDA_SMALL_NUMBER) NewOwner = EEWTeam::Player;
		break;

	default:
		break;
	}

	const bool bTeamChanged = (NewOwner != TeamType);
	const EEWTeam PrevTeam = TeamType;

	if (bTeamChanged)
	{
		TeamType = NewOwner;

		// 새 소유 팀의 "완전 점령" 상태로 progress를 고정.
		// 초기 점령 진행도: 팀에 따라 설정 (중립이면 0, 이미 특정 팀이면 풀 점령 상태로).
		CaptureProgress =
			(NewOwner == EEWTeam::Player) ? +1.f :
			(NewOwner == EEWTeam::Enemy)  ? -1.f : 0.f;

		// 그냥 풀피로 복구해 파괴 로직을 돌지 않게 함.
		RefillHealthToMax();
		PreviousHealthRatio = 1.f;

		ResetSpawnTimerForCurrentTeam();

		// 초기 emission 색도 팀에 맞춰 적용.
		UpdateEmissionColorForCurrentTeam();
		UpdateBottomVFXForCurrentTeam();

		// 화면 중앙 점령 메시지.
		BroadcastCaptureAnnouncement(PrevTeam, NewOwner);

		// 새 소유 팀의 "완전 점령" 상태로 progress를 고정.
		if (IEWWorldEvents* EWPC = Cast<IEWWorldEvents>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
		{
			EWPC->NotifyCityOwnershipChanged(this, PrevTeam, NewOwner);
		}

		// 풀피 복구(시각적 리셋 + 혹시 HP가 낮았던 경우 대비).
		OnCityTeamChanged.Broadcast(PrevTeam, NewOwner);

		OnCaptured(NewOwner);
	}

	// 점령 팀에 맞게 emission 색 + 바닥 VFX 전환.
	// 값이 달라졌으면 위젯(UEWCityDetailWidget 등)에게 알림.
	// 팀 전환 시엔 OwnerText 등이 새 TeamType을 읽도록 반드시 재방송 필요.
	if (bTeamChanged || !FMath::IsNearlyEqual(OldProgress, CaptureProgress))
	{
		OnCaptureProgressChanged.Broadcast(CaptureProgress);
	}
}

void AEWCityBase::RefillHealthToMax()
{
	if (!ASC || !CombatAttributes) return;

	const float MaxHP = CombatAttributes->GetMaxHealth();
	if (MaxHP <= 0.f) return;

	ASC->SetNumericAttributeBase(UEWCombatAttributeSet::GetHealthAttribute(), MaxHP);
}
