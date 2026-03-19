// OrbitJumpGameMode.h — Core game mode managing state, score, and fuel
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "OrbitJumpTypes.h"
#include "OrbitJumpGameMode.generated.h"

class UOrbitJumpSaveGame;

/**
 * Central game mode for OrbitJump.
 *
 * Responsibilities:
 *  - Game state (Playing / GameOver)
 *  - Score tracking with persistent high score via UOrbitJumpSaveGame
 *  - Fuel / tap system (limited jumps, refuelled each generation cycle)
 *  - Restart handling
 *
 * Ports TapCounter + ScoreUI + GameOverScreen logic from Unity into one
 * authoritative server-side class.
 */
UCLASS(Blueprintable)
class ORBITJUMP_API AOrbitJumpGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AOrbitJumpGameMode();

	virtual void BeginPlay() override;

	// ------------------------------------------------------------------
	// Game state
	// ------------------------------------------------------------------

	UPROPERTY(BlueprintReadOnly, Category = "Game State")
	EOrbitJumpGameState CurrentState;

	/** Trigger game-over from any of the 3 conditions (rubble, black hole, off-screen). */
	UFUNCTION(BlueprintCallable, Category = "Game State")
	void TriggerGameOver();

	/** Restart the current level (reload map). */
	UFUNCTION(BlueprintCallable, Category = "Game State")
	void RestartGame();

	// ------------------------------------------------------------------
	// Score
	// ------------------------------------------------------------------

	/** Points awarded per planet capture. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Score")
	int32 ScorePerPlanet;

	/** Current session score. */
	UPROPERTY(BlueprintReadOnly, Category = "Score")
	int32 CurrentScore;

	/** Persistent high score (loaded from SaveGame). */
	UPROPERTY(BlueprintReadOnly, Category = "Score")
	int32 HighScore;

	/** Called when the asteroid is captured by a planet — awards score. */
	UFUNCTION(BlueprintCallable, Category = "Score")
	void AddPlanetScore();

	// ------------------------------------------------------------------
	// Fuel / Tap system  (ports TapCounter)
	// ------------------------------------------------------------------

	/** Current fuel / tap count. */
	UPROPERTY(BlueprintReadOnly, Category = "Fuel")
	int32 TapCount;

	/** Cooldown between successive taps (seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fuel")
	float TapCooldown;

	/** Extra fuel granted per generation cycle (OnObjectsSpawnStart). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fuel")
	int32 FuelPerGeneration;

	/** Whether the asteroid is currently loaded on a planet (can jump). */
	UPROPERTY(BlueprintReadOnly, Category = "Fuel")
	bool bIsLoaded;

	/** Returns true if the player can jump right now (loaded, has fuel, cooldown elapsed). */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Fuel")
	bool CanJump() const;

	/** Consume one fuel unit on a successful jump. */
	UFUNCTION(BlueprintCallable, Category = "Fuel")
	void ConsumeFuel();

	/** Add fuel (e.g. from fuel can pickup or generation cycle). */
	UFUNCTION(BlueprintCallable, Category = "Fuel")
	void AddFuel(int32 Amount);

	/** Set the loaded flag (asteroid captured / released). */
	UFUNCTION(BlueprintCallable, Category = "Fuel")
	void SetLoaded(bool bLoaded);

	// ------------------------------------------------------------------
	// Delegates
	// ------------------------------------------------------------------

	/** Broadcast when any game-over condition fires. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnGameOver OnGameOver;

	/** Broadcast when the asteroid is captured by a planet. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnAsteroidCaptured OnAsteroidCaptured;

	/** Broadcast when fuel / tap count changes. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnTapCountChanged OnTapCountChanged;

protected:
	// ------------------------------------------------------------------
	// Save / Load
	// ------------------------------------------------------------------

	/** Load high score from disk. */
	void LoadSaveData();

	/** Persist high score to disk. */
	void SaveHighScore();

	/** Called by OnObjectsSpawnStart delegate to add FuelPerGeneration. */
	UFUNCTION()
	void HandleGenerationFuel();

private:
	/** Timestamp of the last successful tap (world seconds). */
	float LastTapTime;

	/** Initial fuel count at game start. */
	static constexpr int32 DefaultTapCount = 2;
};
