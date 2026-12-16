#include "EW/City/BVCityBase.h"
#include "AbilitySystemComponent.h"
#include "EW/Orders/BVPlayerController.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Components/WidgetComponent.h"
#include "EW/City/BVCityData.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "EW/Overhead/BVCityCaptureWidget.h"

namespace
{
	// 단어 마지막 문자의 받침 여부로 목적격 조사(을/를)를 결정.
	// - 한글 음절: (유니코드 - 0xAC00) % 28 이 0이 아니면 받침 있음 → "을"
	// - 영문자: 자음으로 끝나면 "을", 모음으로 끝나면 "를" (단순 휴리스틱)
	// - 그 외(숫자/기호): 안전하게 "을" 폴백
	static FString GetObjectParticle(const FString& Word)
	{
		if (Word.IsEmpty()) return TEXT("을");

		const TCHAR Last = Word[Word.Len() - 1];

		// 한글 완성형 범위: AC00 ~ D7A3
		if (Last >= 0xAC00 && Last <= 0xD7A3)
		{
			const int32 Jongseong = (Last - 0xAC00) % 28;
			return (Jongseong > 0) ? TEXT("을") : TEXT("를");
		}

		// 영문 간단 판정.
		const TCHAR Lower = FChar::ToLower(Last);
		if (Lower >= TEXT('a') && Lower <= TEXT('z'))
		{
			const bool bIsVowel = (Lower == TEXT('a') || Lower == TEXT('e') || Lower == TEXT('i')
				|| Lower == TEXT('o') || Lower == TEXT('u'));
			return bIsVowel ? TEXT("를") : TEXT("을");
		}

		return TEXT("을");
	}
}

ABVCityBase::ABVCityBase()
{
	// 거점은 메인 기지가 아니라 점령 가능 구조물 → "Base Under Attack" 어나운스 비활성.
	// 점령 직후 잔여 적 투사체가 맞더라도 오인성 경고 음성이 재생되지 않게 함.
	bPlayBaseUnderAttackAnnouncer = false;

	// 바닥 VFX 컴포넌트 — 루트에 attached, 액터 원점(=메시 바닥 중앙)에서 재생.
	// 영문 간단 판정.
	BottomVFXComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("BottomVFX"));
	BottomVFXComponent->SetupAttachment(RootComponent);
	BottomVFXComponent->SetRelativeLocation(FVector::ZeroVector); // 메시 바닥 중앙 = (0,0,0)
	BottomVFXComponent->SetRelativeScale3D(FVector(1.f));
	BottomVFXComponent->SetAutoActivate(false); // 팀이 정해지기 전엔 재생 안 함

	// 빌드 반경 데칼 — 평소엔 숨김. 빌드 모드 진입 시 SetBuildRadiusVisualVisible(true)로 토글.
	// DecalSize는 BeginPlay에서 DA의 BuildRadius를 읽고 (BuildRadius, BuildRadius, ThinDepth)로 세팅.
	// -90 pitch = 데칼이 아래(지면) 방향으로 투사.
	BuildRadiusDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("BuildRadiusDecal"));
	BuildRadiusDecal->SetupAttachment(RootComponent);
	// 부모(도시 액터)의 Scale3D를 무시한다. 도시 메시를 키우기 위해 액터 Scale을 수정해도
	// 빌드 반경은 DA의 BuildRadius(월드 cm)로만 결정되도록 absolute scale 사용.
	// Location/Rotation은 정상 상속되어 도시 위치/yaw는 그대로 따라간다.
	BuildRadiusDecal->SetUsingAbsoluteScale(true);
	BuildRadiusDecal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	BuildRadiusDecal->SetRelativeLocation(FVector::ZeroVector);
	BuildRadiusDecal->DecalSize = FVector(64.f, 1500.f, 1500.f); // BeginPlay에서 덮어씀
	BuildRadiusDecal->SetVisibility(false);
	BuildRadiusDecal->SetHiddenInGame(true);
}

const UBVCityData* ABVCityBase::GetCityData() const
{
	return Cast<UBVCityData>(BuildingData);
}

void ABVCityBase::BeginPlay()
{
	// City 전용 세팅을 DA에서 먼저 로드.
	if (const UBVCityData* CityData = GetCityData())
	{
		PostCaptureInvulnSeconds = CityData->PostCaptureInvulnSeconds;

		// 팀별 emission 색 DA에서 읽기 (DA 없으면 클래스 기본값 유지).
		PlayerEmissionColor  = CityData->PlayerEmissionColor;
		EnemyEmissionColor   = CityData->EnemyEmissionColor;
		NeutralEmissionColor = CityData->NeutralEmissionColor;

		// 바닥 VFX 에셋/스케일/오프셋/지속시간/재생속도 DA에서 읽기.
		PlayerCaptureBottomVFX = CityData->PlayerCaptureBottomVFX;
		EnemyCaptureBottomVFX  = CityData->EnemyCaptureBottomVFX;
		BottomVFXScale         = CityData->BottomVFXScale;
		BottomVFXOffset        = CityData->BottomVFXOffset;
		BottomVFXDuration      = CityData->BottomVFXDuration;
		BottomVFXPlayRate      = CityData->BottomVFXPlayRate;

		// Build settings.
		BuildRadius         = CityData->BuildRadius;
		BuildableBuildings  = CityData->BuildableBuildings;

		// 빌드 반경 데칼: 사이즈는 DA의 BuildRadius로 (X=Y=반경; -90 pitch 회전 기준 X가 깊이),
		// 팀별 emission 색 DA에서 읽기 (DA 없으면 클래스 기본값 유지).
		// -90 pitch 후의 데칼 박스 표기: X=투사 깊이, Y/Z=가로/세로 반경.
		if (BuildRadiusDecal)
		{
			constexpr float DecalProjectionDepth = 256.f; // 지면 굴곡 흡수용 여유 깊이.

			// 월드 스케일을 강제로 (1,1,1)로 박는다. SetUsingAbsoluteScale 방식은 BP의
			// RelativeScale3D가 (10,10,10)으로 저장돼 있으면 여전히 월드 10x가 나와서 실패.
			// SetWorldScale3D는 parent world scale을 역산해서 RelativeScale3D를 조정하므로
			// BP override와 무관하게 월드 기준 스케일이 확정된다.
			BuildRadiusDecal->SetWorldScale3D(FVector(1.f));

			// DecalSize.Y/Z는 박스의 half-extent (cm). 박스 full 한 변 = 2*BuildRadius.
			// ConstantBiasScale로 [-1,1] 변환한 Length=1 원은 박스 절반 = BuildRadius까지 덮인다.
			BuildRadiusDecal->DecalSize = FVector(DecalProjectionDepth, BuildRadius, BuildRadius);
			BuildRadiusDecal->MarkRenderStateDirty(); // DecalSize 변경 강제 반영.

			if (!CityData->BuildRadiusDecalMaterial.IsNull())
			{
				if (UMaterialInterface* DecalMat = CityData->BuildRadiusDecalMaterial.LoadSynchronous())
				{
					BuildRadiusMID = UMaterialInstanceDynamic::Create(DecalMat, this);
					if (BuildRadiusMID)
					{
						BuildRadiusDecal->SetDecalMaterial(BuildRadiusMID);
					}
				}
			}
		}
	}

	// DecalSize.Y/Z는 박스의 half-extent (cm). 박스 full 한 변 = 2*BuildRadius.
	if (BuildingData)
	{
		CaptureDamageTotal = FMath::Max(1.f, BuildingData->MaxHealth);
	}

	// 거점의 초기 팀은 BuildingData(Team 카테고리)의 TeamType을 그대로 사용.
	// 점령 저항력 = 체력. MaxHealth는 UBVBuildingData(Super DA) 쪽 필드.
	if (BuildingData)
	{
		TeamType = BuildingData->TeamType;
	}

	// Super::BeginPlay()가 InitDynamicMaterials()와 초기 SetIsProducing()을 이미 처리함.
	// (TeamType을 위에서 먼저 세팅했으니 Super 안에서 팀 기반 초기화도 일관됨.)
	Super::BeginPlay();

	// 초기 점령 진행도: 팀에 따라 설정 (중립이면 0, 이미 특정 팀이면 풀 점령 상태로).
	CaptureProgress =
		(TeamType == EBVTeam::Player) ? +1.f :
		(TeamType == EBVTeam::Enemy)  ? -1.f : 0.f;

	// 초기 emission 색도 팀에 맞춰 적용.
	UpdateEmissionColorForCurrentTeam();

	// 초기 바닥 VFX도 팀에 맞춰 적용.
	UpdateBottomVFXForCurrentTeam();

	// 거점 전용 캡처 위젯이 오버헤드에 붙어 있으면 바인딩.
	// (DA의 OverheadWidgetClass를 UBVCityCaptureWidget 계열로 지정했을 경우)
	if (OverheadWidgetComponent)
	{
		if (UUserWidget* UserWidget = OverheadWidgetComponent->GetUserWidgetObject())
		{
			if (UBVCityCaptureWidget* CaptureWidget = Cast<UBVCityCaptureWidget>(UserWidget))
			{
				CaptureWidget->InitWithCity(this);
			}
		}
	}

	// InitWithCity가 초기 진행도를 받아 게이지에 반영. 일반 구독자도 있으면 알림.
	OnCaptureProgressChanged.Broadcast(CaptureProgress);

	// 팀 상태 기준으로 스폰 타이머와 펄스를 최종 정리(Neutral이면 둘 다 off).
	ResetSpawnTimerForCurrentTeam();

	// 시작부터 발견된 도시(플레이어 본진 등)는 공지 없이 바로 발견 상태로.
	if (bStartDiscovered && !bDiscoveredByPlayer)
	{
		bDiscoveredByPlayer = true;
		OnCityDiscovered.Broadcast(this);
	}

}

void ABVCityBase::SetBuildRadiusVisualVisible(bool bVisible)
{
	if (!BuildRadiusDecal) return;

	// SetVisibility는 에디터 미리보기, SetHiddenInGame은 인게임 렌더링 게이트.
	// 시작부터 발견된 도시(플레이어 본진 등)는 공지 없이 바로 발견 상태로.
	BuildRadiusDecal->SetVisibility(bVisible);
	BuildRadiusDecal->SetHiddenInGame(!bVisible);
}

bool ABVCityBase::IsLocationWithinBuildRadius(const FVector& WorldLoc) const
{
	// 게리슨 RallyPoint 기본값 = 도시 액터 위치 (UI에서 옮기기 전까지 유닛은 도시 중앙으로 모임).
	const FVector CityLoc = GetActorLocation();
	const float DX = WorldLoc.X - CityLoc.X;
	const float DY = WorldLoc.Y - CityLoc.Y;
	const float DistSq = DX * DX + DY * DY;
	return DistSq <= (BuildRadius * BuildRadius);
}

void ABVCityBase::MarkDiscoveredByPlayer()
{
	if (bDiscoveredByPlayer) return;
	bDiscoveredByPlayer = true;

	BroadcastDiscoveryAnnouncement();
	OnCityDiscovered.Broadcast(this);
}

void ABVCityBase::BroadcastDiscoveryAnnouncement() const
{
	// BroadcastCaptureAnnouncement와 동일한 이름 폴백 규칙.
	FText CityName = BuildingName;
	if (CityName.IsEmpty() && BuildingData)
	{
		CityName = BuildingData->BuildingName;
	}
	if (CityName.IsEmpty())
	{
		CityName = FText::FromString(TEXT("거점"));
	}

	const FString Name = CityName.ToString();
	const FString Particle = GetObjectParticle(Name);
	const FString MessageStr = FString::Printf(TEXT("거점 [%s]%s 발견했습니다."), *Name, *Particle);

	if (ABVPlayerController* BVPC = Cast<ABVPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
	{
		BVPC->ShowCaptureAnnouncement(FText::FromString(MessageStr));
		BVPC->PlayCityDiscoveredSound();
	}
}

void ABVCityBase::UpdateEmissionColorForCurrentTeam()
{
	FLinearColor Target;
	switch (TeamType)
	{
	case EBVTeam::Player: Target = PlayerEmissionColor;  break;
	case EBVTeam::Enemy:  Target = EnemyEmissionColor;   break;
	default:              Target = NeutralEmissionColor; break;
	}

	SetEmissionColor(Target);
}

void ABVCityBase::UpdateBottomVFXForCurrentTeam()
{
	if (!BottomVFXComponent) return;

	// 이전 자동 정지 타이머는 반드시 클리어 (전환 중간에 옛 타이머가 새 VFX를 끄지 않도록).
	GetWorldTimerManager().ClearTimer(BottomVFXStopTimerHandle);

	// 에셋 없으면 즉시 비활성화 (잔여 파티클 포함).
	UNiagaraSystem* NewAsset = nullptr;
	switch (TeamType)
	{
	case EBVTeam::Player: NewAsset = PlayerCaptureBottomVFX; break;
	case EBVTeam::Enemy:  NewAsset = EnemyCaptureBottomVFX;  break;
	default:              NewAsset = nullptr;                break; // 에셋이 바뀐 경우에만 재설정 (같으면 재시작 방지).
	}

	if (!NewAsset)
	{
		// 에셋 없으면 즉시 비활성화 (잔여 파티클 포함).
		BottomVFXComponent->DeactivateImmediate();
		BottomVFXComponent->SetAsset(nullptr);
		return;
	}

	// 액터 원점 = 메시 바닥 중앙 (OnConstruction의 피벗 보정과 일치).
	// Niagara: 활성 중인 컴포넌트에 SetAsset 후 Activate(true)를 호출해도 새 에셋이
	// 깨끗이 시작되지 않는 경우가 있다 (이전 팀 VFX의 Duration이 아직 안 끝났을 때 등).
	// 스케일은 컴포넌트 transform이 아니라 Niagara User Parameter로 전달.
	if (BottomVFXComponent->GetAsset() != NewAsset)
	{
		BottomVFXComponent->DeactivateImmediate();
		BottomVFXComponent->SetAsset(NewAsset);
	}

	// 위치는 매번 덮어쓰기 (DA 값 변경 즉시 반영).
	// 재생 속도(시뮬레이션 타임 스케일). 1.0=원속, 2.0=2배 빠름, 0.5=절반.
	BottomVFXComponent->SetRelativeLocation(BottomVFXOffset);

	// true = 리셋해서 처음부터 재생
	// (Component scale은 내부 에미터 오프셋까지 같이 스케일해서 위치 이상으로 보임)
	// Duration > 0이면 해당 시간 후 자동 정지 (지속 재생 대신 원샷 느낌).
	BottomVFXComponent->SetVariableFloat(TEXT("Scale"), BottomVFXScale);

	// 스케일 관련 컴포넌트 transform은 항상 1로 고정 (위치 왜곡 방지).
	BottomVFXComponent->SetRelativeScale3D(FVector(1.f));

	// 재생 속도(시뮬레이션 타임 스케일). 1.0=원속, 2.0=2배 빠름, 0.5=절반.
	BottomVFXComponent->SetCustomTimeDilation(BottomVFXPlayRate > 0.f ? BottomVFXPlayRate : 1.f);

	BottomVFXComponent->Activate(true); // true = 리셋해서 처음부터 재생

	// Duration > 0이면 해당 시간 후 자동 정지 (지속 재생 대신 원샷 느낌).
	// DeactivateImmediate()로 기존 파티클 포함 즉시 중단
	// (Deactivate()는 새 스폰만 멈추고 루프/잔여 파티클은 계속 재생됨).
	if (BottomVFXDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			BottomVFXStopTimerHandle,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (BottomVFXComponent)
				{
					BottomVFXComponent->DeactivateImmediate();
				}
			}),
			BottomVFXDuration,
			false);
	}
}

void ABVCityBase::BroadcastCaptureAnnouncement(EBVTeam PrevTeam, EBVTeam NewTeam) const
{
	// 전환 종류별 문구 (플레이어 체감 기준의 카피).
	FText CityName = BuildingName;
	if (CityName.IsEmpty() && BuildingData)
	{
		CityName = BuildingData->BuildingName;
	}
	if (CityName.IsEmpty())
	{
		CityName = FText::FromString(TEXT("거점"));
	}

	// 전환 종류별 문구 (플레이어 체감 기준의 카피).
	FString MessageStr;
	const FString Name = CityName.ToString();
	const FString Particle = GetObjectParticle(Name); // 이름 끝음절 기준으로 "을" / "를" 선택.

	if (PrevTeam == EBVTeam::Neutral && NewTeam == EBVTeam::Player)
	{
		// 단어 마지막 문자의 받침 여부로 목적격 조사(을/를)를 결정.
		MessageStr = FString::Printf(TEXT("아군이 거점 [%s]%s 최초로 점령하였습니다."), *Name, *Particle);
	}
	else if (PrevTeam == EBVTeam::Neutral && NewTeam == EBVTeam::Enemy)
	{
		// 단어 마지막 문자의 받침 여부로 목적격 조사(을/를)를 결정.
		MessageStr = FString::Printf(TEXT("아군이 거점 [%s]%s 최초로 점령하였습니다."), *Name, *Particle);
	}
	else if (PrevTeam == EBVTeam::Enemy && NewTeam == EBVTeam::Player)
	{
		// 단어 마지막 문자의 받침 여부로 목적격 조사(을/를)를 결정.
		MessageStr = FString::Printf(TEXT("아군이 거점 [%s]%s 최초로 점령하였습니다."), *Name, *Particle);
	}
	else if (PrevTeam == EBVTeam::Player && NewTeam == EBVTeam::Enemy)
	{
		// 단어 마지막 문자의 받침 여부로 목적격 조사(을/를)를 결정.
		MessageStr = FString::Printf(TEXT("아군이 거점 [%s]%s 최초로 점령하였습니다."), *Name, *Particle);
	}
	else
	{
		return; // 그 외 전환은 메시지 없음
	}

	const FText MessageText = FText::FromString(MessageStr);

	if (ABVPlayerController* BVPC = Cast<ABVPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
	{
		BVPC->ShowCaptureAnnouncement(MessageText);
	}
}
