#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RulesCore/ActionEconomy.h"
#include "RulesCore/Grid.h"
#include "RulesCore/Movement.h"
#include "BalduboxGridCharacter.generated.h"

class ABalduboxGridMapActor;
class APlayerController;
class UAnimSequence;
class UMaterialInstanceDynamic;
class USkeletalMeshComponent;

namespace rulescore { class FSurfaceLayer; }

/**
 * Personagem de debug do M0: anda por tiles usando GridMap/FindPath e FActionEconomy do RulesCore.
 * A parte UE so interpola a posicao, le input e desenha preview/LoS/cobertura com DrawDebug*.
 */
UCLASS()
class BALDUBOX_API ABalduboxGridCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABalduboxGridCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Liga/desliga o estado de combate: so em combate o movimento gasta a economia de acoes e mostra o alcance. */
	UFUNCTION(BlueprintCallable, Category = "Baldubox|Combat")
	void SetInCombat(bool bActive);
	bool IsInCombat() const { return bInCombat; }

	const rulescore::FGridCoord& GetGridCoord() const { return GridCoord; }
	void PlaceAtGridCoord(const rulescore::FGridCoord& Coord);
	bool MoveToTile(const rulescore::FGridCoord& Goal);
	std::int32_t GetMovementRemaining() const;
	void ResetMovement();

	/** Ficha do personagem (atributos/raca/equipamento); o deslocamento sai de FCharacterStats. */
	const rulescore::FCharacterStats& GetCharacterStats() const { return CharacterStats; }
	void SetCharacterStats(const rulescore::FCharacterStats& InStats);

	UPROPERTY(EditAnywhere, Category = "Baldubox|Movement", meta = (ClampMin = "10.0"))
	float MoveSpeedUuPerSecond = 750.f;

	/** Velocidade e animacao enquanto Shift estiver pressionado (mesmo custo de movimento no grid). */
	UPROPERTY(EditAnywhere, Category = "Baldubox|Movement", meta = (ClampMin = "10.0"))
	float RunSpeedUuPerSecond = 1150.f;

	/** Corpo do manequim (conteudo do plugin MoverExamples, pasta Content/Characters/Mannequins). */
	UPROPERTY(VisibleAnywhere, Category = "Baldubox|Visual")
	TObjectPtr<USkeletalMeshComponent> BodyMesh;

	/** Desliga o manequim e volta ao capsule de debug puro. */
	UPROPERTY(EditAnywhere, Category = "Baldubox|Visual")
	bool bShowMannequin = true;

	/** Aplica as texturas-base (M_CharBase: linho no tronco, pele na cabeca/pernas) sobre o manequim. */
	UPROPERTY(EditAnywhere, Category = "Baldubox|Visual")
	bool bUseBaseCharTextures = true;

private:
	enum class EBodyAnim : uint8
	{
		None,
		Idle,
		Walk,
		Run,
	};

	ABalduboxGridMapActor* FindOrSpawnGrid();
	rulescore::FSurfaceLayer* GetSurfaceLayer() const;
	void ApplySurfaceEntry(const rulescore::FGridCoord& Coord);
	std::uint64_t NextSurfaceRollSeed();
	void HandleInput(APlayerController* PC, bool bHasHover, const rulescore::FGridCoord& Hovered);
	void TickMovement(float DeltaSeconds);
	void StartNextStep();

	void InitBodyMesh();
	void ApplyBaseCharTextures();
	void UpdateBodyAnim();
	void FaceWorldDirection(const FVector& WorldDelta);
	bool HasMannequin() const;

	bool ComputeHoveredCoord(APlayerController* PC, rulescore::FGridCoord& OutCoord) const;
	/** Custo maximo aceito pelo FindPath: em combate = movimento restante; fora = livre (cabe em qualquer mapa). */
	std::int32_t MovementBudget() const;
	void DrawCharacterDebug() const;
	void DrawHoverPreview(const rulescore::FGridCoord& Hovered) const;

	/** Comeca fora de combate: exploracao com movimento livre ate o combate ser iniciado (SetInCombat/B). */
	bool bInCombat = false;
	rulescore::FCharacterStats CharacterStats;
	rulescore::FGridCoord GridCoord{ 6, 2 };
	rulescore::FActionEconomy Economy;
	TWeakObjectPtr<ABalduboxGridMapActor> GridActor;
	TArray<rulescore::FGridCoord> ActivePath;
	std::int32_t PathIndex = 0;
	FVector MoveTargetWorld = FVector::ZeroVector;
	bool bMoving = false;
	bool bWantsRun = false;
	std::uint64_t SurfaceRollCounter = 0;
	FString SurfaceDebugText;
	float BodyYawDeg = 0.f;
	EBodyAnim CurrentBodyAnim = EBodyAnim::None;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> IdleAnim;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> WalkAnim;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> RunAnim;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BodyMaterialInstances;
};
