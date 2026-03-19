// AsteroidPawn.cpp
#include "AsteroidPawn.h"
#include "PlanetActor.h"
#include "OrbitJumpGameMode.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

AAsteroidPawn::AAsteroidPawn()
	: JumpSpeed(1500.0f)          // Unity 15 * 100
	, ReleaseCooldown(0.4f)
	, CaptureImmunityAfterRelease(0.08f)
	, MinYPosition(-643.0f)       // Unity -6.43 * 100
	, ResetPosition(FVector::ZeroVector)
	, OutsideThreshold(10.0f)
	, Velocity(FVector::ZeroVector)
	, CooldownTimer(0.0f)
	, CaptureImmunityTimer(0.0f)
	, TimeOutsideCamera(0.0f)
	, bHasTriggeredOffScreen(false)
{
	PrimaryActorTick.bCanEverTick = true;

	// Collision sphere (root)
	SphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("SphereCollision"));
	SphereCollision->SetSphereRadius(50.0f);
	SphereCollision->SetCollisionProfileName(TEXT("Pawn"));
	SphereCollision->SetSimulatePhysics(false); // We drive movement manually
	SphereCollision->SetEnableGravity(false);
	RootComponent = SphereCollision;

	// Visual mesh
	AsteroidMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AsteroidMesh"));
	AsteroidMesh->SetupAttachment(RootComponent);
	AsteroidMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Trail effect
	TrailEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TrailEffect"));
	TrailEffect->SetupAttachment(RootComponent);
	TrailEffect->SetAutoActivate(true);
}

void AAsteroidPawn::BeginPlay()
{
	Super::BeginPlay();

	// Cache game mode
	GameModeRef = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this));

	// Store initial position as reset position if not explicitly set
	if (ResetPosition.IsNearlyZero())
	{
		ResetPosition = GetActorLocation();
	}

	// Set up Enhanced Input
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (InputMappingContext)
			{
				Subsystem->AddMappingContext(InputMappingContext, 0);
			}
		}
	}

	// Reset off-screen tracking
	TimeOutsideCamera = 0.0f;
	bHasTriggeredOffScreen = false;

	UE_LOG(LogTemp, Log, TEXT("[AsteroidPawn] Initialized at %s"), *GetActorLocation().ToString());
}

void AAsteroidPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (JumpAction)
		{
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &AAsteroidPawn::HandleJumpInput);
		}
	}
}

void AAsteroidPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Count down timers
	if (CooldownTimer > 0.0f)
	{
		CooldownTimer -= DeltaTime;
	}
	if (CaptureImmunityTimer > 0.0f)
	{
		CaptureImmunityTimer -= DeltaTime;
	}

	// If free-flying (not orbiting), apply velocity manually
	if (!IsOrbiting())
	{
		FVector CurrentLocation = GetActorLocation();
		CurrentLocation += Velocity * DeltaTime;
		SetActorLocation(CurrentLocation);
	}

	// Safety reset
	HandleSafetyReset();

	// Off-screen detection
	HandleOffScreenDetection(DeltaTime);
}

// ------------------------------------------------------------------
// Jump
// ------------------------------------------------------------------

void AAsteroidPawn::HandleJumpInput()
{
	// Check game mode for fuel
	if (GameModeRef && !GameModeRef->CanJump())
	{
		return;
	}

	if (CooldownTimer > 0.0f)
	{
		return;
	}

	PerformJump();

	// Consume fuel and fire events
	if (GameModeRef)
	{
		GameModeRef->ConsumeFuel();
	}

	OnAsteroidJumped.Broadcast();
}

void AAsteroidPawn::PerformJump()
{
	if (IsOrbiting())
	{
		// Release from orbit with tangential velocity
		APlanetActor* Planet = CurrentPlanet;
		const FVector Axis = Planet->GetActorTransform().TransformVectorNoScale(Planet->GetLocalAxis());
		const FVector CenterToAsteroid = GetActorLocation() - Planet->GetActorLocation();

		const float Direction = Planet->bCounterClockwise ? -1.0f : 1.0f;

		// Orbital speed: degrees/sec → radians/sec * radius
		const float OrbitalSpeed = Planet->OrbitSpeed * (PI / 180.0f) * Planet->GetEffectiveOrbitRadius();

		FVector TangentialVelocity = FVector::CrossProduct(Axis, CenterToAsteroid).GetSafeNormal() * OrbitalSpeed * Direction;

		UE_LOG(LogTemp, Log, TEXT("[AsteroidPawn] RELEASE orbit | planet=%s | speed=%.2f | vel=%s"),
			*Planet->GetName(), OrbitalSpeed, *TangentialVelocity.ToString());

		Planet->ReleaseAsteroid(this);

		Velocity = TangentialVelocity;
		CooldownTimer = ReleaseCooldown;
		CaptureImmunityTimer = CaptureImmunityAfterRelease;
		return;
	}

	// Free jump upward (Z in UE5 = Y in Unity)
	UE_LOG(LogTemp, Log, TEXT("[AsteroidPawn] Free jump UP"));
	Velocity = FVector(0.0f, 0.0f, JumpSpeed);
}

// ------------------------------------------------------------------
// IOrbitingObject
// ------------------------------------------------------------------

void AAsteroidPawn::Capture(APlanetActor* Planet)
{
	CurrentPlanet = Planet;

	// Stop movement
	Velocity = FVector::ZeroVector;
	CaptureImmunityTimer = 0.0f;
	CooldownTimer = 0.0f;

	// Mark as loaded in game mode
	if (GameModeRef)
	{
		GameModeRef->SetLoaded(true);
	}

	UE_LOG(LogTemp, Log, TEXT("[AsteroidPawn] CAPTURED by %s"), *Planet->GetName());
}

void AAsteroidPawn::Release()
{
	CurrentPlanet = nullptr;
	CaptureImmunityTimer = CaptureImmunityAfterRelease;

	// Mark as unloaded
	if (GameModeRef)
	{
		GameModeRef->SetLoaded(false);
	}

	UE_LOG(LogTemp, Log, TEXT("[AsteroidPawn] Released"));
}

// ------------------------------------------------------------------
// Safety Reset
// ------------------------------------------------------------------

void AAsteroidPawn::HandleSafetyReset()
{
	// MinYPosition maps to Z in UE5 (Unity Y → UE5 Z)
	if (GetActorLocation().Z < MinYPosition && CaptureImmunityTimer <= 0.0f)
	{
		if (CurrentPlanet != nullptr)
		{
			// Reset back onto current orbit
			const FVector Axis = CurrentPlanet->GetActorTransform().TransformVectorNoScale(CurrentPlanet->GetLocalAxis());
			FVector ToAsteroid = GetActorLocation() - CurrentPlanet->GetActorLocation();
			FVector Projected = FVector::VectorPlaneProject(ToAsteroid, Axis);

			if (Projected.SizeSquared() < 1.0f) // < 0.01 in Unity, * 100^2 for cm
			{
				Projected = FVector::ForwardVector;
			}

			const FVector SafePos = CurrentPlanet->GetActorLocation() + Projected.GetSafeNormal() * CurrentPlanet->GetEffectiveOrbitRadius();
			SetActorLocation(SafePos);

			UE_LOG(LogTemp, Log, TEXT("[AsteroidPawn] Safety reset back onto current orbit"));
		}
		else
		{
			SetActorLocation(ResetPosition);
			UE_LOG(LogTemp, Log, TEXT("[AsteroidPawn] Safety reset to original position"));
		}

		Velocity = FVector::ZeroVector;
		CooldownTimer = 0.0f;
		CaptureImmunityTimer = 0.0f;
	}
}

// ------------------------------------------------------------------
// Off-Screen Detection
// ------------------------------------------------------------------

void AAsteroidPawn::HandleOffScreenDetection(float DeltaTime)
{
	if (!IsVisibleFromCamera())
	{
		TimeOutsideCamera += DeltaTime;
		if (TimeOutsideCamera >= OutsideThreshold && !bHasTriggeredOffScreen)
		{
			bHasTriggeredOffScreen = true;

			// Trigger game over via game mode
			if (GameModeRef)
			{
				GameModeRef->TriggerGameOver();
			}

			UE_LOG(LogTemp, Warning, TEXT("[AsteroidPawn] Off-screen too long (%.1fs)"), TimeOutsideCamera);
		}
	}
	else
	{
		TimeOutsideCamera = 0.0f;
		bHasTriggeredOffScreen = false;
	}
}

bool AAsteroidPawn::IsVisibleFromCamera() const
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return true; // Assume visible if no controller

	FVector2D ScreenPos;
	const bool bProjected = PC->ProjectWorldLocationToScreen(GetActorLocation(), ScreenPos);
	if (!bProjected) return false;

	int32 ViewportSizeX, ViewportSizeY;
	PC->GetViewportSize(ViewportSizeX, ViewportSizeY);

	// Allow some margin outside viewport
	const float Margin = 100.0f;
	return ScreenPos.X >= -Margin && ScreenPos.X <= ViewportSizeX + Margin
		&& ScreenPos.Y >= -Margin && ScreenPos.Y <= ViewportSizeY + Margin;
}

// ------------------------------------------------------------------
// Game Over Helpers
// ------------------------------------------------------------------

void AAsteroidPawn::DisableAsteroid()
{
	if (AsteroidMesh)
	{
		AsteroidMesh->SetVisibility(false);
	}
	if (SphereCollision)
	{
		SphereCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (TrailEffect)
	{
		TrailEffect->Deactivate();
	}

	// Stop all movement
	Velocity = FVector::ZeroVector;

	UE_LOG(LogTemp, Log, TEXT("[AsteroidPawn] Disabled (game over)"));
}

void AAsteroidPawn::EnableAsteroid()
{
	if (AsteroidMesh)
	{
		AsteroidMesh->SetVisibility(true);
	}
	if (SphereCollision)
	{
		SphereCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	if (TrailEffect)
	{
		TrailEffect->Activate();
	}

	TimeOutsideCamera = 0.0f;
	bHasTriggeredOffScreen = false;

	UE_LOG(LogTemp, Log, TEXT("[AsteroidPawn] Enabled"));
}
