// FuelCanActor.h — Collectible fuel can that grants extra jumps
#pragma once

#include "CoreMinimal.h"
#include "RubbleActor.h"
#include "FuelCanActor.generated.h"

class AOrbitJumpGameMode;

/**
 * A fuel can pickup.
 *
 * Inherits all rubble behaviour (tumble, drift, orbit, off-camera disable)
 * but overrides the collision response: instead of triggering game-over it
 * adds fuel via AOrbitJumpGameMode::AddFuel(1) and deactivates itself.
 *
 * In Unity the FuelCan called tapCounter.Tap() which effectively added +1
 * fuel.  Here we call GameMode->AddFuel(1) and broadcast FOnFuelCollected.
 *
 * Ported from Unity FuelCan.cs (which extends Rubble).
 */
UCLASS(Blueprintable)
class ORBITJUMP_API AFuelCanActor : public ARubbleActor
{
	GENERATED_BODY()

public:
	AFuelCanActor();

	// ------------------------------------------------------------------
	// Events
	// ------------------------------------------------------------------

	/** Fired when this fuel can is collected. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnFuelCollected OnFuelCollected;

protected:
	virtual void BeginPlay() override;

	/**
	 * Override rubble collision: collect fuel instead of killing the player.
	 * - Broadcasts OnTouchedEvent (inherited from ARubbleActor) for SFX etc.
	 * - Adds fuel via AOrbitJumpGameMode::AddFuel(1).
	 * - Broadcasts OnFuelCollected.
	 * - Deactivates the actor (SetActorHiddenInGame + SetActorEnableCollision).
	 */
	virtual void OnCollisionOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult) override;

private:
	/** Cached game mode reference. */
	UPROPERTY()
	TObjectPtr<AOrbitJumpGameMode> GameModeRef;
};
