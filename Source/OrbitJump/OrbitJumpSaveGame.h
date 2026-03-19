// OrbitJumpSaveGame.h — Persistent save data for OrbitJump
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "OrbitJumpSaveGame.generated.h"

/**
 * Persists player settings and high score across sessions.
 * Mirrors Unity's PlayerPrefs usage in ScoreUI / SettingMenu.
 */
UCLASS(BlueprintType)
class ORBITJUMP_API UOrbitJumpSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UOrbitJumpSaveGame();

	// ------------------------------------------------------------------
	// Score
	// ------------------------------------------------------------------

	/** All-time highest score. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Score")
	int32 HighScore;

	// ------------------------------------------------------------------
	// Audio
	// ------------------------------------------------------------------

	/** SFX volume (0-1).  Default mirrors Unity SettingMenu vfxVolume = 0.3. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SFXVolume;

	/** Music volume (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MusicVolume;

	// ------------------------------------------------------------------
	// Settings
	// ------------------------------------------------------------------

	/** Whether camera shake is enabled on game-over. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	bool bCameraShakeEnabled;

	// ------------------------------------------------------------------
	// Slot name constant
	// ------------------------------------------------------------------

	/** Default save slot name used across the project. */
	static const FString SaveSlotName;

	/** User index for save game. */
	static const int32 UserIndex;
};
