#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "BalduboxIsoCameraPawn.generated.h"

class UCameraComponent;

/** Camera isometrica ortografica de debug: segue o personagem, Q/E rodam 45 graus, roda do mouse da zoom. */
UCLASS()
class BALDUBOX_API ABalduboxIsoCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ABalduboxIsoCameraPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void SetFollowTarget(AActor* Target);

	UPROPERTY(VisibleAnywhere, Category = "Baldubox|Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Camera")
	float DefaultOrthoWidth = 4400.f;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Camera")
	float MinOrthoWidth = 1800.f;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Camera")
	float MaxOrthoWidth = 7000.f;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Camera")
	float ZoomStep = 320.f;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Camera")
	float PitchDegrees = -45.f;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Camera")
	float YawDegrees = 45.f;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Camera")
	float YawStepDegrees = 45.f;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Camera")
	float CameraDistanceUu = 3200.f;

private:
	void UpdateCameraTransform();

	TWeakObjectPtr<AActor> FollowTarget;
	float CurrentOrthoWidth = 4400.f;
	float TargetOrthoWidth = 4400.f;
};
