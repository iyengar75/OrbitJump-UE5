// CameraShakeEffect.h — Simple camera shake triggered on game-over
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CameraShakeEffect.generated.h"

/**
 * Applies a random-offset camera shake when triggered (typically on game-over).
 *
 * Attach to the camera actor or the player controller.  On TriggerShake()
 * the owning actor's root component is offset by a random vector each tick
 * for ShakeTime seconds, then snapped back to the original position.
 *
 * This is a lightweight code-driven shake.  For a more cinematic approach,
 * consider using UE's built-in UCameraShakeBase subclass and calling
 * PlayerCameraManager->StartCameraShake().  This component exists to match
 * the exact Unity CameraShake.cs behaviour.
 *
 * ShakeStrength is in cm (Unity 0.3 * 100 = 30 cm).
 *
 * Ported from Unity CameraShake.cs.
 */
UCLASS(ClassGroup = (OrbitJump), meta = (BlueprintSpawnableComponent))
class ORBITJUMP_API UCameraShakeEffect : public UActorComponent
{
	GENERATED_BODY()

public:
	UCameraShakeEffect();

	virtual void BeginPlay() override;

	// ------------------------------------------------------------------
	// Settings
	// ------------------------------------------------------------------

	/** Maximum offset magnitude per frame (cm).  Unity 0.3 * 100. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake")
	float ShakeStrength;

	/** Total duration of the shake effect (seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shake")
	float ShakeTime;

	// ------------------------------------------------------------------
	// API
	// ------------------------------------------------------------------

	/** Start the shake effect.  Usually called from GameMode::OnGameOver. */
	UFUNCTION(BlueprintCallable, Category = "Shake")
	void TriggerShake();

	/** Immediately stop any active shake and reset position. */
	UFUNCTION(BlueprintCallable, Category = "Shake")
	void StopShake();

private:
	/** Called each timer tick while shaking. */
	void TickShake();

	/** Saved original local position of the owning actor. */
	FVector OriginalPosition;

	/** Elapsed shake time. */
	float ShakeElapsed;

	/** Whether a shake is currently active. */
	bool bIsShaking;

	/** Timer handle driving the per-frame tick. */
	FTimerHandle ShakeTimerHandle;
};
