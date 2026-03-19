// SpawnBodiesComponent.cpp
#include "SpawnBodiesComponent.h"
#include "ObjectPoolSubsystem.h"
#include "EndlessGenerationSubsystem.h"
#include "RubbleActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

USpawnBodiesComponent::USpawnBodiesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USpawnBodiesComponent::BeginPlay()
{
	Super::BeginPlay();

	PoolSubsystem = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();

	// Listen for generation events
	if (UEndlessGenerationSubsystem* GenSys = GetWorld()->GetSubsystem<UEndlessGenerationSubsystem>())
	{
		GenSys->OnObjectsSpawnStart.AddDynamic(this, &USpawnBodiesComponent::SpawnAll);
	}

	// Initial spawn
	SpawnAll();

	UE_LOG(LogTemp, Log, TEXT("[SpawnBodies] Initialized | Rubbles=%d | FuelCans=%d"), RubblesPerSpawn, FuelCansPerSpawn);
}

void USpawnBodiesComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UEndlessGenerationSubsystem* GenSys = GetWorld()->GetSubsystem<UEndlessGenerationSubsystem>())
	{
		GenSys->OnObjectsSpawnStart.RemoveDynamic(this, &USpawnBodiesComponent::SpawnAll);
	}

	Super::EndPlay(EndPlayReason);
}

// ------------------------------------------------------------------
// SpawnAll
// ------------------------------------------------------------------

void USpawnBodiesComponent::SpawnAll()
{
	if (!PoolSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[SpawnBodies] No ObjectPoolSubsystem found!"));
		return;
	}

	// Spawn rubble
	for (int32 i = 0; i < RubblesPerSpawn; ++i)
	{
		FVector SpawnPos = FindValidSpawnPosition();
		SpawnRubble(SpawnPos);
	}

	// Spawn fuel cans
	for (int32 i = 0; i < FuelCansPerSpawn; ++i)
	{
		FVector SpawnPos = FindValidSpawnPosition();
		SpawnFuelCan(SpawnPos);
	}

	UE_LOG(LogTemp, Log, TEXT("[SpawnBodies] Spawned %d rubbles and %d fuel cans"), RubblesPerSpawn, FuelCansPerSpawn);
}

// ------------------------------------------------------------------
// Position Finding
// ------------------------------------------------------------------

FVector USpawnBodiesComponent::FindValidSpawnPosition() const
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		UE_LOG(LogTemp, Error, TEXT("[SpawnBodies] No player controller found!"));
		return FVector::ZeroVector;
	}

	FVector SpawnPos = FVector::ZeroVector;

	int32 ViewportSizeX, ViewportSizeY;
	PC->GetViewportSize(ViewportSizeX, ViewportSizeY);

	for (int32 Attempt = 0; Attempt < MaxPlacementAttempts; ++Attempt)
	{
		// Random normalized screen position
		float XNorm = FMath::RandRange(ScreenEdgePadding, 1.0f - ScreenEdgePadding);
		float YNorm = FMath::RandRange(ScreenEdgePadding, 1.0f - ScreenEdgePadding);

		// Convert viewport to world
		FVector WorldLocation, WorldDirection;
		PC->DeprojectScreenPositionToWorld(
			XNorm * ViewportSizeX,
			YNorm * ViewportSizeY,
			WorldLocation, WorldDirection);

		// Project along camera direction to spawn distance
		SpawnPos = WorldLocation + WorldDirection * SpawnDistanceFromCamera;

		// Lock to the fixed Y position for 2.5D (Unity Z → UE5 Y)
		SpawnPos.Y = FixedYPosition;

		// Add some random depth variation
		SpawnPos.Y += FMath::RandRange(-200.0f, 200.0f);

		// Check for nearby obstacles using a simple sphere overlap
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(GetOwner());

		const bool bHasOverlap = GetWorld()->OverlapMultiByChannel(
			Overlaps,
			SpawnPos,
			FQuat::Identity,
			ECC_WorldStatic,
			FCollisionShape::MakeSphere(MinDistanceToOtherObjects),
			QueryParams
		);

		if (!bHasOverlap)
		{
			return SpawnPos;
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("[SpawnBodies] No valid spawn position found after %d attempts. Using last attempt."), MaxPlacementAttempts);
	return SpawnPos;
}

// ------------------------------------------------------------------
// Spawn Types
// ------------------------------------------------------------------

void USpawnBodiesComponent::SpawnRubble(const FVector& Position)
{
	AActor* RubbleObj = PoolSubsystem->SpawnFromPool(RubblePoolTag, Position, FRotator::ZeroRotator);
	if (!RubbleObj)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SpawnBodies] Failed to spawn Rubble from pool"));
	}
}

void USpawnBodiesComponent::SpawnFuelCan(const FVector& Position)
{
	AActor* FuelObj = PoolSubsystem->SpawnFromPool(FuelCanPoolTag, Position, FRotator::ZeroRotator);
	if (!FuelObj)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SpawnBodies] Failed to spawn FuelCan from pool"));
	}
}
