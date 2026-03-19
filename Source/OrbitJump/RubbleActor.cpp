// RubbleActor.cpp
#include "RubbleActor.h"
#include "PlanetActor.h"
#include "AsteroidPawn.h"
#include "OrbitJumpGameMode.h"
#include "EndlessGenerationSubsystem.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

// Static delegate definition
FOnRubbleTouchedAsteroid ARubbleActor::OnRubbleTouchedAsteroidStatic;

ARubbleActor::ARubbleActor()
	: MinReleaseInterval(30.0f)
	, MaxReleaseInterval(90.0f)
	, ReleaseChance(0.05f)
	, DisableDelay(10.0f)
	, TumbleAxes(ETumbleAxes::YZ)
	, TumbleSpeedMin(5.0f)
	, TumbleSpeedMax(20.0f)
	, DriftAxes(ETumbleAxes::YZ)
	, DriftSpeedMin(10.0f)   // Unity 0.1 * 100
	, DriftSpeedMax(50.0f)   // Unity 0.5 * 100
	, TumbleAngularVelocity(FVector::ZeroVector)
	, DriftVelocity(FVector::ZeroVector)
	, NextReleaseCheckTime(0.0f)
	, TimeSinceLastVisible(0.0f)
	, bWasVisibleLastFrame(true)
{
	PrimaryActorTick.bCanEverTick = true;

	// Collision sphere (root)
	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->SetSphereRadius(50.0f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	CollisionSphere->SetGenerateOverlapEvents(true);
	CollisionSphere->SetSimulatePhysics(false);
	CollisionSphere->SetEnableGravity(false);
	RootComponent = CollisionSphere;

	// Visual mesh
	RubbleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RubbleMesh"));
	RubbleMesh->SetupAttachment(RootComponent);
	RubbleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARubbleActor::BeginPlay()
{
	Super::BeginPlay();

	// Bind overlap for asteroid collision
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &ARubbleActor::OnCollisionOverlapBegin);

	RandomizeTumble();
	RandomizeDrift();
	ScheduleNextReleaseCheck();

	UE_LOG(LogTemp, Log, TEXT("[Rubble] %s initialized"), *GetName());
}

void ARubbleActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	HandleVisibility(DeltaTime);
	HandleAutoRelease();

	// Free-float movement (not orbiting)
	if (!IsOrbiting() && !IsHidden())
	{
		// Manual tumble rotation
		FRotator CurrentRotation = GetActorRotation();
		CurrentRotation += FRotator(
			TumbleAngularVelocity.Y * DeltaTime,  // Pitch
			TumbleAngularVelocity.Z * DeltaTime,   // Yaw
			TumbleAngularVelocity.X * DeltaTime     // Roll
		);
		SetActorRotation(CurrentRotation);

		// Manual drift
		FVector CurrentLocation = GetActorLocation();
		CurrentLocation += DriftVelocity * DeltaTime;
		SetActorLocation(CurrentLocation);
	}
}

// ------------------------------------------------------------------
// IOrbitingObject
// ------------------------------------------------------------------

void ARubbleActor::Capture(APlanetActor* Planet)
{
	CurrentPlanet = Planet;
	ScheduleNextReleaseCheck();

	UE_LOG(LogTemp, Log, TEXT("[Rubble %s] CAPTURED by %s"), *GetName(), *Planet->GetName());
}

void ARubbleActor::Release()
{
	if (CurrentPlanet)
	{
		CurrentPlanet->ReleaseRubble(this);
	}

	CurrentPlanet = nullptr;
	RandomizeTumble();
	RandomizeDrift();

	UE_LOG(LogTemp, Log, TEXT("[Rubble %s] MANUALLY RELEASED | Drift Speed: %.3f"), *GetName(), DriftVelocity.Size());
}

// ------------------------------------------------------------------
// Collision
// ------------------------------------------------------------------

void ARubbleActor::OnCollisionOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor) return;

	AAsteroidPawn* Asteroid = Cast<AAsteroidPawn>(OtherActor);
	if (!Asteroid) return;

	// Ignore during spawn transitions
	if (UEndlessGenerationSubsystem* GenSys = GetWorld()->GetSubsystem<UEndlessGenerationSubsystem>())
	{
		if (GenSys->bIsSpawning)
		{
			return;
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[Rubble] Touched by asteroid"));

	// Fire events
	OnTouchedEvent.Broadcast();
	OnRubbleTouchedAsteroidStatic.Broadcast();

	// Trigger game over
	if (AOrbitJumpGameMode* GM = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->TriggerGameOver();
	}
}

// ------------------------------------------------------------------
// Visibility
// ------------------------------------------------------------------

void ARubbleActor::HandleVisibility(float DeltaTime)
{
	const bool bIsVisible = IsVisibleFromCamera();

	if (bIsVisible)
	{
		TimeSinceLastVisible = 0.0f;
		if (IsHidden())
		{
			SetActorHiddenInGame(false);
			SetActorEnableCollision(true);
		}
		bWasVisibleLastFrame = true;
	}
	else
	{
		if (bWasVisibleLastFrame)
		{
			bWasVisibleLastFrame = false;
		}
		else
		{
			TimeSinceLastVisible += DeltaTime;
			if (TimeSinceLastVisible >= DisableDelay && !IsHidden())
			{
				SetActorHiddenInGame(true);
				SetActorEnableCollision(false);
			}
		}
	}
}

bool ARubbleActor::IsVisibleFromCamera() const
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return false;

	FVector2D ScreenPos;
	const bool bProjected = PC->ProjectWorldLocationToScreen(GetActorLocation(), ScreenPos);
	if (!bProjected) return false;

	int32 ViewportSizeX, ViewportSizeY;
	PC->GetViewportSize(ViewportSizeX, ViewportSizeY);

	const float Margin = 200.0f;
	return ScreenPos.X >= -Margin && ScreenPos.X <= ViewportSizeX + Margin
		&& ScreenPos.Y >= -Margin && ScreenPos.Y <= ViewportSizeY + Margin;
}

// ------------------------------------------------------------------
// Auto Release
// ------------------------------------------------------------------

void ARubbleActor::HandleAutoRelease()
{
	if (!IsOrbiting() || IsHidden()) return;

	const float CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentTime >= NextReleaseCheckTime)
	{
		if (FMath::FRand() < ReleaseChance)
		{
			ReleaseFromOrbitWithVelocity();
		}
		ScheduleNextReleaseCheck();
	}
}

void ARubbleActor::ScheduleNextReleaseCheck()
{
	NextReleaseCheckTime = GetWorld()->GetTimeSeconds() + FMath::RandRange(MinReleaseInterval, MaxReleaseInterval);
}

void ARubbleActor::ReleaseFromOrbitWithVelocity()
{
	if (!IsOrbiting() || !CurrentPlanet) return;

	const FVector Axis = CurrentPlanet->GetActorTransform().TransformVectorNoScale(CurrentPlanet->GetLocalAxis());
	const FVector CenterToRubble = GetActorLocation() - CurrentPlanet->GetActorLocation();
	const FVector TangentialVelocity =
		FVector::CrossProduct(Axis, CenterToRubble).GetSafeNormal() *
		(CurrentPlanet->OrbitSpeed * (PI / 180.0f) * CurrentPlanet->GetEffectiveOrbitRadius());

	CurrentPlanet->ReleaseRubble(this);
	CurrentPlanet = nullptr;

	RandomizeTumble();
	RandomizeDrift();

	UE_LOG(LogTemp, Log, TEXT("[Rubble %s] AUTO-RELEASED | Drift Speed: %.3f"), *GetName(), DriftVelocity.Size());
}

// ------------------------------------------------------------------
// Randomization
// ------------------------------------------------------------------

void ARubbleActor::RandomizeTumble()
{
	// Map Unity axes to UE5 (Unity Y→UE5 Z for vertical)
	float X = (TumbleAxes == ETumbleAxes::XY) ? FMath::RandRange(TumbleSpeedMin, TumbleSpeedMax) : 0.0f;
	float Y = FMath::RandRange(TumbleSpeedMin, TumbleSpeedMax);
	float Z = (TumbleAxes == ETumbleAxes::XZ) ? FMath::RandRange(TumbleSpeedMin, TumbleSpeedMax) : 0.0f;

	TumbleAngularVelocity = FVector(
		FMath::FRand() < 0.5f ? -X : X,
		FMath::FRand() < 0.5f ? -Y : Y,
		FMath::FRand() < 0.5f ? -Z : Z
	);
}

void ARubbleActor::RandomizeDrift()
{
	FVector Dir = FVector::ZeroVector;

	if (DriftAxes == ETumbleAxes::YZ)
	{
		// 2.5D: Drift in YZ (UE5 Y = Unity Z depth, UE5 Z = Unity Y vertical)
		Dir.Y = FMath::RandRange(-1.0f, 1.0f);
		Dir.Z = FMath::RandRange(-1.0f, 1.0f);
	}
	else // XY
	{
		Dir.X = FMath::RandRange(-1.0f, 1.0f);
		Dir.Y = FMath::RandRange(-1.0f, 1.0f);
	}

	if (Dir.SizeSquared() < 0.01f)
	{
		Dir = (DriftAxes == ETumbleAxes::YZ) ? FVector::ForwardVector : FVector::RightVector;
	}

	Dir.Normalize();
	const float Speed = FMath::RandRange(DriftSpeedMin, DriftSpeedMax);
	DriftVelocity = Dir * Speed;
}
