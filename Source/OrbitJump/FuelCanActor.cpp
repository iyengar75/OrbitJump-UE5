// FuelCanActor.cpp
#include "FuelCanActor.h"
#include "AsteroidPawn.h"
#include "OrbitJumpGameMode.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"

AFuelCanActor::AFuelCanActor()
{
	// Inherits everything from ARubbleActor
}

void AFuelCanActor::BeginPlay()
{
	Super::BeginPlay();

	// Rebind the overlap to ensure our override is called.
	// The parent ARubbleActor binds OnCollisionOverlapBegin in its BeginPlay.
	// Since dynamic delegates resolve by UFUNCTION name on the target object,
	// and our override shares the same name, the parent's binding should
	// already dispatch to our override. But to be safe, we remove and re-add.
	if (CollisionSphere)
	{
		CollisionSphere->OnComponentBeginOverlap.RemoveDynamic(this, &ARubbleActor::OnCollisionOverlapBegin);
		CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AFuelCanActor::OnCollisionOverlapBegin);
	}

	UE_LOG(LogTemp, Log, TEXT("[FuelCan] %s initialized"), *GetName());
}

void AFuelCanActor::OnCollisionOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor) return;

	AAsteroidPawn* Asteroid = Cast<AAsteroidPawn>(OtherActor);
	if (!Asteroid) return;

	UE_LOG(LogTemp, Log, TEXT("[FuelCan] Collected by asteroid"));

	// Add fuel via game mode (Unity FuelCan adds +1 tap on collision)
	if (AOrbitJumpGameMode* GM = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->AddFuel(1);
	}

	// Deactivate self (return to pool)
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
}
