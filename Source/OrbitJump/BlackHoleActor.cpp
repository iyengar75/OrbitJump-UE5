// BlackHoleActor.cpp
#include "BlackHoleActor.h"
#include "AsteroidPawn.h"
#include "RubbleActor.h"
#include "EndlessGenerationSubsystem.h"
#include "OrbitJumpGameMode.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Curves/CurveFloat.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

// Static delegate definition
FOnBlackHoleSuckedAsteroid ABlackHoleActor::OnBlackHoleSuckedAsteroid;

ABlackHoleActor::ABlackHoleActor()
	: CaptureDistance(800.0f)
	, SuckDuration(1.0f)
	, OrbitRadius(500.0f)
	, OrbitPlane(EOrbitPlane::XY_Vertical)
	, OrbitColor(FLinearColor(1.0f, 0.0f, 1.0f, 1.0f))
	, LineWidth(30.0f)
	, Segments(100)
	, LastPosition(FVector::ZeroVector)
	, LastRotation(FRotator::ZeroRotator)
{
	PrimaryActorTick.bCanEverTick = true;

	// Root
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// Visual mesh
	BlackHoleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlackHoleMesh"));
	BlackHoleMesh->SetupAttachment(RootComponent);
	BlackHoleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Trigger sphere
	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	TriggerSphere->SetupAttachment(RootComponent);
	TriggerSphere->SetSphereRadius(CaptureDistance);
	TriggerSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	TriggerSphere->SetGenerateOverlapEvents(true);

	// Orbit ring
	OrbitRingMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("OrbitRingMesh"));
	OrbitRingMesh->SetupAttachment(RootComponent);
	OrbitRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Optional visual center (defaults to root)
	VisualCenter = nullptr;
}

void ABlackHoleActor::BeginPlay()
{
	Super::BeginPlay();

	TriggerSphere->SetSphereRadius(CaptureDistance);
	TriggerSphere->OnComponentBeginOverlap.AddDynamic(this, &ABlackHoleActor::OnTriggerOverlapBegin);

	SetupOrbitRing();

	LastPosition = GetActorLocation();
	LastRotation = GetActorRotation();

	UE_LOG(LogTemp, Log, TEXT("[BlackHole] %s initialized | CaptureDistance=%.1f"), *GetName(), CaptureDistance);
}

void ABlackHoleActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Rebuild ring if black hole moved or rotated
	if (!GetActorLocation().Equals(LastPosition, 0.1f) || !GetActorRotation().Equals(LastRotation, 0.1f))
	{
		SetupOrbitRing();
		LastPosition = GetActorLocation();
		LastRotation = GetActorRotation();
	}

	// Tick active suck animations
	for (int32 i = ActiveSucks.Num() - 1; i >= 0; --i)
	{
		FSuckState& State = ActiveSucks[i];
		if (!State.bActive || !State.Target || !IsValid(State.Target))
		{
			SuckingActors.Remove(State.Target);
			ActiveSucks.RemoveAt(i);
			continue;
		}

		State.Elapsed += DeltaTime;
		float Alpha = FMath::Clamp(State.Elapsed / State.Duration, 0.0f, 1.0f);

		// Ease-in cubic: alpha^3
		const float EasedAlpha = Alpha * Alpha * Alpha;

		// Lerp position toward center
		const FVector TargetPos = GetActorLocation();
		State.Target->SetActorLocation(FMath::Lerp(State.StartPosition, TargetPos, EasedAlpha));

		// Scale to zero
		const FVector NewScale = FMath::Lerp(State.StartScale, FVector::ZeroVector, EasedAlpha);
		State.Target->SetActorScale3D(NewScale);

		// Complete
		if (Alpha >= 1.0f)
		{
			if (State.bIsAsteroid)
			{
				OnBlackHoleSuckedAsteroid.Broadcast(State.Target);

				// Trigger game over
				if (AOrbitJumpGameMode* GM = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this)))
				{
					GM->TriggerGameOver();
				}
			}

			// Deactivate and restore scale
			State.Target->SetActorHiddenInGame(true);
			State.Target->SetActorEnableCollision(false);
			State.Target->SetActorScale3D(State.StartScale);

			SuckingActors.Remove(State.Target);
			ActiveSucks.RemoveAt(i);
		}
	}
}

// ------------------------------------------------------------------
// Overlap
// ------------------------------------------------------------------

void ABlackHoleActor::OnTriggerOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor) return;

	// Rubble
	if (ARubbleActor* Rubble = Cast<ARubbleActor>(OtherActor))
	{
		SuckObject(Rubble, false);
		return;
	}

	// Asteroid
	if (AAsteroidPawn* Asteroid = Cast<AAsteroidPawn>(OtherActor))
	{
		// Ignore during spawning transitions
		if (UEndlessGenerationSubsystem* GenSys = GetWorld()->GetSubsystem<UEndlessGenerationSubsystem>())
		{
			if (GenSys->bIsSpawning)
			{
				return;
			}
		}

		SuckObject(Asteroid, true);
	}
}

void ABlackHoleActor::SuckObject(AActor* Obj, bool bIsAsteroid)
{
	if (!Obj || Obj->IsHidden()) return;

	// Don't suck the same object twice
	if (SuckingActors.Contains(Obj)) return;
	SuckingActors.Add(Obj);

	// Disable collision on the object
	Obj->SetActorEnableCollision(false);

	// Set up suck animation state
	FSuckState NewSuck;
	NewSuck.Target = Obj;
	NewSuck.StartPosition = Obj->GetActorLocation();
	NewSuck.StartScale = Obj->GetActorScale3D();
	NewSuck.Elapsed = 0.0f;
	NewSuck.Duration = SuckDuration;
	NewSuck.bIsAsteroid = bIsAsteroid;
	NewSuck.bActive = true;

	ActiveSucks.Add(NewSuck);

	UE_LOG(LogTemp, Log, TEXT("[BlackHole] Sucking %s (isAsteroid=%d)"), *Obj->GetName(), bIsAsteroid);
}

// ------------------------------------------------------------------
// Visual Ring
// ------------------------------------------------------------------

FVector ABlackHoleActor::GetLocalAxis() const
{
	return OrbitJumpHelpers::GetLocalAxis(OrbitPlane);
}

void ABlackHoleActor::SetupOrbitRing()
{
	if (!OrbitRingMesh) return;

	const FVector Center = VisualCenter ? VisualCenter->GetRelativeLocation() : FVector::ZeroVector;
	const FVector Axis = GetLocalAxis();

	// Build perpendicular vectors
	FVector Arb = FMath::Abs(FVector::DotProduct(Axis, FVector::RightVector)) > 0.99f
		? FVector::UpVector
		: FVector::RightVector;
	FVector V1 = FVector::CrossProduct(Axis, Arb).GetSafeNormal();
	FVector V2 = FVector::CrossProduct(Axis, V1).GetSafeNormal();

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UV0;
	TArray<FLinearColor> VertexColors;

	const float HalfWidth = LineWidth * 0.5f;

	for (int32 i = 0; i <= Segments; ++i)
	{
		const float T = static_cast<float>(i) / static_cast<float>(Segments) * 2.0f * PI;
		const FVector Offset = (V1 * FMath::Cos(T) + V2 * FMath::Sin(T));

		Vertices.Add(Center + Offset * (OrbitRadius - HalfWidth));
		Vertices.Add(Center + Offset * (OrbitRadius + HalfWidth));

		Normals.Add(Axis);
		Normals.Add(Axis);

		UV0.Add(FVector2D(static_cast<float>(i) / static_cast<float>(Segments), 0.0f));
		UV0.Add(FVector2D(static_cast<float>(i) / static_cast<float>(Segments), 1.0f));

		VertexColors.Add(OrbitColor);
		VertexColors.Add(OrbitColor);
	}

	for (int32 i = 0; i < Segments; ++i)
	{
		const int32 BaseIdx = i * 2;

		Triangles.Add(BaseIdx);
		Triangles.Add(BaseIdx + 2);
		Triangles.Add(BaseIdx + 1);

		Triangles.Add(BaseIdx + 1);
		Triangles.Add(BaseIdx + 2);
		Triangles.Add(BaseIdx + 3);
	}

	OrbitRingMesh->ClearAllMeshSections();
	OrbitRingMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UV0, VertexColors, TArray<FProcMeshTangent>(), false);
}
