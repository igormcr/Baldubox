#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RulesCore/Surfaces.h"
#include "BalduboxGameMode.generated.h"

class ABalduboxGridMapActor;
class ABalduboxGridCharacter;
class ABalduboxIsoCameraPawn;

/**
 * GameMode de debug das semanas 3-4 do M0: monta a arena (GridMap), o personagem
 * no spawn do Guerreiro e a camera isometrica, sem depender de um mapa salvo.
 */
UCLASS()
class BALDUBOX_API ABalduboxGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABalduboxGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * GRID-11/GRID-14 — camada dinamica de superficies do encontro (tipo + duracao).
	 * O estado pertence ao encontro (GameMode), nao ao mapa; o mapa so fornece as superficies iniciais.
	 */
	rulescore::FSurfaceLayer& GetSurfaceLayer() { return SurfaceLayer; }
	const rulescore::FSurfaceLayer& GetSurfaceLayer() const { return SurfaceLayer; }
	void ResetSurfaceLayerFromGrid();

private:
	void EnsureArenaSetup();

	bool bArenaReady = false;
	bool bSurfacesInitialized = false;
	rulescore::FSurfaceLayer SurfaceLayer;
	TWeakObjectPtr<ABalduboxGridMapActor> GridActor;
	TWeakObjectPtr<ABalduboxGridCharacter> Character;
	TWeakObjectPtr<ABalduboxIsoCameraPawn> IsoCamera;
};
