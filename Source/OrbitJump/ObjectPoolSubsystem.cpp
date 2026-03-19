// ObjectPoolSubsystem.cpp
#include "ObjectPoolSubsystem.h"
#include "Engine/World.h"

void UObjectPoolSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UE_LOG(LogTemp, Log, TEXT("[ObjectPool] Subsystem initialized. Call InitializePool() after setting PoolDefinitions."));
}

void UObjectPoolSubsystem::Deinitialize()
{
	// Actors will be cleaned up by the world; just clear our tracking
	PoolMap.Empty();

	Super::Deinitialize();
}

// ------------------------------------------------------------------
// InitializePool
// ------------------------------------------------------------------

void UObjectPoolSubsystem::InitializePool()
{
	UWorld* World = GetWorld();
	if (!World) return;

	for (const FPoolItem& Def : PoolDefinitions)
	{
		if (!Def.ActorClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("[ObjectPool] Skipping pool '%s' — no ActorClass set"), *Def.Tag.ToString());
			continue;
		}

		TArray<AActor*>& Pool = PoolMap.FindOrAdd(Def.Tag);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		for (int32 i = 0; i < Def.PoolSize; ++i)
		{
			AActor* Actor = World->SpawnActor<AActor>(Def.ActorClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
			if (Actor)
			{
				// Deactivate
				Actor->SetActorHiddenInGame(true);
				Actor->SetActorEnableCollision(false);
				Actor->SetActorTickEnabled(false);

				Pool.Add(Actor);
			}
		}

		UE_LOG(LogTemp, Log, TEXT("[ObjectPool] Pool '%s' created with %d instances"), *Def.Tag.ToString(), Pool.Num());
	}

	UE_LOG(LogTemp, Log, TEXT("[ObjectPool] Initialized %d pools"), PoolMap.Num());
}

// ------------------------------------------------------------------
// SpawnFromPool
// ------------------------------------------------------------------

AActor* UObjectPoolSubsystem::SpawnFromPool(FName Tag, const FVector& Position, const FRotator& Rotation)
{
	TArray<AActor*>* Pool = PoolMap.Find(Tag);
	if (!Pool || Pool->Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("[ObjectPool] No pool with tag '%s' or pool is empty"), *Tag.ToString());
		return nullptr;
	}

	// Find an inactive actor, or recycle the first one
	AActor* ActorToSpawn = nullptr;

	for (AActor* Actor : *Pool)
	{
		if (Actor && Actor->IsHidden())
		{
			ActorToSpawn = Actor;
			break;
		}
	}

	// If no hidden actors, recycle the first one (circular pool)
	if (!ActorToSpawn)
	{
		ActorToSpawn = (*Pool)[0];

		// Move it to the back
		Pool->RemoveAt(0);
		Pool->Add(ActorToSpawn);
	}

	if (!ActorToSpawn) return nullptr;

	// Activate
	ActorToSpawn->SetActorLocationAndRotation(Position, FQuat(Rotation));
	ActorToSpawn->SetActorHiddenInGame(false);
	ActorToSpawn->SetActorEnableCollision(true);
	ActorToSpawn->SetActorTickEnabled(true);

	// Call IPooledObject::OnObjectSpawn if implemented
	if (IPooledObject* Pooled = Cast<IPooledObject>(ActorToSpawn))
	{
		Pooled->OnObjectSpawn();
	}

	return ActorToSpawn;
}

// ------------------------------------------------------------------
// ReturnToPool
// ------------------------------------------------------------------

void UObjectPoolSubsystem::ReturnToPool(FName Tag, AActor* Actor)
{
	if (!Actor) return;

	Actor->SetActorHiddenInGame(true);
	Actor->SetActorEnableCollision(false);
	Actor->SetActorTickEnabled(false);

	UE_LOG(LogTemp, Verbose, TEXT("[ObjectPool] Returned '%s' to pool '%s'"), *Actor->GetName(), *Tag.ToString());
}
