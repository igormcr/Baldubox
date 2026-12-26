#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RulesCore/Grid.h"
#include "BalduboxGridMapActor.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

namespace rulescore { class FSurfaceLayer; }

/** Mapa montado pelo ator: cidade 80x80 (primeiro mapa, ARENA-02) ou arena 24x16 (ARENA-01). */
UENUM(BlueprintType)
enum class EBalduboxMapKind : uint8
{
	City,
	Arena,
};

/**
 * Ator que da corpo na UE ao FGridMap puro do RulesCore (spec §7: arena 24x16 e cidade 80x80).
 * Toda decisao de regra continua no RulesCore; aqui so ha transformacao para o mundo,
 * alturas visuais (casas terreas/sobrados, muralha, torres, arvores) e desenho de debug.
 */
UCLASS()
class BALDUBOX_API ABalduboxGridMapActor : public AActor
{
	GENERATED_BODY()

public:
	ABalduboxGridMapActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Ligacao com a camada dinamica de superficies do encontro (GameMode); usado so para debug visual. */
	void SetEncounterSurfaces(const rulescore::FSurfaceLayer* InSurfaces) { EncounterSurfaces = InSurfaces; }

	/** Centro do tile no mundo, no topo do piso (z = altura do nivel em uu). */
	FVector GridToWorld(const rulescore::FGridCoord& Coord) const;

	/** Altura do topo do piso em uu (CONV-03: 1 dm = 10 uu). */
	float HeightUu(const rulescore::FGridCoord& Coord) const;

	/** Mundo -> tile; falso fora dos limites. */
	bool WorldToGrid(const FVector& World, rulescore::FGridCoord& OutCoord) const;

	/**
	 * Interseccao do raio com os planos dos niveis (0, 1,5 m, 9 m), de cima para baixo:
	 * escolhe o primeiro tile cuja altura bate com o plano. Fallback: plano do piso.
	 */
	bool PickGridCoord(const FVector& RayOrigin, const FVector& RayDirection, rulescore::FGridCoord& OutCoord) const;

	const rulescore::FGridMap& GetGrid() const { return Grid; }

	/** Posicao de spawn (tiles) do mapa atual; os ids sao os mesmos da arena (Guerreiro, Lobo, ...). */
	rulescore::FArenaSpawnInfo SpawnInfo(rulescore::EArenaSpawn Spawn) const;

	/** Reconstroi o FGridMap do mapa selecionado e redesenha o grid de debug. */
	void BuildGrid();

	/** Primeiro mapa do jogo: cidade murada cercada de floresta. Troque para Arena para o teste 24x16. */
	UPROPERTY(EditAnywhere, Category = "Baldubox|Grid")
	EBalduboxMapKind MapKind = EBalduboxMapKind::City;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Grid", meta = (ClampMin = "10.0"))
	float TileSize = 150.f;

	UPROPERTY(EditAnywhere, Category = "Baldubox|Grid")
	bool bDrawDebugTiles = true;

	/** Desenha sobre o mapa as superficies dinamicas (estado do encontro) diferentes das iniciais. */
	UPROPERTY(EditAnywhere, Category = "Baldubox|Grid")
	bool bDrawDebugSurfaces = true;

	/**
	 * Desenha os tiles com malha + texturas PBR de /Game/Baldubox (M_CityTile).
	 * Se o material/texturas nao existirem, cai no desenho de debug.
	 */
	UPROPERTY(EditAnywhere, Category = "Baldubox|Grid")
	bool bUseTexturedTiles = true;

private:
	void DrawDebugTiles() const;
	void DrawDebugSurfaceOverlay() const;
	bool BuildTexturedTiles();
	void ClearTexturedTiles();

	rulescore::FGridMap Grid;
	const rulescore::FSurfaceLayer* EncounterSurfaces = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> TileMeshComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> TileMaterialInstances;
};
