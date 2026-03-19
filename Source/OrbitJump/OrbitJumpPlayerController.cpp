// OrbitJumpPlayerController.cpp
#include "OrbitJumpPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AOrbitJumpPlayerController::AOrbitJumpPlayerController()
	: CameraDistance(3000.0f)
	, PlayPlaneY(790.0f)
{
}

void AOrbitJumpPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// Add default mapping context
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	// Set up 2.5D camera
	SetupCamera();

	// Show mouse cursor for UI interaction
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableTouchEvents = true;

	UE_LOG(LogTemp, Log, TEXT("[OrbitJumpPlayerController] Initialized | CameraDistance=%.1f | PlayPlaneY=%.1f"),
		CameraDistance, PlayPlaneY);
}

void AOrbitJumpPlayerController::SetupCamera()
{
	// Position the camera to look at the 2.5D play plane from the side
	// In UE5 with our coordinate mapping:
	// - X = Unity X (horizontal)
	// - Y = Unity Z (depth/into screen) -- this is the fixed 2.5D plane
	// - Z = Unity Y (vertical/up)
	//
	// Camera looks along -Y (toward the play plane) from a distance

	FVector CameraLocation = FVector(0.0f, PlayPlaneY - CameraDistance, 0.0f);
	FRotator CameraRotation = FRotator(0.0f, 90.0f, 0.0f); // Look along +Y

	// Try to find an existing camera actor in the level
	TArray<AActor*> CameraActors;
	UGameplayStatics::GetAllActorsOfClass(this, ACameraActor::StaticClass(), CameraActors);

	if (CameraActors.Num() > 0)
	{
		// Use the first camera actor found in the level
		ACameraActor* LevelCamera = Cast<ACameraActor>(CameraActors[0]);
		if (LevelCamera)
		{
			SetViewTarget(LevelCamera);
			UE_LOG(LogTemp, Log, TEXT("[OrbitJumpPlayerController] Using level camera: %s"), *LevelCamera->GetName());
			return;
		}
	}

	// Spawn a camera actor if none exists
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACameraActor* NewCamera = GetWorld()->SpawnActor<ACameraActor>(CameraLocation, CameraRotation, SpawnParams);
	if (NewCamera)
	{
		if (UCameraComponent* CamComp = NewCamera->GetCameraComponent())
		{
			CamComp->SetProjectionMode(ECameraProjectionMode::Perspective);
			CamComp->SetFieldOfView(60.0f);
		}

		SetViewTarget(NewCamera);
		UE_LOG(LogTemp, Log, TEXT("[OrbitJumpPlayerController] Spawned 2.5D camera at %s"), *CameraLocation.ToString());
	}
}
