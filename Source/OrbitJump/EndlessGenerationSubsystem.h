// EndlessGenerationSubsystem.h — Manages formation spawning and sliding
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OrbitJumpTypes.h"
#include "EndlessGenerationSubsystem.generated.h"

class UObjectPoolSubsystem;
class APlanetActor;

/**
 * Manages endless level generation.
 *
 * When the destination planet captures the asteroid:
 *  1. A new random formation is spawned above the current view.
 *  2. A new destination planet (Egypt_Planet) is spawned above that.
 *  3. All formations + destination planets slide downward.
 *  4. The oldest off-screen formation is deactivated back to the pool.
 *  5. Fuel is refilled (+2) via FOnObjectsSpawnStart.
 *
 * 7 formation types are available (Planets_Formation1..7).
 *
 * LeanTween animations from Unity are replaced with timer-driven
 * interpolation (FSlideAnim array ticked per-frame).
 *
 * Ported from Unity EndlessGenerationSystem.cs.
 */
UCLASS()
class ORBITJUMP_API UEndlessGenerationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override { return true; }

	// ------------------------------------------------------------------
	// Configuration
	// ------------------------------------------------------------------

	/** Distance to slide formations each generation (cm).  Unity 10 * 100. */
	UPROPERTY(EditAnywhere, Category = "Generation")
	float MoveDistance;

	/** Y threshold below which old formations are garbage-collected (cm). */
	UPROPERTY(EditAnywhere, Category = "Generation")
	float MinYThreshold;

	/** Destination planet spawn offset above formation (cm).  Unity 3 * 100. */
	UPROPERTY(EditAnywhere, Category = "Generation")
	float DestPlanetSpawnOffsetZ;

	// ------------------------------------------------------------------
	// Spawn positions (Unity coords * 100, with Unity Y mapped to UE Z)
	// ------------------------------------------------------------------

	UPROPERTY(EditAnywhere, Category = "Positions")
	FVector BaseSpawnPos;

	UPROPERTY(EditAnywhere, Category = "Positions")
	FVector ActivePlanetPos;

	UPROPERTY(EditAnywhere, Category = "Positions")
	FVector DestPlanetPosHigh;

	UPROPERTY(EditAnywhere, Category = "Positions")
	FVector DestPlanetPosMid;

	// ------------------------------------------------------------------
	// State
	// ------------------------------------------------------------------

	/** True while formations are mid-slide (capture & orbit rings disabled). */
	UPROPERTY(BlueprintReadOnly, Category = "State")
	bool bIsSpawning;

	// ------------------------------------------------------------------
	// Delegates
	// ------------------------------------------------------------------

	/** Fires at the start of a generation slide — GameMode listens to add fuel. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnObjectsSpawnStart OnObjectsSpawnStart;

	/** Fires when the slide completes — planets re-enable capture & orbit rings. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnObjectsSpawnEnd OnObjectsSpawnEnd;

	// ------------------------------------------------------------------
	// Public API
	// ------------------------------------------------------------------

	/** Called when a destination planet captures the asteroid. */
	void HandleGenerationNeeded(APlanetActor* CapturingPlanet);

	/** Initial setup: spawn first formation + destination planet. Call from GameMode BeginPlay. */
	void SpawnInitialSetup();

	/** 7 formation pool tag names. */
	static const TArray<FName> FormationNames;

	/** Pool tag for the destination planet. */
	static const FName DestinationPlanetName;

private:
	/** Pick a random formation tag. */
	FName GetRandomFormationName() const;

	/** Calculate where the next formation should spawn (above the highest existing one). */
	FVector GetNextSpawnPosition() const;

	/** Initiate the downward slide of all formations + destination planets. */
	void SlideFormationsDown(APlanetActor* CapturingPlanet);

	/** Called when all slide animations complete. */
	void OnSlideComplete();

	// ------------------------------------------------------------------
	// Active tracked actors
	// ------------------------------------------------------------------

	UPROPERTY()
	TArray<TObjectPtr<AActor>> ActiveFormations;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> ActiveDestinationPlanets;

	// ------------------------------------------------------------------
	// Slide animation state (replaces LeanTween)
	// ------------------------------------------------------------------

	/** Describes a single actor's slide interpolation. */
	struct FSlideAnim
	{
		AActor* Target = nullptr;
		FVector StartPos = FVector::ZeroVector;
		FVector EndPos = FVector::ZeroVector;
		float Duration = 0.0f;
		float Elapsed = 0.0f;
		/** EaseOutQuad vs linear vs EaseInQuad. */
		enum class EEaseType : uint8 { Linear, EaseOutQuad, EaseInQuad } Ease = EEaseType::Linear;
		bool bDeactivateOnComplete = false;
	};

	TArray<FSlideAnim> ActiveSlides;

	/** Total slide duration for the current generation pass. */
	float SlideDuration;

	/** Elapsed time in the current slide pass. */
	float SlideElapsed;

	/** Timer that ticks slide animations each frame. */
	FTimerHandle SlideTickHandle;

	/** Per-frame update of all active slides. */
	void TickSlideAnimations();

	// ------------------------------------------------------------------
	// Subsystem ref
	// ------------------------------------------------------------------

	UPROPERTY()
	TObjectPtr<UObjectPoolSubsystem> PoolSubsystem;
};
