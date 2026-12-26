#include "BalduboxGridMapActor.h"

#include "RulesCore/Surfaces.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	// Cores aproximadas da paleta mestra (docs/direcao-arte.md §2.1).
	const FColor ColorFloor(84, 80, 70);
	const FColor ColorLevel1(122, 116, 102);
	const FColor ColorLevel2(148, 146, 138);
	const FColor ColorStairs(176, 141, 79);
	const FColor ColorWater(47, 127, 184);
	const FColor ColorIce(143, 216, 242);
	const FColor ColorGrease(58, 51, 32);
	const FColor ColorFire(255, 122, 46);
	const FColor ColorLowWall(140, 133, 116);
	const FColor ColorPillar(107, 101, 88);
	const FColor ColorWall(74, 70, 61);
	const FColor ColorTree(79, 93, 58); // musgo/folhagem (docs/direcao-arte.md §2.1)

	FColor ColorForTile(rulescore::ETile Type)
	{
		switch (Type)
		{
		case rulescore::ETile::Level1: return ColorLevel1;
		case rulescore::ETile::Level2: return ColorLevel2;
		case rulescore::ETile::Stairs: return ColorStairs;
		case rulescore::ETile::Water: return ColorWater;
		case rulescore::ETile::Ice: return ColorIce;
		case rulescore::ETile::Grease: return ColorGrease;
		case rulescore::ETile::Fire: return ColorFire;
		case rulescore::ETile::LowWall: return ColorLowWall;
		case rulescore::ETile::Pillar: return ColorPillar;
		case rulescore::ETile::Wall: return ColorWall;
		case rulescore::ETile::Tree: return ColorTree;
		case rulescore::ETile::WoodFloor: return FColor(126, 98, 66);
		case rulescore::ETile::Door: return FColor(156, 112, 64);
		case rulescore::ETile::Bed: return FColor(168, 94, 80);
		case rulescore::ETile::Table: return FColor(138, 100, 58);
		case rulescore::ETile::Chair: return FColor(160, 128, 84);
		default: return ColorFloor;
		}
	}

	// Arena: alturas de bloqueio originais (mureta 80, pilar 220, muro 300, arvore 420 uu).
	float ArenaBlockedHeightUu(rulescore::ETile Type)
	{
		switch (Type)
		{
		case rulescore::ETile::LowWall: return 80.f;
		case rulescore::ETile::Pillar: return 220.f;
		case rulescore::ETile::Wall: return 300.f;
		case rulescore::ETile::Tree: return 420.f;
		case rulescore::ETile::Bed: return 55.f;    // ~0,55 m (altura de colchao)
		case rulescore::ETile::Table: return 78.f;  // ~0,78 m
		case rulescore::ETile::Chair: return 88.f;  // ~0,88 m (encosto)
		default: return 0.f;
		}
	}

	// Cidade: proporcao mais terrea (estilo Project Zomboid). Sao apenas alturas visuais:
	// as regras de grid/altura continuam em dm no RulesCore (GRID-07: niveis 0 / 15 / 90 dm).
	constexpr float CityLowWallHeightUu = 90.f;      // mureta/tabuleiro ~0,9 m
	constexpr float CityWallRingHeightUu = 380.f;    // muralha ~3,8 m
	constexpr float CityTowerHeightUu = 640.f;       // torres da muralha ~6,4 m
	constexpr float CityCornerTowerHeightUu = 720.f; // torres de canto ~7,2 m
	constexpr float HouseSingleStoryMinUu = 260.f;   // casas terreas ~2,6-2,9 m
	constexpr float HouseTwoStoryMinUu = 530.f;      // sobrados ocasionais ~5,3-5,6 m
	constexpr float HouseHeightStepUu = 10.f;        // variacao deterministica de 0-3 degraus
	constexpr float TreeMinHeightUu = 600.f;         // arvores ~6,0-7,6 m
	constexpr float TreeHeightStepUu = 80.f;

	/** Alturas visuais dos tiles bloqueados (uu) + limites do anel da muralha da cidade. */
	struct FVisualHeights
	{
		TArray<float> HeightsUu; // W*H; 0 = usa padrao (laje/nivel)
		FIntRect CityRing = FIntRect(0, 0, 0, 0);
	};

	std::uint32_t TileHash(std::uint32_t Seed, std::int32_t X, std::int32_t Y) noexcept
	{
		std::uint32_t Hash = Seed ^ (static_cast<std::uint32_t>(X) * 73856093u)
			^ (static_cast<std::uint32_t>(Y) * 19349663u);
		Hash ^= Hash >> 13;
		Hash *= 1274126177u;
		Hash ^= Hash >> 16;
		return Hash;
	}

	FVisualHeights ComputeVisualHeights(const rulescore::FGridMap& Grid, EBalduboxMapKind Kind)
	{
		FVisualHeights Result;
		const std::int32_t Width = Grid.Width();
		const std::int32_t Height = Grid.Height();
		Result.HeightsUu.SetNumZeroed(Width * Height);
		const auto IndexOf = [Width](std::int32_t X, std::int32_t Y) { return Y * Width + X; };

		if (Kind != EBalduboxMapKind::City)
		{
			for (std::int32_t Y = 0; Y < Height; ++Y)
			{
				for (std::int32_t X = 0; X < Width; ++X)
				{
					const rulescore::ETile Type = Grid.TileAt({ X, Y });
					if (!rulescore::IsWalkableTile(Type))
					{
						Result.HeightsUu[IndexOf(X, Y)] = ArenaBlockedHeightUu(Type);
					}
				}
			}
			return Result;
		}

		// O anel da muralha e o retangulo dos pilares/torres (P): x=10..69, y=10..69 no mapa 80x80.
		Result.CityRing = FIntRect(Width, Height, 0, 0);
		for (std::int32_t Y = 0; Y < Height; ++Y)
		{
			for (std::int32_t X = 0; X < Width; ++X)
			{
				if (Grid.TileAt({ X, Y }) == rulescore::ETile::Pillar)
				{
					Result.CityRing.Min.X = FMath::Min(Result.CityRing.Min.X, X);
					Result.CityRing.Min.Y = FMath::Min(Result.CityRing.Min.Y, Y);
					Result.CityRing.Max.X = FMath::Max(Result.CityRing.Max.X, X);
					Result.CityRing.Max.Y = FMath::Max(Result.CityRing.Max.Y, Y);
				}
			}
		}
		if (Result.CityRing.Min.X > Result.CityRing.Max.X)
		{
			Result.CityRing = FIntRect(0, 0, 0, 0);
		}
		const auto IsOnRing = [&Result](std::int32_t X, std::int32_t Y)
		{
			return X == Result.CityRing.Min.X || X == Result.CityRing.Max.X
				|| Y == Result.CityRing.Min.Y || Y == Result.CityRing.Max.Y;
		};

		// Arvores: alturas variadas (600/680/760 uu) para a floresta nao virar uma "cerca" uniforme.
		for (std::int32_t Y = 0; Y < Height; ++Y)
		{
			for (std::int32_t X = 0; X < Width; ++X)
			{
				if (Grid.TileAt({ X, Y }) == rulescore::ETile::Tree)
				{
					const std::uint32_t Hash = TileHash(0x9E3779B9u, X, Y);
					Result.HeightsUu[IndexOf(X, Y)] = TreeMinHeightUu + static_cast<float>(Hash % 3u) * TreeHeightStepUu;
				}
			}
		}

		// Torres, muralha e muretas.
		for (std::int32_t Y = 0; Y < Height; ++Y)
		{
			for (std::int32_t X = 0; X < Width; ++X)
			{
				const rulescore::ETile Type = Grid.TileAt({ X, Y });
				if (Type == rulescore::ETile::Pillar)
				{
					const bool bCorner = (X == Result.CityRing.Min.X || X == Result.CityRing.Max.X)
						&& (Y == Result.CityRing.Min.Y || Y == Result.CityRing.Max.Y);
					Result.HeightsUu[IndexOf(X, Y)] = bCorner ? CityCornerTowerHeightUu : CityTowerHeightUu;
				}
				else if (Type == rulescore::ETile::LowWall)
				{
					Result.HeightsUu[IndexOf(X, Y)] = CityLowWallHeightUu;
				}
				else if (Type == rulescore::ETile::Wall && IsOnRing(X, Y))
				{
					Result.HeightsUu[IndexOf(X, Y)] = CityWallRingHeightUu;
				}
			}
		}

		// Casas (tiles Wall fora do anel): cada edificio e um componente 4-conexo de muros.
		// Terreas ~2,6-2,9 m; sobrados ocasionais ~5,3-5,6 m (edificios maiores tem mais chance).
		// Os interiores (WoodFloor/Door/Bed/Table/Chair) ficam sempre abaixo do topo dos muros.
		TArray<bool> Visited;
		Visited.Init(false, Width * Height);
		TArray<FIntPoint> Frontier;
		TArray<FIntPoint> Component;
		constexpr std::int32_t Dx[4] = { 1, -1, 0, 0 };
		constexpr std::int32_t Dy[4] = { 0, 0, 1, -1 };
		for (std::int32_t Y = 0; Y < Height; ++Y)
		{
			for (std::int32_t X = 0; X < Width; ++X)
			{
				const std::int32_t StartIndex = IndexOf(X, Y);
				if (Visited[StartIndex] || Grid.TileAt({ X, Y }) != rulescore::ETile::Wall || IsOnRing(X, Y))
				{
					continue;
				}

				Component.Reset();
				Frontier.Reset();
				Frontier.Add(FIntPoint(X, Y));
				Visited[StartIndex] = true;
				while (Frontier.Num() > 0)
				{
					const FIntPoint Tile = Frontier.Pop(EAllowShrinking::No);
					Component.Add(Tile);
					for (std::int32_t Dir = 0; Dir < 4; ++Dir)
					{
						const std::int32_t Nx = Tile.X + Dx[Dir];
						const std::int32_t Ny = Tile.Y + Dy[Dir];
						if (Nx < 0 || Ny < 0 || Nx >= Width || Ny >= Height)
						{
							continue;
						}
						const std::int32_t NeighborIndex = IndexOf(Nx, Ny);
						if (Visited[NeighborIndex] || Grid.TileAt({ Nx, Ny }) != rulescore::ETile::Wall || IsOnRing(Nx, Ny))
						{
							continue;
						}
						Visited[NeighborIndex] = true;
						Frontier.Add(FIntPoint(Nx, Ny));
					}
				}

				const std::uint32_t Hash = TileHash(0x51ED270Bu, Component[0].X, Component[0].Y);
				const bool bTwoStory = Component.Num() >= 6 ? (Hash % 3u == 0u) : (Hash % 11u == 0u);
				const float BaseHeight = bTwoStory ? HouseTwoStoryMinUu : HouseSingleStoryMinUu;
				const float HeightUu = BaseHeight + static_cast<float>((Hash >> 4) % 4u) * HouseHeightStepUu;
				for (const FIntPoint& Tile : Component)
				{
					Result.HeightsUu[IndexOf(Tile.X, Tile.Y)] = HeightUu;
				}
			}
		}

		return Result;
	}

	// Conteudo gerado por Tools/Unreal/import_assets.py (texturas procedurais de Tools/Textures).
	const TCHAR* const KCityMaterialPath = TEXT("/Game/Baldubox/Materials/M_CityTile.M_CityTile");

	/** Aparência texturizada de um tile: conjunto em /Game/Baldubox/Textures/City (T_<Set>_{D,N,ORM}). */
	struct FTileLook
	{
		const TCHAR* Set;
		FLinearColor Tint;
		float Brightness;
	};

	FTileLook LookForTile(rulescore::ETile Type, EBalduboxMapKind Kind, std::int32_t X, std::int32_t Y,
		const FIntRect& CityRing)
	{
		const FLinearColor White(1.f, 1.f, 1.f, 1.f);
		switch (Type)
		{
		case rulescore::ETile::Level1: return { TEXT("City_Plaza"), FLinearColor(1.04f, 1.04f, 1.04f, 1.f), 1.f };
		case rulescore::ETile::Level2: return { TEXT("City_Keep"), FLinearColor(1.12f, 1.12f, 1.12f, 1.f), 1.f };
		case rulescore::ETile::Stairs: return { TEXT("City_Wood"), FLinearColor(1.08f, 1.08f, 1.08f, 1.f), 1.f };
		case rulescore::ETile::Water: return { TEXT("City_Water"), FLinearColor(1.05f, 1.05f, 1.05f, 1.f), 1.f };
		case rulescore::ETile::Ice: return { TEXT("City_Ice"), White, 1.f };
		case rulescore::ETile::Grease: return { TEXT("City_Grease"), FLinearColor(1.9f, 1.9f, 1.9f, 1.f), 1.f };
		case rulescore::ETile::Fire: return { TEXT("City_Fire"), White, 1.6f };
		case rulescore::ETile::LowWall: return { TEXT("City_Keep"), FLinearColor(0.88f, 0.88f, 0.88f, 1.f), 1.f };
		case rulescore::ETile::Pillar: return { TEXT("City_Keep"), FLinearColor(0.78f, 0.78f, 0.78f, 1.f), 1.f };
		case rulescore::ETile::Tree: return { TEXT("City_Forest"), White, 1.f };
		case rulescore::ETile::WoodFloor: return { TEXT("City_Wood"), FLinearColor(1.02f, 0.88f, 0.70f, 1.f), 1.f };
		case rulescore::ETile::Door: return { TEXT("City_Wood"), FLinearColor(0.72f, 0.58f, 0.42f, 1.f), 1.f };
		case rulescore::ETile::Bed: return { TEXT("City_Wood"), FLinearColor(0.95f, 0.74f, 0.62f, 1.f), 1.f };
		case rulescore::ETile::Table: return { TEXT("City_Wood"), FLinearColor(0.86f, 0.68f, 0.46f, 1.f), 1.f };
		case rulescore::ETile::Chair: return { TEXT("City_Wood"), FLinearColor(0.92f, 0.76f, 0.52f, 1.f), 1.f };
		case rulescore::ETile::Wall:
			if (Kind == EBalduboxMapKind::City)
			{
				// Muralha = anel externo (alvenaria); interior = paredes das casas (pedra).
				const bool bWallRing = X == CityRing.Min.X || X == CityRing.Max.X
					|| Y == CityRing.Min.Y || Y == CityRing.Max.Y;
				return bWallRing
					? FTileLook{ TEXT("City_Wall"), FLinearColor(0.96f, 0.96f, 0.96f, 1.f), 1.f }
					: FTileLook{ TEXT("City_Wall"), FLinearColor(1.06f, 1.0f, 0.92f, 1.f), 1.f };
			}
			return { TEXT("City_Wall"), FLinearColor(0.96f, 0.96f, 0.96f, 1.f), 1.f };
		default: return { TEXT("City_Street"), White, 1.f };
		}
	}
} // namespace

ABalduboxGridMapActor::ABalduboxGridMapActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABalduboxGridMapActor::BeginPlay()
{
	Super::BeginPlay();
	BuildGrid();
}

void ABalduboxGridMapActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDrawDebugSurfaces)
	{
		DrawDebugSurfaceOverlay();
	}
}

void ABalduboxGridMapActor::BuildGrid()
{
	Grid = (MapKind == EBalduboxMapKind::Arena) ? rulescore::BuildArenaMap() : rulescore::BuildCityMap();
	ClearTexturedTiles();

	if (bUseTexturedTiles && BuildTexturedTiles())
	{
		return;
	}
	if (bDrawDebugTiles)
	{
		DrawDebugTiles();
	}
}

void ABalduboxGridMapActor::ClearTexturedTiles()
{
	for (UInstancedStaticMeshComponent* Component : TileMeshComponents)
	{
		if (Component != nullptr)
		{
			Component->DestroyComponent();
		}
	}
	TileMeshComponents.Reset();
	TileMaterialInstances.Reset();
}

bool ABalduboxGridMapActor::BuildTexturedTiles()
{
	UWorld* World = GetWorld();
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, KCityMaterialPath);
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (World == nullptr || BaseMaterial == nullptr || CubeMesh == nullptr)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Baldubox] M_CityTile ou Cube ausente; usando tiles de debug. Rode Tools/Unreal/import_assets.py."));
		return false;
	}

	TMap<FString, UInstancedStaticMeshComponent*> Groups;

	// Cria (uma vez por conjunto) a ISM com o MID do material texturizado.
	auto GetGroup = [&](const FTileLook& Look) -> UInstancedStaticMeshComponent*
	{
		const FString SetName(Look.Set);
		if (UInstancedStaticMeshComponent** Existing = Groups.Find(SetName))
		{
			return *Existing;
		}

		const FString TexPath = FString::Printf(TEXT("/Game/Baldubox/Textures/City/T_%s"), *SetName);
		UTexture2D* BaseTex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("%s_D.T_%s_D"), *TexPath, *SetName));
		UTexture2D* NormalTex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("%s_N.T_%s_N"), *TexPath, *SetName));
		UTexture2D* ORMTex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("%s_ORM.T_%s_ORM"), *TexPath, *SetName));
		if (BaseTex == nullptr || NormalTex == nullptr || ORMTex == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Baldubox] Texturas de %s ausentes; usando tiles de debug."), *SetName);
			return nullptr;
		}

		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		MID->SetTextureParameterValue(TEXT("BaseTex"), BaseTex);
		MID->SetTextureParameterValue(TEXT("NormalTex"), NormalTex);
		MID->SetTextureParameterValue(TEXT("ORMTex"), ORMTex);
		MID->SetVectorParameterValue(TEXT("Tint"), Look.Tint);
		MID->SetScalarParameterValue(TEXT("Brightness"), Look.Brightness);
		TileMaterialInstances.Add(MID);

		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient);
		Component->SetStaticMesh(CubeMesh);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetGenerateOverlapEvents(false);
		Component->SetCastShadow(false);
		Component->SetMaterial(0, MID);
		Component->RegisterComponent();
		Component->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
		TileMeshComponents.Add(Component);
		Groups.Add(SetName, Component);
		return Component;
	};

	const float Inset = 0.92f;
	const FVisualHeights Visual = ComputeVisualHeights(Grid, MapKind);
	for (std::int32_t Y = 0; Y < Grid.Height(); ++Y)
	{
		for (std::int32_t X = 0; X < Grid.Width(); ++X)
		{
			const rulescore::FGridCoord Coord{ X, Y };
			const rulescore::ETile Type = Grid.TileAt(Coord);
			const FTileLook Look = LookForTile(Type, MapKind, X, Y, Visual.CityRing);
			UInstancedStaticMeshComponent* Group = GetGroup(Look);
			if (Group == nullptr)
			{
				return false;
			}

			const float CenterX = (static_cast<float>(X) + 0.5f) * TileSize;
			const float CenterY = (static_cast<float>(Y) + 0.5f) * TileSize;
			const float TopZ = HeightUu(Coord);
			const float Width = TileSize * Inset;

			if (rulescore::IsWalkableTile(Type))
			{
				// Laje fina com o topo em TopZ + 4 uu (mesma referencia do desenho de debug).
				constexpr float SlabThickness = 6.f;
				const FVector SlabCenter(CenterX, CenterY, TopZ + 4.f - SlabThickness * 0.5f);
				Group->AddInstance(FTransform(FRotator::ZeroRotator, SlabCenter, FVector(Width / 100.f, Width / 100.f, SlabThickness / 100.f)), false);

				if (TopZ > 0.f)
				{
					// Coluna visual do nivel elevado (praca / torre).
					const FVector ColumnCenter(CenterX, CenterY, TopZ * 0.5f);
					Group->AddInstance(FTransform(FRotator::ZeroRotator, ColumnCenter, FVector(Width / 100.f, Width / 100.f, TopZ / 100.f)), false);
				}
			}
			else
			{
				const float BlockHeight = Visual.HeightsUu[Y * Grid.Width() + X] > 0.f
					? Visual.HeightsUu[Y * Grid.Width() + X]
					: ArenaBlockedHeightUu(Type);
				const FVector BlockCenter(CenterX, CenterY, TopZ + BlockHeight * 0.5f);
				Group->AddInstance(FTransform(FRotator::ZeroRotator, BlockCenter, FVector(Width / 100.f, Width / 100.f, BlockHeight / 100.f)), false);
			}
		}
	}
	UE_LOG(LogTemp, Display, TEXT("[Baldubox] Tiles texturizados: %d conjuntos de material, %dx%d tiles."),
		TileMeshComponents.Num(), Grid.Width(), Grid.Height());
	return true;
}

rulescore::FArenaSpawnInfo ABalduboxGridMapActor::SpawnInfo(rulescore::EArenaSpawn Spawn) const
{
	return (MapKind == EBalduboxMapKind::Arena) ? rulescore::ArenaSpawnInfo(Spawn) : rulescore::CitySpawnInfo(Spawn);
}

float ABalduboxGridMapActor::HeightUu(const rulescore::FGridCoord& Coord) const
{
	return static_cast<float>(Grid.HeightDmAt(Coord)) * 10.f;
}

FVector ABalduboxGridMapActor::GridToWorld(const rulescore::FGridCoord& Coord) const
{
	const FVector Local((static_cast<float>(Coord.X) + 0.5f) * TileSize,
		(static_cast<float>(Coord.Y) + 0.5f) * TileSize,
		HeightUu(Coord));
	return GetActorTransform().TransformPosition(Local);
}

bool ABalduboxGridMapActor::WorldToGrid(const FVector& World, rulescore::FGridCoord& OutCoord) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(World);
	if (TileSize <= 0.f)
	{
		return false;
	}
	const rulescore::FGridCoord Coord{
		FMath::FloorToInt(Local.X / TileSize),
		FMath::FloorToInt(Local.Y / TileSize)
	};
	if (!Grid.InBounds(Coord))
	{
		return false;
	}
	OutCoord = Coord;
	return true;
}

bool ABalduboxGridMapActor::PickGridCoord(const FVector& RayOrigin, const FVector& RayDirection, rulescore::FGridCoord& OutCoord) const
{
	if (FMath::IsNearlyZero(RayDirection.Z, 1.e-4f))
	{
		return false;
	}

	const FTransform& Transform = GetActorTransform();
	const FVector LocalOrigin = Transform.InverseTransformPosition(RayOrigin);
	const FVector LocalDir = Transform.InverseTransformVectorNoScale(RayDirection);
	if (FMath::IsNearlyZero(LocalDir.Z, 1.e-4f))
	{
		return false;
	}

	// Planos de topo dos niveis (uu), do mais alto para o piso.
	const float PlaneOffsets[] = { 900.f, 150.f, 0.f };
	for (const float PlaneZ : PlaneOffsets)
	{
		const float T = (PlaneZ - LocalOrigin.Z) / LocalDir.Z;
		const FVector Hit = LocalOrigin + LocalDir * T;
		const rulescore::FGridCoord Coord{
			FMath::FloorToInt(Hit.X / TileSize),
			FMath::FloorToInt(Hit.Y / TileSize)
		};
		if (!Grid.InBounds(Coord))
		{
			continue;
		}
		const float TileHeight = static_cast<float>(Grid.HeightDmAt(Coord)) * 10.f;
		if (FMath::IsNearlyEqual(TileHeight, PlaneZ, 1.f))
		{
			OutCoord = Coord;
			return true;
		}
	}

	// Fallback: plano do piso, aceitando o tile mesmo se bloqueado (o preview mostra o custo).
	const float T = (0.f - LocalOrigin.Z) / LocalDir.Z;
	const FVector Hit = LocalOrigin + LocalDir * T;
	const rulescore::FGridCoord Coord{
		FMath::FloorToInt(Hit.X / TileSize),
		FMath::FloorToInt(Hit.Y / TileSize)
	};
	if (!Grid.InBounds(Coord))
	{
		return false;
	}
	OutCoord = Coord;
	return true;
}

void ABalduboxGridMapActor::DrawDebugTiles() const
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const FVisualHeights Visual = ComputeVisualHeights(Grid, MapKind);
	constexpr float TileInset = 0.46f;
	for (std::int32_t Y = 0; Y < Grid.Height(); ++Y)
	{
		for (std::int32_t X = 0; X < Grid.Width(); ++X)
		{
			const rulescore::FGridCoord Coord{ X, Y };
			const rulescore::ETile Type = Grid.TileAt(Coord);
			const FColor Color = ColorForTile(Type);
			const float TopZ = HeightUu(Coord);
			const FVector Center = GridToWorld(Coord);
			const FVector Extent(TileSize * TileInset, TileSize * TileInset, 2.f);

			if (rulescore::IsWalkableTile(Type))
			{
				DrawDebugSolidBox(World, Center + FVector(0.f, 0.f, 2.f), Extent, Color, true, -1.f, 0);
				if (TopZ > 0.f)
				{
					// Coluna visual do nivel (nao e colisao; so referencia de altura).
					DrawDebugBox(World, Center - FVector(0.f, 0.f, TopZ * 0.5f),
						FVector(TileSize * TileInset, TileSize * TileInset, TopZ * 0.5f),
						Color, true, -1.f, 0, 1.f);
				}
			}
			else
			{
				const float BlockHeight = Visual.HeightsUu[Y * Grid.Width() + X] > 0.f
					? Visual.HeightsUu[Y * Grid.Width() + X]
					: ArenaBlockedHeightUu(Type);
				const FVector BlockCenter = Center + FVector(0.f, 0.f, BlockHeight * 0.5f);
				DrawDebugSolidBox(World, BlockCenter,
					FVector(TileSize * TileInset, TileSize * TileInset, BlockHeight * 0.5f),
					Color, true, -1.f, 0);
				DrawDebugBox(World, BlockCenter,
					FVector(TileSize * TileInset, TileSize * TileInset, BlockHeight * 0.5f),
					FColor::Black, true, -1.f, 0, 2.f);
			}
		}
	}
}

void ABalduboxGridMapActor::DrawDebugSurfaceOverlay() const
{
	UWorld* World = GetWorld();
	if (World == nullptr || EncounterSurfaces == nullptr)
	{
		return;
	}

	auto ColorForSurface = [](rulescore::ESurface Surface) -> FColor
	{
		switch (Surface)
		{
		case rulescore::ESurface::Water: return FColor(47, 127, 184);
		case rulescore::ESurface::Ice: return FColor(143, 216, 242);
		case rulescore::ESurface::Grease: return FColor(58, 51, 32);
		case rulescore::ESurface::Fire: return FColor(255, 122, 46);
		case rulescore::ESurface::PoisonSimple: return FColor(90, 160, 70);
		case rulescore::ESurface::PoisonSerpent: return FColor(60, 140, 90);
		case rulescore::ESurface::PoisonWyvern: return FColor(110, 90, 40);
		case rulescore::ESurface::PoisonPurpleWorm: return FColor(140, 60, 170);
		case rulescore::ESurface::ElectrifiedWater: return FColor(90, 200, 255);
		case rulescore::ESurface::Blood: return FColor(130, 20, 20);
		case rulescore::ESurface::ElectrifiedBlood: return FColor(230, 70, 120);
		case rulescore::ESurface::Steam: return FColor(200, 200, 200);
		case rulescore::ESurface::Alcohol: return FColor(170, 200, 120);
		case rulescore::ESurface::Oil: return FColor(30, 30, 30);
		default: return FColor::White;
		}
	};

	constexpr float TileInset = 0.42f;
	for (std::int32_t Y = 0; Y < Grid.Height(); ++Y)
	{
		for (std::int32_t X = 0; X < Grid.Width(); ++X)
		{
			const rulescore::FGridCoord Coord{ X, Y };
			if (Grid.IsBlocked(Coord))
			{
				continue;
			}
			const rulescore::ESurface Current = EncounterSurfaces->SurfaceAt(Coord);
			const rulescore::ESurface Initial = rulescore::SurfaceForTile(Grid.TileAt(Coord));
			if (Current == Initial)
			{
				continue;
			}
			const FVector Center = GridToWorld(Coord) + FVector(0.f, 0.f, 6.f);
			DrawDebugBox(World, Center,
				FVector(TileSize * TileInset, TileSize * TileInset, 4.f),
				ColorForSurface(Current), false, -1.f, 0, 6.f);
		}
	}
}
