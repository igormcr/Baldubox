#include "BalduboxGameMode.h"

#include "BalduboxGridCharacter.h"
#include "BalduboxGridMapActor.h"
#include "BalduboxIsoCameraPawn.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

ABalduboxGameMode::ABalduboxGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ABalduboxGridCharacter::StaticClass();
}

void ABalduboxGameMode::StartPlay()
{
	Super::StartPlay();
	EnsureArenaSetup();
}

void ABalduboxGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bArenaReady)
	{
		EnsureArenaSetup();
	}
}

void ABalduboxGameMode::EnsureArenaSetup()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	if (PC == nullptr)
	{
		return;
	}

	// 1) Grid da arena.
	if (!GridActor.IsValid())
	{
		for (TActorIterator<ABalduboxGridMapActor> It(World); It; ++It)
		{
			GridActor = *It;
			break;
		}
	}
	if (!GridActor.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GridActor = World->SpawnActor<ABalduboxGridMapActor>(ABalduboxGridMapActor::StaticClass(),
			FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}

	// 1b) Camada dinamica de superficies do encontro (GRID-11/GRID-14), inicializada do mapa.
	if (GridActor.IsValid() && GridActor->GetGrid().Width() > 0
		&& (!bSurfacesInitialized || SurfaceLayer.Width() != GridActor->GetGrid().Width()
			|| SurfaceLayer.Height() != GridActor->GetGrid().Height()))
	{
		SurfaceLayer.InitFromMap(GridActor->GetGrid());
		bSurfacesInitialized = true;
		GridActor->SetEncounterSurfaces(&SurfaceLayer);
	}

	// 2) Personagem do jogador no spawn do Guerreiro.
	ABalduboxGridCharacter* PlayerCharacter = Cast<ABalduboxGridCharacter>(PC->GetPawn());
	if (PlayerCharacter == nullptr)
	{
		for (TActorIterator<ABalduboxGridCharacter> It(World); It; ++It)
		{
			PlayerCharacter = *It;
			break;
		}
	}
	if (PlayerCharacter == nullptr && GridActor.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector SpawnLocation = GridActor->GridToWorld(GridActor->SpawnInfo(rulescore::EArenaSpawn::Warrior).Coord);
		PlayerCharacter = World->SpawnActor<ABalduboxGridCharacter>(ABalduboxGridCharacter::StaticClass(),
			SpawnLocation, FRotator::ZeroRotator, Params);
	}
	if (PlayerCharacter != nullptr)
	{
		if (PC->GetPawn() != PlayerCharacter)
		{
			if (PC->GetPawn() != nullptr)
			{
				PC->UnPossess();
			}
			PC->Possess(PlayerCharacter);
		}
		Character = PlayerCharacter;
	}

	// 3) Camera isometrica seguindo o personagem.
	if (!IsoCamera.IsValid())
	{
		for (TActorIterator<ABalduboxIsoCameraPawn> It(World); It; ++It)
		{
			IsoCamera = *It;
			break;
		}
	}
	if (!IsoCamera.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		IsoCamera = World->SpawnActor<ABalduboxIsoCameraPawn>(ABalduboxIsoCameraPawn::StaticClass(),
			FVector::ZeroVector, FRotator(-45.f, 45.f, 0.f), Params);
	}
	if (IsoCamera.IsValid())
	{
		IsoCamera->SetFollowTarget(PlayerCharacter);
		if (PC->GetViewTarget() != IsoCamera.Get())
		{
			PC->SetViewTarget(IsoCamera.Get());
		}
	}

	// 4) Cursor visivel para o hover/preview (WASD continua funcionando).
	PC->bShowMouseCursor = true;
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	PC->SetInputMode(InputMode);

	if (PlayerCharacter != nullptr && GridActor.IsValid())
	{
		bArenaReady = true;
		const rulescore::FGridCoord Coord = PlayerCharacter->GetGridCoord();
		UE_LOG(LogTemp, Display,
			TEXT("[Baldubox] Arena pronta: grid %dx%d, personagem em (%d,%d), camera isometrica ativa."),
			GridActor->GetGrid().Width(), GridActor->GetGrid().Height(), Coord.X, Coord.Y);
	}
}

void ABalduboxGameMode::ResetSurfaceLayerFromGrid()
{
	if (!GridActor.IsValid() || GridActor->GetGrid().Width() <= 0)
	{
		return;
	}
	SurfaceLayer.InitFromMap(GridActor->GetGrid());
	bSurfacesInitialized = true;
	GridActor->SetEncounterSurfaces(&SurfaceLayer);
}
