// EndlessGenerationSubsystem.cpp
#include "EndlessGenerationSubsystem.h"
#include "ObjectPoolSubsystem.h"
#include "PlanetActor.h"
#include "Engine/World.h"
#include "TimerManager.h"

// Static formation names (mirror Unity FormationNames array)
const TArray<FName> UEndlessGenerationSubsystem::FormationNames = {
	TEXT("Planets_Formation1"),
	TEXT("Planets_Formation2"),
	TEXT("Planets_Formation3"),
	TEXT("Planets_Formation4"),
	TEXT("Planets_Formation5"),
	TEXT("Planets_Formation6"),
	TEXT("Planets_Formation7")
};

const FName UEndlessGenerationSubsystem::DestinationPlanetName = TEXT("Egypt_Planet");

void UEndlessGenerationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	PoolSubsystem = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();

	UE_LOG(LogTemp, Log, TEXT("[EndlessGeneration] Subsystem initialized"));
}

void UEndlessGenerationSubsystem::Deinitialize()
{
	// Clear timer
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(SlideTickHandle);
	}

	ActiveFormations.Empty();
	ActiveDestinationPlanets.Empty();
	ActiveSlides.Empty();

	Super::Deinitialize();
}

// ------------------------------------------------------------------
// Initial Setup
// ------------------------------------------------------------------

void UEndlessGenerationSubsystem::SpawnInitialSetup()
{
	if (!PoolSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[EndlessGeneration] No ObjectPoolSubsystem found!"));
		return;
	}

	// Spawn initial formation
	const FName FormationTag = GetRandomFormationName();
	AActor* InitialFormation = PoolSubsystem->SpawnFromPool(FormationTag, BaseSpawnPos, FRotator::ZeroRotator);

	if (InitialFormation)
	{
		ActiveFormations.Add(InitialFormation);
	}

	// Spawn destination planet above the formation
	FVector EgyptStartPos = BaseSpawnPos + FVector(0.0f, 0.0f, DestPlanetSpawnOffsetZ);
	AActor* Egypt = PoolSubsystem->SpawnFromPool(DestinationPlanetName, EgyptStartPos, FRotator::ZeroRotator);

	if (Egypt)
	{
		ActiveDestinationPlanets.Add(Egypt);

		// Slide destination planet up to its high position
		FSlideAnim Anim;
		Anim.Target = Egypt;
		Anim.StartPos = EgyptStartPos;
		Anim.EndPos = DestPlanetPosHigh;
		Anim.Duration = MoveDistance / OrbitJumpConstants::MOVE_SPEED;
		Anim.Elapsed = 0.0f;
		Anim.bDeactivateOnComplete = false;
		ActiveSlides.Add(Anim);

		// Start ticking slides
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(SlideTickHandle, FTimerDelegate::CreateUObject(this, &UEndlessGenerationSubsystem::TickSlideAnimations),
				0.016f, true); // ~60fps tick
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[EndlessGeneration] Initial setup complete | Formation=%s"), *FormationTag.ToString());
}

// ------------------------------------------------------------------
// Generation
// ------------------------------------------------------------------

void UEndlessGenerationSubsystem::HandleGenerationNeeded(APlanetActor* CapturingPlanet)
{
	if (!PoolSubsystem || !CapturingPlanet) return;

	SlideFormationsDown(CapturingPlanet);
}

void UEndlessGenerationSubsystem::SlideFormationsDown(APlanetActor* CapturingPlanet)
{
	const float MoveTime = MoveDistance / OrbitJumpConstants::MOVE_SPEED;

	// Spawn new formation
	const FVector NewFormationSpawnPos = GetNextSpawnPosition();
	const FName FormationTag = GetRandomFormationName();
	AActor* NewFormation = PoolSubsystem->SpawnFromPool(FormationTag, NewFormationSpawnPos, FRotator::ZeroRotator);

	if (NewFormation)
	{
		ActiveFormations.Add(NewFormation);
	}

	// Spawn new destination planet
	FVector NewEgyptSpawnPos = NewFormationSpawnPos + FVector(0.0f, 0.0f, DestPlanetSpawnOffsetZ);
	AActor* NewEgypt = PoolSubsystem->SpawnFromPool(DestinationPlanetName, NewEgyptSpawnPos, FRotator::ZeroRotator);

	if (NewEgypt)
	{
		NewEgypt->SetActorHiddenInGame(false);
		NewEgypt->SetActorEnableCollision(true);
		ActiveDestinationPlanets.Add(NewEgypt);
	}

	// Mark spawning
	bIsSpawning = true;
	OnObjectsSpawnStart.Broadcast();

	// Clear previous slide animations
	ActiveSlides.Empty();

	// Slide all formations down
	for (AActor* Formation : ActiveFormations)
	{
		if (!Formation) continue;

		FSlideAnim Anim;
		Anim.Target = Formation;
		Anim.StartPos = Formation->GetActorLocation();
		Anim.EndPos = Formation->GetActorLocation() + FVector(0.0f, 0.0f, -MoveDistance);
		Anim.Duration = MoveTime;
		Anim.Elapsed = 0.0f;
		Anim.bDeactivateOnComplete = false;
		ActiveSlides.Add(Anim);
	}

	// Slide new egypt to high position
	if (NewEgypt)
	{
		FSlideAnim Anim;
		Anim.Target = NewEgypt;
		Anim.StartPos = NewEgyptSpawnPos;
		Anim.EndPos = DestPlanetPosHigh;
		Anim.Duration = MoveTime;
		Anim.Elapsed = 0.0f;
		Anim.bDeactivateOnComplete = false;
		ActiveSlides.Add(Anim);
	}

	// Slide previous egypt to mid position
	if (ActiveDestinationPlanets.Num() >= 2)
	{
		AActor* PreviousEgypt = ActiveDestinationPlanets[0];
		if (PreviousEgypt)
		{
			FSlideAnim Anim;
			Anim.Target = PreviousEgypt;
			Anim.StartPos = PreviousEgypt->GetActorLocation();
			Anim.EndPos = DestPlanetPosMid;
			Anim.Duration = MoveTime;
			Anim.Elapsed = 0.0f;
			Anim.bDeactivateOnComplete = false;
			ActiveSlides.Add(Anim);
		}
	}

	// Slide capturing planet to active position
	{
		FSlideAnim Anim;
		Anim.Target = CapturingPlanet;
		Anim.StartPos = CapturingPlanet->GetActorLocation();
		Anim.EndPos = ActivePlanetPos;
		Anim.Duration = MoveTime;
		Anim.Elapsed = 0.0f;
		Anim.bDeactivateOnComplete = false;
		ActiveSlides.Add(Anim);
	}

	// Deactivate oldest formation
	if (ActiveFormations.Num() >= 2)
	{
		AActor* Oldest = ActiveFormations[0];
		if (Oldest)
		{
			FSlideAnim Anim;
			Anim.Target = Oldest;
			Anim.StartPos = Oldest->GetActorLocation();
			Anim.EndPos = Oldest->GetActorLocation() + FVector(0.0f, 0.0f, -MoveDistance * 2.0f);
			Anim.Duration = MoveTime * 0.8f;
			Anim.Elapsed = 0.0f;
			Anim.bDeactivateOnComplete = true;
			ActiveSlides.Add(Anim);
		}
	}

	// Clean up destination planet list
	while (ActiveDestinationPlanets.Num() > 2)
	{
		ActiveDestinationPlanets.RemoveAt(0);
	}

	// Store slide duration for completion tracking
	SlideDuration = MoveTime;
	SlideElapsed = 0.0f;

	// Start tick timer if not already running
	if (UWorld* World = GetWorld())
	{
		if (!SlideTickHandle.IsValid())
		{
			World->GetTimerManager().SetTimer(SlideTickHandle,
				FTimerDelegate::CreateUObject(this, &UEndlessGenerationSubsystem::TickSlideAnimations),
				0.016f, true);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[EndlessGeneration] Generation triggered | Formations=%d"), ActiveFormations.Num());
}

// ------------------------------------------------------------------
// Slide Animation Tick
// ------------------------------------------------------------------

void UEndlessGenerationSubsystem::TickSlideAnimations()
{
	const float DeltaTime = 0.016f; // Fixed ~60fps tick
	bool bAnyActive = false;

	for (int32 i = ActiveSlides.Num() - 1; i >= 0; --i)
	{
		FSlideAnim& Anim = ActiveSlides[i];
		if (!Anim.Target || !IsValid(Anim.Target))
		{
			ActiveSlides.RemoveAt(i);
			continue;
		}

		Anim.Elapsed += DeltaTime;
		const float Alpha = FMath::Clamp(Anim.Elapsed / Anim.Duration, 0.0f, 1.0f);

		// Linear interpolation (matching Unity LeanTweenType.linear)
		Anim.Target->SetActorLocation(FMath::Lerp(Anim.StartPos, Anim.EndPos, Alpha));

		if (Alpha >= 1.0f)
		{
			if (Anim.bDeactivateOnComplete)
			{
				Anim.Target->SetActorHiddenInGame(true);
				Anim.Target->SetActorEnableCollision(false);

				// Remove from active formations
				ActiveFormations.Remove(Anim.Target);
			}

			ActiveSlides.RemoveAt(i);
		}
		else
		{
			bAnyActive = true;
		}
	}

	// Track overall slide completion for spawning state
	if (bIsSpawning)
	{
		SlideElapsed += DeltaTime;
		if (SlideElapsed >= SlideDuration)
		{
			OnSlideComplete();
		}
	}

	// Stop timer when no more animations
	if (!bAnyActive && ActiveSlides.Num() == 0 && !bIsSpawning)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(SlideTickHandle);
		}
	}
}

void UEndlessGenerationSubsystem::OnSlideComplete()
{
	bIsSpawning = false;
	OnObjectsSpawnEnd.Broadcast();

	UE_LOG(LogTemp, Log, TEXT("[EndlessGeneration] Slide complete, spawning done"));
}

// ------------------------------------------------------------------
// Helpers
// ------------------------------------------------------------------

FName UEndlessGenerationSubsystem::GetRandomFormationName() const
{
	const int32 Index = FMath::RandRange(0, FormationNames.Num() - 1);
	return FormationNames[Index];
}

FVector UEndlessGenerationSubsystem::GetNextSpawnPosition() const
{
	if (ActiveFormations.Num() == 0)
	{
		return BaseSpawnPos;
	}

	float HighestZ = -TNumericLimits<float>::Max();
	for (const AActor* F : ActiveFormations)
	{
		if (F && F->GetActorLocation().Z > HighestZ)
		{
			HighestZ = F->GetActorLocation().Z;
		}
	}

	return FVector(BaseSpawnPos.X, BaseSpawnPos.Y, HighestZ + MoveDistance);
}
