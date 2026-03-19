// OrbitJumpGameMode.cpp
#include "OrbitJumpGameMode.h"
#include "OrbitJumpSaveGame.h"
#include "AsteroidPawn.h"
#include "PlanetActor.h"
#include "BlackHoleActor.h"
#include "RubbleActor.h"
#include "EndlessGenerationSubsystem.h"
#include "OrbitJumpPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AOrbitJumpGameMode::AOrbitJumpGameMode()
	: CurrentState(EOrbitJumpGameState::Playing)
	, ScorePerPlanet(10)
	, CurrentScore(0)
	, HighScore(0)
	, TapCount(DefaultTapCount)
	, TapCooldown(0.5f)
	, FuelPerGeneration(2)
	, bIsLoaded(true)
	, LastTapTime(-999.0f)
{
	// Set default pawn and controller classes (override in Blueprint)
	DefaultPawnClass = AAsteroidPawn::StaticClass();
	PlayerControllerClass = AOrbitJumpPlayerController::StaticClass();
}

void AOrbitJumpGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Load persistent high score
	LoadSaveData();

	// Reset session
	CurrentScore = 0;
	TapCount = DefaultTapCount;
	bIsLoaded = true;
	CurrentState = EOrbitJumpGameState::Playing;
	LastTapTime = -999.0f;

	// Fire initial fuel UI update (delayed one frame so listeners have time to bind)
	FTimerHandle InitHandle;
	GetWorldTimerManager().SetTimer(InitHandle, [this]()
	{
		OnTapCountChanged.Broadcast(TapCount);
	}, 0.05f, false);

	// Spawn initial formation via endless generation subsystem
	if (UEndlessGenerationSubsystem* GenSys = GetWorld()->GetSubsystem<UEndlessGenerationSubsystem>())
	{
		GenSys->SpawnInitialSetup();

		// Listen for spawn start to add fuel (delegate has no params, so use a wrapper)
		GenSys->OnObjectsSpawnStart.AddDynamic(this, &AOrbitJumpGameMode::HandleGenerationFuel);
	}

	UE_LOG(LogTemp, Log, TEXT("[OrbitJumpGameMode] BeginPlay | Fuel=%d | HighScore=%d"), TapCount, HighScore);
}

// ------------------------------------------------------------------
// Score
// ------------------------------------------------------------------

void AOrbitJumpGameMode::AddPlanetScore()
{
	if (CurrentState != EOrbitJumpGameState::Playing) return;

	CurrentScore += ScorePerPlanet;

	// Check and save high score
	if (CurrentScore > HighScore)
	{
		HighScore = CurrentScore;
		SaveHighScore();
	}

	// Broadcast for UI
	OnAsteroidCaptured.Broadcast(nullptr);

	UE_LOG(LogTemp, Log, TEXT("[OrbitJumpGameMode] Score: %d | HighScore: %d"), CurrentScore, HighScore);
}

// ------------------------------------------------------------------
// Fuel / Tap system
// ------------------------------------------------------------------

bool AOrbitJumpGameMode::CanJump() const
{
	if (CurrentState != EOrbitJumpGameState::Playing) return false;
	if (!bIsLoaded) return false;
	if (TapCount <= 0) return false;

	const float CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentTime - LastTapTime < TapCooldown) return false;

	return true;
}

void AOrbitJumpGameMode::ConsumeFuel()
{
	if (TapCount <= 0) return;

	LastTapTime = GetWorld()->GetTimeSeconds();
	TapCount--;

	OnTapCountChanged.Broadcast(TapCount);

	UE_LOG(LogTemp, Log, TEXT("[OrbitJumpGameMode] Fuel consumed. Remaining: %d"), TapCount);
}

void AOrbitJumpGameMode::AddFuel(int32 Amount)
{
	TapCount += Amount;
	OnTapCountChanged.Broadcast(TapCount);

	UE_LOG(LogTemp, Log, TEXT("[OrbitJumpGameMode] Fuel added: +%d. Total: %d"), Amount, TapCount);
}

void AOrbitJumpGameMode::SetLoaded(bool bLoaded)
{
	if (bIsLoaded == bLoaded) return;
	bIsLoaded = bLoaded;

	// When we become loaded (asteroid captured), refresh UI
	if (bIsLoaded)
	{
		OnTapCountChanged.Broadcast(TapCount);
	}
}

// ------------------------------------------------------------------
// Game Over
// ------------------------------------------------------------------

void AOrbitJumpGameMode::TriggerGameOver()
{
	if (CurrentState == EOrbitJumpGameState::GameOver) return;

	CurrentState = EOrbitJumpGameState::GameOver;

	// Save high score if beaten
	if (CurrentScore > HighScore)
	{
		HighScore = CurrentScore;
		SaveHighScore();
	}

	// Disable asteroid input and visuals
	if (AAsteroidPawn* Asteroid = Cast<AAsteroidPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Asteroid->DisableAsteroid();
	}

	// Broadcast game over
	OnGameOver.Broadcast();

	UE_LOG(LogTemp, Warning, TEXT("[OrbitJumpGameMode] GAME OVER | Score=%d | HighScore=%d"), CurrentScore, HighScore);
}

void AOrbitJumpGameMode::RestartGame()
{
	const FString CurrentLevel = GetWorld()->GetMapName();
	UGameplayStatics::OpenLevel(this, FName(*CurrentLevel), true);
}

// ------------------------------------------------------------------
// Save / Load
// ------------------------------------------------------------------

void AOrbitJumpGameMode::LoadSaveData()
{
	if (UOrbitJumpSaveGame* LoadedGame = Cast<UOrbitJumpSaveGame>(
		UGameplayStatics::LoadGameFromSlot(UOrbitJumpSaveGame::SaveSlotName, UOrbitJumpSaveGame::UserIndex)))
	{
		HighScore = LoadedGame->HighScore;
		UE_LOG(LogTemp, Log, TEXT("[OrbitJumpGameMode] Loaded HighScore: %d"), HighScore);
	}
	else
	{
		HighScore = 0;
		UE_LOG(LogTemp, Log, TEXT("[OrbitJumpGameMode] No save found. Starting fresh."));
	}
}

void AOrbitJumpGameMode::SaveHighScore()
{
	UOrbitJumpSaveGame* SaveInstance = Cast<UOrbitJumpSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UOrbitJumpSaveGame::StaticClass()));

	if (SaveInstance)
	{
		SaveInstance->HighScore = HighScore;
		UGameplayStatics::SaveGameToSlot(SaveInstance, UOrbitJumpSaveGame::SaveSlotName, UOrbitJumpSaveGame::UserIndex);
		UE_LOG(LogTemp, Log, TEXT("[OrbitJumpGameMode] Saved HighScore: %d"), HighScore);
	}
}

void AOrbitJumpGameMode::HandleGenerationFuel()
{
	AddFuel(FuelPerGeneration);
}
