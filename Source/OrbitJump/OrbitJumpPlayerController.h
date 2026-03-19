// OrbitJumpPlayerController.h — Player controller with Enhanced Input and 2.5D camera
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "OrbitJumpPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

/**
 * Player controller for OrbitJump.
 *
 * Responsibilities:
 *  - Apply the Enhanced Input mapping context on BeginPlay so the
 *    AAsteroidPawn receives the Jump/Touch action.
 *  - Position and orient the camera for the fixed 2.5D side-scrolling view
 *    (camera looks along -Y at the play plane at PlayPlaneY).
 *  - Handle touch input forwarding (UE's Enhanced Input touch adapter).
 *
 * The controller itself does NOT process gameplay input; that is done by
 * AAsteroidPawn::SetupPlayerInputComponent via the bound UInputAction.
 *
 * Ported from the implicit Unity input setup + camera rig.
 */
UCLASS(Blueprintable)
class ORBITJUMP_API AOrbitJumpPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AOrbitJumpPlayerController();

	virtual void BeginPlay() override;

	// ------------------------------------------------------------------
	// Input
	// ------------------------------------------------------------------

	/** Default mapping context applied on BeginPlay.  Contains Jump / Touch actions. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	/** Jump / Tap input action reference (same as AAsteroidPawn::JumpAction). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	// ------------------------------------------------------------------
	// Camera
	// ------------------------------------------------------------------

	/** Distance from the play plane along the camera's look axis (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float CameraDistance;

	/** Depth position of the fixed 2.5D play plane (cm).  Matches FIXED_Z_POSITION. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float PlayPlaneY;

	/** Camera pitch angle (degrees).  0 = looking straight along -Y. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float CameraPitch;

protected:
	/** Position and orient the camera for the 2.5D view. */
	void SetupCamera();
};
