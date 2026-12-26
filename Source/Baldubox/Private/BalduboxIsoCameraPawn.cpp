#include "BalduboxIsoCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

ABalduboxIsoCameraPawn::ABalduboxIsoCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetProjectionMode(ECameraProjectionMode::Orthographic);
	Camera->bConstrainAspectRatio = false;

	// O cenario de debug nao tem luzes e o fundo e preto: a auto-exposicao estourava os materiais
	// emissivos (cidade texturizada). Exposicao fixa em EV100 = 0 na propria camera.
	Camera->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
	Camera->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	Camera->PostProcessSettings.AutoExposureMinBrightness = 0.f;
	Camera->PostProcessSettings.AutoExposureMaxBrightness = 0.f;
}

void ABalduboxIsoCameraPawn::BeginPlay()
{
	Super::BeginPlay();

	CurrentOrthoWidth = DefaultOrthoWidth;
	TargetOrthoWidth = DefaultOrthoWidth;
	Camera->SetOrthoWidth(CurrentOrthoWidth);

	if (!FollowTarget.IsValid())
	{
		FollowTarget = UGameplayStatics::GetPlayerPawn(this, 0);
	}
	UpdateCameraTransform();
}

void ABalduboxIsoCameraPawn::SetFollowTarget(AActor* Target)
{
	FollowTarget = Target;
	UpdateCameraTransform();
}

void ABalduboxIsoCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PC = GetWorld() != nullptr ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (PC != nullptr)
	{
		if (PC->WasInputKeyJustPressed(EKeys::Q))
		{
			YawDegrees -= YawStepDegrees;
		}
		if (PC->WasInputKeyJustPressed(EKeys::E))
		{
			YawDegrees += YawStepDegrees;
		}

		const float Wheel = PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
		if (!FMath::IsNearlyZero(Wheel))
		{
			TargetOrthoWidth = FMath::Clamp(TargetOrthoWidth - Wheel * ZoomStep, MinOrthoWidth, MaxOrthoWidth);
		}
	}

	if (!FollowTarget.IsValid())
	{
		FollowTarget = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	CurrentOrthoWidth = FMath::FInterpTo(CurrentOrthoWidth, TargetOrthoWidth, DeltaSeconds, 10.f);
	Camera->SetOrthoWidth(CurrentOrthoWidth);
	UpdateCameraTransform();
}

void ABalduboxIsoCameraPawn::UpdateCameraTransform()
{
	const FVector Focus = FollowTarget.IsValid() ? FollowTarget->GetActorLocation() : FVector::ZeroVector;
	const FRotator Rotation(PitchDegrees, YawDegrees, 0.f);
	const FVector Forward = Rotation.Vector();
	SetActorLocationAndRotation(Focus - Forward * CameraDistanceUu, Rotation);
}
