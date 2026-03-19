// CameraShakeEffect.cpp
#include "CameraShakeEffect.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Engine/World.h"

UCameraShakeEffect::UCameraShakeEffect()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCameraShakeEffect::BeginPlay()
{
	Super::BeginPlay();

	// Cache original camera position
	if (AActor* Owner = GetOwner())
	{
		OriginalPosition = Owner->GetActorLocation();
	}

	UE_LOG(LogTemp, Log, TEXT("[CameraShake] Initialized | Strength=%.1f | Time=%.2f"), ShakeStrength, ShakeTime);
}

void UCameraShakeEffect::TriggerShake()
{
	if (bIsShaking) return;

	AActor* Owner = GetOwner();
	if (!Owner) return;

	OriginalPosition = Owner->GetActorLocation();
	ShakeElapsed = 0.0f;
	bIsShaking = true;

	// Start shake timer (~60fps tick)
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(ShakeTimerHandle,
			FTimerDelegate::CreateUObject(this, &UCameraShakeEffect::TickShake),
			0.016f, true);
	}

	UE_LOG(LogTemp, Log, TEXT("[CameraShake] Shake triggered"));
}

void UCameraShakeEffect::TickShake()
{
	if (!bIsShaking) return;

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		StopShake();
		return;
	}

	ShakeElapsed += 0.016f;

	if (ShakeElapsed >= ShakeTime)
	{
		StopShake();
		return;
	}

	// Random offset within a sphere of ShakeStrength radius
	const FVector Offset(
		FMath::RandRange(-ShakeStrength, ShakeStrength),
		FMath::RandRange(-ShakeStrength, ShakeStrength),
		FMath::RandRange(-ShakeStrength, ShakeStrength)
	);

	Owner->SetActorLocation(OriginalPosition + Offset);
}

void UCameraShakeEffect::StopShake()
{
	bIsShaking = false;

	if (AActor* Owner = GetOwner())
	{
		Owner->SetActorLocation(OriginalPosition);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShakeTimerHandle);
	}

	UE_LOG(LogTemp, Log, TEXT("[CameraShake] Shake complete"));
}
