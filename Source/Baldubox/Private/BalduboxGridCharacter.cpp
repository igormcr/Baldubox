#include "BalduboxGridCharacter.h"

#include "BalduboxGameMode.h"
#include "BalduboxGridMapActor.h"
#include "RulesCore/Surfaces.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

using namespace rulescore;

namespace
{
	// Conteudo do manequim da Epic que acompanha o plugin MoverExamples (engine UE 5.9).
	// O plugin precisa estar habilitado em Baldubox.uproject ("MoverExamples").
	const TCHAR* const KMannequinMeshPath = TEXT("/MoverExamples/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple");
	const TCHAR* const KAnimDir = TEXT("/MoverExamples/Characters/Mannequins/Animations/Manny/");
	constexpr float KMannequinYawOffset = -90.f; // o esqueleto do manequim olha para +Y; o ator para +X

	// Material e texturas-base gerados por Tools/Unreal/import_assets.py (fontes em SourceArt/Textures/Characters).
	const TCHAR* const KCharMaterialPath = TEXT("/Game/Baldubox/Materials/M_CharBase.M_CharBase");

	// Fora de combate o FindPath nao tem teto de custo: 2 e o custo maximo por passo (GRID-04),
	// entao 2 * KMaxGridTiles cobre qualquer caminho valido em qualquer mapa.
	constexpr std::int32_t KFreeMovementBudget = rulescore::KMaxGridTiles * 2;

	FString SurfaceLabel(rulescore::ESurface Surface)
	{
		return FString(ANSI_TO_TCHAR(rulescore::SurfaceName(Surface)));
	}
}

ABalduboxGridCharacter::ABalduboxGridCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 80.f);
	GetCharacterMovement()->GravityScale = 0.f;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	bUseControllerRotationYaw = false;

	// O corpo e so visual: colisao, hover e regras continuam no capsule + RulesCore.
	BodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetGenerateOverlapEvents(false);
	BodyMesh->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -80.f), FRotator(0.f, KMannequinYawOffset, 0.f));
}

void ABalduboxGridCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Movimento e controlado por nos (sem chao fisico no M0).
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->SetComponentTickEnabled(false);

	GridActor = FindOrSpawnGrid();
	Economy.ResetTurn(CharacterStats.MovementSpeedTiles());

	const FArenaSpawnInfo Spawn = GridActor.IsValid()
		? GridActor->SpawnInfo(EArenaSpawn::Warrior)
		: ArenaSpawnInfo(EArenaSpawn::Warrior);
	PlaceAtGridCoord(Spawn.Coord);
	InitBodyMesh();
}

bool ABalduboxGridCharacter::HasMannequin() const
{
	return BodyMesh != nullptr && BodyMesh->GetSkeletalMeshAsset() != nullptr;
}

void ABalduboxGridCharacter::InitBodyMesh()
{
	if (BodyMesh == nullptr)
	{
		return;
	}
	BodyMesh->SetVisibility(bShowMannequin);
	if (!bShowMannequin)
	{
		return;
	}

	USkeletalMesh* BodySkeletalMesh = LoadObject<USkeletalMesh>(nullptr, KMannequinMeshPath);
	if (BodySkeletalMesh == nullptr)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Baldubox] Manequim nao encontrado (%s). Habilite o plugin MoverExamples no Baldubox.uproject ou desligue bShowMannequin."),
			KMannequinMeshPath);
		return;
	}

	IdleAnim = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%sMM_Idle.MM_Idle"), KAnimDir));
	WalkAnim = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%sMM_Walk_InPlace.MM_Walk_InPlace"), KAnimDir));
	RunAnim = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%sMM_Run_Fwd.MM_Run_Fwd"), KAnimDir));

	BodyMesh->SetSkeletalMeshAsset(BodySkeletalMesh);
	BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	ApplyBaseCharTextures();
	CurrentBodyAnim = EBodyAnim::None;
	UpdateBodyAnim();
}

void ABalduboxGridCharacter::ApplyBaseCharTextures()
{
	if (!bUseBaseCharTextures || BodyMesh == nullptr || BodyMesh->GetSkeletalMeshAsset() == nullptr)
	{
		return;
	}

	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, KCharMaterialPath);
	if (BaseMaterial == nullptr)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Baldubox] M_CharBase ausente; mantendo os materiais do manequim. Rode Tools/Unreal/import_assets.py."));
		return;
	}

	// SKM_Manny_Simple: slot "M_Torso" = tronco/roupa (linho); "M_HeadLegs" = cabeca/pernas (pele).
	const TArray<FName> SlotNames = BodyMesh->GetMaterialSlotNames();
	const int32 NumMaterials = FMath::Max(1, BodyMesh->GetNumMaterials());
	for (int32 Index = 0; Index < NumMaterials; ++Index)
	{
		const FString SlotName = SlotNames.IsValidIndex(Index) ? SlotNames[Index].ToString() : FString();
		const bool bTorso = SlotName.Contains(TEXT("Torso")) || SlotName.Contains(TEXT("Body"));
		const bool bSkin = !bTorso;
		const TCHAR* SetName = bSkin ? TEXT("Char_Skin") : TEXT("Char_Cloth");
		const FString TexPath = FString::Printf(TEXT("/Game/Baldubox/Textures/Characters/T_%s"), SetName);
		UTexture2D* BaseTex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("%s_D.T_%s_D"), *TexPath, SetName));
		UTexture2D* ORMTex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("%s_ORM.T_%s_ORM"), *TexPath, SetName));
		if (BaseTex == nullptr || ORMTex == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Baldubox] Texturas-base de %s ausentes; mantendo material do manequim."), SetName);
			continue;
		}

		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		MID->SetTextureParameterValue(TEXT("BaseTex"), BaseTex);
		MID->SetTextureParameterValue(TEXT("ORMTex"), ORMTex);
		// Linho levemente azulado para ler como tabardo; pele neutra.
		MID->SetVectorParameterValue(TEXT("Tint"),
			bSkin ? FLinearColor(1.f, 1.f, 1.f, 1.f) : FLinearColor(0.72f, 0.82f, 1.0f, 1.f));
		BodyMaterialInstances.Add(MID);
		BodyMesh->SetMaterial(Index, MID);
	}
}

void ABalduboxGridCharacter::UpdateBodyAnim()
{
	if (!HasMannequin())
	{
		return;
	}

	EBodyAnim Desired = EBodyAnim::Idle;
	if (bMoving)
	{
		Desired = bWantsRun ? EBodyAnim::Run : EBodyAnim::Walk;
	}
	if (Desired == CurrentBodyAnim)
	{
		return;
	}

	UAnimSequence* Anim = nullptr;
	switch (Desired)
	{
	case EBodyAnim::Walk: Anim = WalkAnim; break;
	case EBodyAnim::Run: Anim = RunAnim; break;
	default: Anim = IdleAnim; break;
	}
	CurrentBodyAnim = Desired;
	if (Anim != nullptr)
	{
		BodyMesh->PlayAnimation(Anim, true);
	}
}

void ABalduboxGridCharacter::FaceWorldDirection(const FVector& WorldDelta)
{
	const FVector Flat(WorldDelta.X, WorldDelta.Y, 0.f);
	if (Flat.SizeSquared() < 1.f)
	{
		return;
	}
	BodyYawDeg = FMath::RadiansToDegrees(FMath::Atan2(Flat.Y, Flat.X));
	if (BodyMesh != nullptr && HasMannequin())
	{
		BodyMesh->SetRelativeRotation(FRotator(0.f, BodyYawDeg + KMannequinYawOffset, 0.f));
	}
}

ABalduboxGridMapActor* ABalduboxGridCharacter::FindOrSpawnGrid()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return nullptr;
	}

	for (TActorIterator<ABalduboxGridMapActor> It(World); It; ++It)
	{
		return *It;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<ABalduboxGridMapActor>(ABalduboxGridMapActor::StaticClass(),
		FVector::ZeroVector, FRotator::ZeroRotator, Params);
}

FSurfaceLayer* ABalduboxGridCharacter::GetSurfaceLayer() const
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return nullptr;
	}
	if (ABalduboxGameMode* GameMode = Cast<ABalduboxGameMode>(World->GetAuthGameMode()))
	{
		return &GameMode->GetSurfaceLayer();
	}
	return nullptr;
}

std::uint64_t ABalduboxGridCharacter::NextSurfaceRollSeed()
{
	++SurfaceRollCounter;
	// Seed deterministica de debug por rolagem de superficie; o runtime real usara o ledger de RNG (DICE-01/03).
	return (0x9E3779B97F4A7C15ULL * SurfaceRollCounter) ^ 0xB01D5EEDC0FFEEULL;
}

void ABalduboxGridCharacter::ApplySurfaceEntry(const FGridCoord& Coord)
{
	FSurfaceLayer* Layer = GetSurfaceLayer();
	if (Layer == nullptr || !Layer->InBounds(Coord))
	{
		return;
	}

	const ESurface Surface = Layer->SurfaceAt(Coord);
	if (Surface == ESurface::None)
	{
		SurfaceDebugText.Reset();
		return;
	}

	const FSurfaceTurnStart Effect = TurnStartForSurface(Surface);
	FString Text = SurfaceLabel(Surface);
	if (Effect.bDifficultTerrain)
	{
		Text += TEXT(" [terreno dificil]");
	}
	if (Effect.bAppliesBurning)
	{
		Text += FString::Printf(TEXT(" | Queimando %d turno"), Effect.BurningTurns);
	}
	if (Effect.bRemovesBurning)
	{
		Text += TEXT(" | remove Queimando");
	}
	if (Effect.bRemovesDips)
	{
		Text += TEXT(" | remove Dip");
	}
	if (Effect.bNeedsDexSave)
	{
		const std::int32_t DexScore = CharacterStats.Attributes.Get(EAttribute::Dexterity);
		const std::int32_t Bonus = SavingThrowBonus(DexScore, CharacterStats.Level, false);
		const FSurfaceSaveResult Save = RollSurfaceSave(NextSurfaceRollSeed(), Surface, Bonus);
		Text += FString::Printf(TEXT(" | DES CD 12: %d %s"), Save.Roll.Total,
			Save.bProne ? TEXT("(Caido 1 turno)") : TEXT("(passou)"));
	}
	if (Effect.bDealsDamage)
	{
		const FRollRecord Roll = RollSurfaceTick(NextSurfaceRollSeed(), Surface);
		Text += FString::Printf(TEXT(" | 1d%d de %s = %d"), Effect.DamageDiceSides,
			Effect.bElectrified ? TEXT("raio") : TEXT("veneno"), Roll.Total);
	}
	if (Effect.bObscures)
	{
		Text += TEXT(" | nuvem (fora do M0)");
	}

	SurfaceDebugText = Text;
	UE_LOG(LogTemp, Display, TEXT("[Baldubox] Superficie (%d,%d): %s"), Coord.X, Coord.Y, *Text);
}

void ABalduboxGridCharacter::PlaceAtGridCoord(const FGridCoord& Coord)
{
	GridCoord = Coord;
	ActivePath.Reset();
	PathIndex = 0;
	bMoving = false;

	if (!GridActor.IsValid())
	{
		return;
	}

	FVector Target = GridActor->GridToWorld(GridCoord);
	Target.Z += GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	SetActorLocation(Target);
}

std::int32_t ABalduboxGridCharacter::GetMovementRemaining() const
{
	return Economy.Available(EActionResource::Movement);
}

void ABalduboxGridCharacter::ResetMovement()
{
	Economy.ResetTurn(CharacterStats.MovementSpeedTiles());
}

void ABalduboxGridCharacter::SetCharacterStats(const rulescore::FCharacterStats& InStats)
{
	CharacterStats = InStats;
	ResetMovement();
}

void ABalduboxGridCharacter::SetInCombat(bool bActive)
{
	if (bInCombat == bActive)
	{
		return;
	}
	bInCombat = bActive;
	if (bInCombat)
	{
		// Inicio de combate/turno: interacoes de rodada (GRID-11), restaura o movimento e resolve o tile atual.
		if (FSurfaceLayer* Layer = GetSurfaceLayer())
		{
			Layer->AdvanceRoundStart();
		}
		ResetMovement();
		ApplySurfaceEntry(GridCoord);
	}
	else
	{
		SurfaceDebugText.Reset();
	}
}

std::int32_t ABalduboxGridCharacter::MovementBudget() const
{
	return bInCombat ? Economy.Available(EActionResource::Movement) : KFreeMovementBudget;
}

bool ABalduboxGridCharacter::MoveToTile(const FGridCoord& Goal)
{
	if (!GridActor.IsValid() || bMoving)
	{
		return false;
	}

	FGridPath PathResult;
	const FSurfaceLayer* Surfaces = GetSurfaceLayer();
	if (!GridActor->GetGrid().FindPath(GridCoord, Goal, MovementBudget(), PathResult, Surfaces))
	{
		return false;
	}
	if (PathResult.Count < 2)
	{
		return false;
	}

	ActivePath.Reset();
	for (std::int32_t Index = 1; Index < PathResult.Count; ++Index)
	{
		ActivePath.Add(PathResult.Tiles[Index]);
	}
	PathIndex = 0;
	StartNextStep();
	return true;
}

void ABalduboxGridCharacter::StartNextStep()
{
	if (!GridActor.IsValid() || !ActivePath.IsValidIndex(PathIndex))
	{
		ActivePath.Reset();
		bMoving = false;
		return;
	}

	MoveTargetWorld = GridActor->GridToWorld(ActivePath[PathIndex]);
	MoveTargetWorld.Z += GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FaceWorldDirection(MoveTargetWorld - GetActorLocation());
	bMoving = true;
}

void ABalduboxGridCharacter::TickMovement(float DeltaSeconds)
{
	if (!bMoving || !GridActor.IsValid())
	{
		return;
	}

	const FVector Current = GetActorLocation();
	FVector ToTarget = MoveTargetWorld - Current;
	const float Distance = static_cast<float>(ToTarget.Size());
	const float Speed = bWantsRun ? RunSpeedUuPerSecond : MoveSpeedUuPerSecond;
	const float Step = Speed * DeltaSeconds;

	if (Distance > Step)
	{
		SetActorLocation(Current + ToTarget * (Step / Distance));
		return;
	}

	// Chegou no tile: so gasta movimento em combate e segue para o proximo passo do caminho.
	const FGridCoord Next = ActivePath[PathIndex];
	if (bInCombat)
	{
		const std::int32_t Cost = GridActor->GetGrid().StepCost(GridCoord, Next, GetSurfaceLayer());
		if (Cost > 0)
		{
			Economy.SpendMovement(1, Cost == 2);
		}
	}
	GridCoord = Next;
	SetActorLocation(MoveTargetWorld);
	ApplySurfaceEntry(GridCoord);
	++PathIndex;

	if (ActivePath.IsValidIndex(PathIndex))
	{
		StartNextStep();
	}
	else
	{
		ActivePath.Reset();
		bMoving = false;
	}
}

void ABalduboxGridCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!GridActor.IsValid())
	{
		GridActor = FindOrSpawnGrid();
	}
	if (!GridActor.IsValid())
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC == nullptr && GetWorld() != nullptr)
	{
		PC = GetWorld()->GetFirstPlayerController();
	}

	FGridCoord Hovered;
	const bool bHasHover = ComputeHoveredCoord(PC, Hovered);

	HandleInput(PC, bHasHover, Hovered);
	TickMovement(DeltaSeconds);
	UpdateBodyAnim();

	DrawCharacterDebug();
	if (bHasHover)
	{
		DrawHoverPreview(Hovered);
	}
}

void ABalduboxGridCharacter::HandleInput(APlayerController* PC, bool bHasHover, const FGridCoord& Hovered)
{
	if (PC == nullptr || !GridActor.IsValid())
	{
		return;
	}

	// B alterna o modo de combate (debug, ate o encontro real chamar SetInCombat).
	if (PC->WasInputKeyJustPressed(EKeys::B))
	{
		SetInCombat(!bInCombat);
	}

	if (PC->WasInputKeyJustPressed(EKeys::R) && bInCombat)
	{
		// Debug de turno/rodada: fecha a rodada anterior (duracoes) e abre a nova (interacoes + tile atual).
		if (FSurfaceLayer* Layer = GetSurfaceLayer())
		{
			Layer->AdvanceRoundEnd();
			Layer->AdvanceRoundStart();
		}
		ResetMovement();
		ApplySurfaceEntry(GridCoord);
	}

	// Debug de combos elementais no tile sob o cursor (GRID-14).
	if (FSurfaceLayer* Layer = GetSurfaceLayer())
	{
		auto ApplyElemental = [&](rulescore::EDamageType Type, const TCHAR* Label)
		{
			const FSurfaceComboResult Result = Layer->ApplyElementalDamage(Hovered, Type);
			if (Result.bConverted)
			{
				SurfaceDebugText = FString::Printf(TEXT("%s em (%d,%d): %s -> %s (%d tiles)"), Label,
					Hovered.X, Hovered.Y, *SurfaceLabel(Result.From), *SurfaceLabel(Result.To),
					Result.ConvertedTiles);
			}
			else
			{
				SurfaceDebugText = FString::Printf(TEXT("%s em (%d,%d): sem reacao (%s)"), Label,
					Hovered.X, Hovered.Y, *SurfaceLabel(Result.From));
			}
			UE_LOG(LogTemp, Display, TEXT("[Baldubox] %s"), *SurfaceDebugText);
		};

		if (bHasHover && PC->WasInputKeyJustPressed(EKeys::One))
		{
			ApplyElemental(rulescore::EDamageType::Fire, TEXT("Fogo"));
		}
		if (bHasHover && PC->WasInputKeyJustPressed(EKeys::Two))
		{
			ApplyElemental(rulescore::EDamageType::Cold, TEXT("Frio"));
		}
		if (bHasHover && PC->WasInputKeyJustPressed(EKeys::Three))
		{
			ApplyElemental(rulescore::EDamageType::Lightning, TEXT("Raio"));
		}
		if (PC->WasInputKeyJustPressed(EKeys::Zero))
		{
			if (ABalduboxGameMode* GameMode = Cast<ABalduboxGameMode>(GetWorld()->GetAuthGameMode()))
			{
				GameMode->ResetSurfaceLayerFromGrid();
				SurfaceDebugText = TEXT("Superficies reiniciadas do mapa");
				UE_LOG(LogTemp, Display, TEXT("[Baldubox] Superficies reiniciadas do mapa"));
			}
		}
	}

	// Shift = correr (animacao de corrida + velocidade maior); o custo no grid nao muda.
	bWantsRun = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);

	const FGridMap& Map = GridActor->GetGrid();

	if (!bMoving)
	{
		// WASD/setas: um passo na direcao pressionada (combinacoes dao as 8 direcoes).
		std::int32_t Dx = 0;
		std::int32_t Dy = 0;
		if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) { ++Dy; }
		if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) { --Dy; }
		if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) { ++Dx; }
		if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) { --Dx; }

		if (Dx != 0 || Dy != 0)
		{
			const FGridCoord Next{ GridCoord.X + Dx, GridCoord.Y + Dy };
			if (Map.CanStep(GridCoord, Next))
			{
				MoveToTile(Next);
			}
		}

		// Clique esquerdo: caminha ate o tile sob o cursor (se alcancar com o movimento restante).
		if (bHasHover && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
		{
			MoveToTile(Hovered);
		}
	}
}

bool ABalduboxGridCharacter::ComputeHoveredCoord(APlayerController* PC, FGridCoord& OutCoord) const
{
	if (PC == nullptr || !GridActor.IsValid())
	{
		return false;
	}

	FVector RayOrigin;
	FVector RayDirection;
	if (!PC->DeprojectMousePositionToWorld(RayOrigin, RayDirection))
	{
		return false;
	}
	return GridActor->PickGridCoord(RayOrigin, RayDirection, OutCoord);
}

void ABalduboxGridCharacter::DrawCharacterDebug() const
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	// Com o manequim visivel o capsule de debug some; sem ele (plugin desligado) volta o fallback.
	if (!HasMannequin())
	{
		DrawDebugCapsule(World, GetActorLocation(), HalfHeight, Radius, GetActorQuat(),
			FColor(224, 168, 74), false, -1.f, 0, 2.f);
	}

	const FString Label = bInCombat
		? FString::Printf(TEXT("Movimento %d/%d (combate) [R: nova rodada]"), GetMovementRemaining(), CharacterStats.MovementSpeedTiles())
		: FString(TEXT("Exploracao - movimento livre [B: combate | 1 fogo, 2 frio, 3 raio, 0 reset]"));
	DrawDebugString(World, GetActorLocation() + FVector(0.f, 0.f, HalfHeight + 75.f), Label,
		nullptr, FColor(224, 168, 74), 0.f, true, 1.2f);
	if (!SurfaceDebugText.IsEmpty())
	{
		DrawDebugString(World, GetActorLocation() + FVector(0.f, 0.f, HalfHeight + 105.f), SurfaceDebugText,
			nullptr, FColor(140, 220, 255), 0.f, true, 1.2f);
	}
}

void ABalduboxGridCharacter::DrawHoverPreview(const FGridCoord& Hovered) const
{
	UWorld* World = GetWorld();
	if (World == nullptr || !GridActor.IsValid())
	{
		return;
	}

	const FGridMap& Map = GridActor->GetGrid();
	const FSurfaceLayer* Surfaces = GetSurfaceLayer();
	const float TileSize = GridActor->TileSize;

	// Alcance de movimento (quadrados verdes + gasto no RulesCore): custo vem da camada dinamica.
	if (bInCombat)
	{
		const std::int32_t Remaining = GetMovementRemaining();
		std::int32_t Costs[KMaxGridTiles];
		Map.ComputeMovementCosts(GridCoord, Remaining, Costs, Surfaces);
		for (std::int32_t Y = 0; Y < Map.Height(); ++Y)
		{
			for (std::int32_t X = 0; X < Map.Width(); ++X)
			{
				const FGridCoord Coord{ X, Y };
				const std::int32_t Cost = Costs[Y * Map.Width() + X];
				if (Cost < 0 || Coord == GridCoord)
				{
					continue;
				}
				const FVector Center = GridActor->GridToWorld(Coord) + FVector(0.f, 0.f, 8.f);
				DrawDebugBox(World, Center, FVector(TileSize * 0.40f, TileSize * 0.40f, 6.f),
					FColor(90, 200, 120), false, -1.f, 0, 2.f);
			}
		}
	}

	// Caminho previsto ate o tile sob o cursor (livre fora de combate, limitado ao movimento em combate).
	FGridPath PathResult;
	const bool bCanMove = Map.FindPath(GridCoord, Hovered, MovementBudget(), PathResult, Surfaces);
	if (bCanMove && PathResult.Count >= 2)
	{
		for (std::int32_t Index = 1; Index < PathResult.Count; ++Index)
		{
			const FVector From = GridActor->GridToWorld(PathResult.Tiles[Index - 1]) + FVector(0.f, 0.f, 24.f);
			const FVector To = GridActor->GridToWorld(PathResult.Tiles[Index]) + FVector(0.f, 0.f, 24.f);
			DrawDebugLine(World, From, To, FColor(255, 214, 90), false, -1.f, 0, 8.f);
		}
	}

	// Tile sob o cursor.
	const FVector HoverWorld = GridActor->GridToWorld(Hovered);
	const FColor HoverColor = bCanMove ? FColor(255, 214, 90) : FColor(230, 80, 70);
	DrawDebugBox(World, HoverWorld + FVector(0.f, 0.f, 12.f),
		FVector(TileSize * 0.46f, TileSize * 0.46f, 10.f), HoverColor, false, -1.f, 0, 3.f);

	// Linha de visao e cobertura (GRID-05/06).
	const FLineQuery Query = Map.QueryLine(GridCoord, Hovered);
	const FVector LineStart = GridActor->GridToWorld(GridCoord) + FVector(0.f, 0.f, 360.f);
	const FVector LineEnd = HoverWorld + FVector(0.f, 0.f, 360.f);
	if (Query.bBlocked)
	{
		const FVector BlockerWorld = GridActor->GridToWorld(Query.Blocker) + FVector(0.f, 0.f, 360.f);
		DrawDebugLine(World, LineStart, BlockerWorld, FColor(230, 80, 70), false, -1.f, 0, 6.f);
		DrawDebugLine(World, BlockerWorld, LineEnd, FColor(120, 120, 120), false, -1.f, 0, 2.f);
		DrawDebugBox(World, GridActor->GridToWorld(Query.Blocker) + FVector(0.f, 0.f, 310.f),
			FVector(TileSize * 0.2f), FColor(230, 80, 70), false, -1.f, 0, 3.f);
	}
	else
	{
		DrawDebugLine(World, LineStart, LineEnd, FColor(143, 216, 242), false, -1.f, 0, 4.f);
	}

	// Texto com cobertura, altura e custo (a regra vem do RulesCore).
	FString CoverText;
	switch (Query.Cover)
	{
	case ECover::Half: CoverText = TEXT("Cobertura 1/2 (+2)"); break;
	case ECover::ThreeQuarters: CoverText = TEXT("Cobertura 3/4 (+5)"); break;
	case ECover::Total: CoverText = TEXT("Cobertura total (LoS bloqueada)"); break;
	default: CoverText = TEXT("Sem cobertura"); break;
	}

	FString Text = FString::Printf(TEXT("(%d,%d) %s"), Hovered.X, Hovered.Y, *CoverText);
	const std::int32_t HeightMod = HighGroundModifier(Map.HeightDmAt(GridCoord), Map.HeightDmAt(Hovered));
	if (HeightMod != 0)
	{
		Text += FString::Printf(TEXT(" | altura %+d"), HeightMod);
	}
	const ESurface HoverSurface = Surfaces != nullptr ? Surfaces->SurfaceAt(Hovered) : Map.SurfaceAt(Hovered);
	if (HoverSurface != ESurface::None)
	{
		Text += FString::Printf(TEXT(" | superficie: %s"), *SurfaceLabel(HoverSurface));
		if (Surfaces != nullptr)
		{
			const std::int32_t Turns = Surfaces->RemainingTurnsAt(Hovered);
			if (Turns > 0)
			{
				Text += FString::Printf(TEXT(" (%d turnos)"), Turns);
			}
		}
	}
	if (bCanMove)
	{
		if (bInCombat)
		{
			Text += FString::Printf(TEXT(" | custo %d"), PathResult.Cost);
		}
	}
	else
	{
		Text += TEXT(" | inalcancavel");
	}

	DrawDebugString(World, HoverWorld + FVector(0.f, 0.f, 130.f), Text,
		nullptr, bCanMove ? FColor::White : FColor(255, 140, 130), 0.f, true, 1.2f);
}
