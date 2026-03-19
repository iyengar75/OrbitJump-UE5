// PlanetActor.cpp
#include "PlanetActor.h"
#include "AsteroidPawn.h"
#include "RubbleActor.h"
#include "OrbitJumpGameMode.h"
#include "EndlessGenerationSubsystem.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"

APlanetActor::APlanetActor()
{
	PrimaryActorTick.bCanEverTick = true;

	// Root scene component
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// Visual mesh
	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(RootComponent);
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Trigger sphere for capture
	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	TriggerSphere->SetupAttachment(RootComponent);
	TriggerSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	TriggerSphere->SetGenerateOverlapEvents(true);
	TriggerSphere->SetSphereRadius(CaptureDistance);

	// Procedural orbit ring
	OrbitRingMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("OrbitRingMesh"));
	OrbitRingMesh->SetupAttachment(RootComponent);
	OrbitRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APlanetActor::BeginPlay()
{
	Super::BeginPlay();

	InitialRotation = GetActorRotation();
	OriginalOrbitPlane = OrbitPlane;

	// Bind overlap
	TriggerSphere->OnComponentBeginOverlap.AddDynamic(this, &APlanetActor::OnOverlapBegin);

	// Sync collider size to visual sphere
	SyncColliderToVisualSphere();

	// Generate orbit ring visuals
	if (!bNoLineRenderer)
	{
		GenerateOrbitRing();
	}

	UE_LOG(LogTemp, Log, TEXT("[PlanetActor] %s initialized | Radius=%.1f | Speed=%.1f"),
		*GetName(), OrbitRadius, OrbitSpeed);
}

void APlanetActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Check if endless generation is in progress
	UEndlessGenerationSubsystem* GenSys = GetWorld()->GetSubsystem<UEndlessGenerationSubsystem>();
	const bool bGenSpawning = GenSys && GenSys->bIsSpawning;

	// Hide ring during spawning
	if (OrbitRingMesh)
	{
		OrbitRingMesh->SetVisibility(!bGenSpawning);
	}

	// Rotate all orbiting objects
	RotateOrbitingObjects(DeltaTime);

	// Try orbit intersection swap
	if (!bIsTransitioning && !bGenSpawning)
	{
		const float CurrentTime = GetWorld()->GetTimeSeconds();
		if (CurrentTime - LastTransitionTime >= TransitionCooldown)
		{
			TryOrbitIntersectionSwap();
		}
	}
}

// ------------------------------------------------------------------
// IPooledObject
// ------------------------------------------------------------------

void APlanetActor::OnObjectSpawn()
{
	SetActorRotation(InitialRotation);
	OrbitPlane = OriginalOrbitPlane;
	SyncColliderToVisualSphere();
	if (!bNoLineRenderer)
	{
		GenerateOrbitRing();
	}
}

// ------------------------------------------------------------------
// Public API
// ------------------------------------------------------------------

FVector APlanetActor::GetLocalAxis() const
{
	return OrbitJumpHelpers::GetLocalAxis(OrbitPlane);
}

float APlanetActor::GetMaxLossyScale() const
{
	const FVector Scale = GetActorScale3D();
	return FMath::Max3(Scale.X, Scale.Y, Scale.Z);
}

float APlanetActor::GetEffectiveOrbitRadius() const
{
	return OrbitRadius * GetMaxLossyScale();
}

void APlanetActor::ReleaseAsteroid(AAsteroidPawn* Asteroid)
{
	if (OrbitingObjects.Remove(Asteroid) > 0)
	{
		Asteroid->Release();
	}
}

void APlanetActor::ReleaseRubble(ARubbleActor* Rubble)
{
	if (OrbitingObjects.Remove(Rubble) > 0)
	{
		Rubble->Release();
	}
}

// ------------------------------------------------------------------
// Overlap
// ------------------------------------------------------------------

void APlanetActor::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	TryCaptureFromTrigger(OtherActor);
}

void APlanetActor::TryCaptureFromTrigger(AActor* OtherActor)
{
	if (!bCanCapture) return;
	if (!OtherActor) return;

	// Try rubble
	if (ARubbleActor* Rubble = Cast<ARubbleActor>(OtherActor))
	{
		if (!Rubble->IsOrbiting())
		{
			CaptureOrbitingObject(Rubble);
		}
		return;
	}

	// Try asteroid
	if (AAsteroidPawn* Asteroid = Cast<AAsteroidPawn>(OtherActor))
	{
		UE_LOG(LogTemp, Log, TEXT("[Planet %s] Asteroid detected | IsOrbiting=%d | Immunity=%.2f | canCapture=%d"),
			*GetName(), Asteroid->IsOrbiting(), Asteroid->GetCaptureImmunityTimer(), bCanCapture);

		if (!Asteroid->IsOrbiting() && Asteroid->GetCaptureImmunityTimer() <= 0.0f)
		{
			CaptureOrbitingObject(Asteroid);

			if (bGenerateNewPlanetsOnCapture)
			{
				OnGenerationNeeded.Broadcast();

				// Also notify endless generation subsystem
				if (UEndlessGenerationSubsystem* GenSys = GetWorld()->GetSubsystem<UEndlessGenerationSubsystem>())
				{
					GenSys->HandleGenerationNeeded(this);
				}
			}

			// Award score via game mode
			if (AOrbitJumpGameMode* GM = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this)))
			{
				GM->AddPlanetScore();
			}

			OnPlanetCapturedAsteroid.Broadcast(this);
		}
	}
}

void APlanetActor::CaptureOrbitingObject(AActor* Obj)
{
	const FVector Axis = GetActorTransform().TransformVectorNoScale(GetLocalAxis());
	const FVector Dir = Obj->GetActorLocation() - GetActorLocation();
	FVector Projected = FVector::VectorPlaneProject(Dir, Axis).GetSafeNormal() * GetEffectiveOrbitRadius();
	Obj->SetActorLocation(GetActorLocation() + Projected);

	OrbitingObjects.Add(Obj);

	// Call Capture on the interface
	if (IOrbitingObject* Orbitable = Cast<IOrbitingObject>(Obj))
	{
		Orbitable->Capture(this);
	}

	UE_LOG(LogTemp, Log, TEXT("[Planet] Captured %s on %s"), *Obj->GetName(), *GetName());
}

// ------------------------------------------------------------------
// Orbit Rotation
// ------------------------------------------------------------------

void APlanetActor::RotateOrbitingObjects(float DeltaTime)
{
	if (OrbitingObjects.Num() == 0) return;

	const FVector Axis = GetActorTransform().TransformVectorNoScale(GetLocalAxis());
	const float Direction = bCounterClockwise ? -1.0f : 1.0f;

	for (int32 i = OrbitingObjects.Num() - 1; i >= 0; --i)
	{
		AActor* Obj = OrbitingObjects[i];
		if (!Obj || !IsValid(Obj))
		{
			OrbitingObjects.RemoveAt(i);
			continue;
		}

		// Handle asteroid transition
		if (bIsTransitioning)
		{
			if (AAsteroidPawn* Asteroid = Cast<AAsteroidPawn>(Obj))
			{
				HandleAsteroidTransition(Asteroid, Axis, DeltaTime);
				continue;
			}
		}

		// RotateAround equivalent: rotate position around planet center
		const float AngleDeg = OrbitSpeed * Direction * DeltaTime;
		const FQuat RotQuat = FQuat(Axis, FMath::DegreesToRadians(AngleDeg));

		FVector ObjOffset = Obj->GetActorLocation() - GetActorLocation();
		ObjOffset = RotQuat.RotateVector(ObjOffset);

		// Project back onto orbit plane and normalize to orbit radius
		FVector Projected = FVector::VectorPlaneProject(ObjOffset, Axis);
		if (Projected.SizeSquared() > 0.01f)
		{
			Projected = Projected.GetSafeNormal() * GetEffectiveOrbitRadius();
		}

		Obj->SetActorLocation(GetActorLocation() + Projected);
	}
}

// ------------------------------------------------------------------
// Orbit Transition
// ------------------------------------------------------------------

void APlanetActor::HandleAsteroidTransition(AAsteroidPawn* Asteroid, const FVector& Axis, float DeltaTime)
{
	TransitionProgress += DeltaTime / TransitionDuration;

	if (TransitionProgress >= 1.0f)
	{
		TransitionProgress = 1.0f;
		bIsTransitioning = false;

		// Snap to target planet orbit
		const FVector PlanetAxis = TargetPlanet->GetActorTransform().TransformVectorNoScale(TargetPlanet->GetLocalAxis());
		FVector ToObj = Asteroid->GetActorLocation() - TargetPlanet->GetActorLocation();
		FVector Projected = FVector::VectorPlaneProject(ToObj, PlanetAxis);
		if (Projected.SizeSquared() > 1.0f)
		{
			Asteroid->SetActorLocation(TargetPlanet->GetActorLocation() + Projected.GetSafeNormal() * TargetPlanet->GetEffectiveOrbitRadius());
		}

		// Transfer ownership
		TargetPlanet->OrbitingObjects.Add(Asteroid);
		OrbitingObjects.Remove(Asteroid);
		Asteroid->Capture(TargetPlanet);

		TargetPlanet->LastTransitionTime = GetWorld()->GetTimeSeconds();
		LastTransitionTime = GetWorld()->GetTimeSeconds();
		return;
	}

	// Interpolate toward target orbit
	FVector CurrentTargetPos = GetPointOnOrbit(TargetPlanet, Asteroid->GetActorLocation());
	const float SmoothAlpha = FMath::SmoothStep(0.0f, 1.0f, TransitionProgress);
	Asteroid->SetActorLocation(FMath::Lerp(TransitionStartPos, CurrentTargetPos, SmoothAlpha));

	// Continue rotating around this planet
	const float Direction = bCounterClockwise ? -1.0f : 1.0f;
	const float AngleDeg = OrbitSpeed * Direction * DeltaTime;
	const FQuat RotQuat = FQuat(Axis, FMath::DegreesToRadians(AngleDeg));

	FVector Offset = Asteroid->GetActorLocation() - GetActorLocation();
	Offset = RotQuat.RotateVector(Offset);
	Asteroid->SetActorLocation(GetActorLocation() + Offset);
}

FVector APlanetActor::GetPointOnOrbit(APlanetActor* Planet, const FVector& CurrentPos) const
{
	const FVector PlanetAxis = Planet->GetActorTransform().TransformVectorNoScale(Planet->GetLocalAxis());
	FVector ToObj = CurrentPos - Planet->GetActorLocation();
	FVector Projected = FVector::VectorPlaneProject(ToObj, PlanetAxis);
	if (Projected.SizeSquared() < 1.0f) return CurrentPos;
	return Planet->GetActorLocation() + Projected.GetSafeNormal() * Planet->GetEffectiveOrbitRadius();
}

void APlanetActor::TryOrbitIntersectionSwap()
{
	// Find asteroid among orbiting objects
	AAsteroidPawn* Asteroid = nullptr;
	for (AActor* Obj : OrbitingObjects)
	{
		Asteroid = Cast<AAsteroidPawn>(Obj);
		if (Asteroid) break;
	}

	if (!Asteroid || bIsTransitioning) return;

	// Find all other planets
	TArray<AActor*> AllPlanets;
	UGameplayStatics::GetAllActorsOfClass(this, APlanetActor::StaticClass(), AllPlanets);

	for (AActor* Actor : AllPlanets)
	{
		APlanetActor* Other = Cast<APlanetActor>(Actor);
		if (!Other || Other == this) continue;

		const float DistCenters = FVector::Dist(GetActorLocation(), Other->GetActorLocation());
		const float SumRadii = GetEffectiveOrbitRadius() + Other->GetEffectiveOrbitRadius();
		const float DiffRadii = FMath::Abs(GetEffectiveOrbitRadius() - Other->GetEffectiveOrbitRadius());

		if (DistCenters > SumRadii || DistCenters < DiffRadii) continue;

		FVector PointOnOther = GetPointOnOrbit(Other, Asteroid->GetActorLocation());
		const float DistToOther = FVector::Dist(Asteroid->GetActorLocation(), PointOnOther);

		// Unity uses 1.3 units, convert to cm: 130
		if (DistToOther < 130.0f && FMath::FRand() < TransitionChance)
		{
			TargetPlanet = Other;
			TransitionStartPos = Asteroid->GetActorLocation();
			TransitionProgress = 0.0f;
			bIsTransitioning = true;
			return;
		}
	}
}

// ------------------------------------------------------------------
// Visual Ring
// ------------------------------------------------------------------

void APlanetActor::GenerateOrbitRing()
{
	if (!OrbitRingMesh) return;

	const int32 NumSegments = 100;
	const float Radius = GetEffectiveOrbitRadius();
	const FVector Center = FVector::ZeroVector; // Local space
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

	// Create a tube-like ring with inner and outer vertices
	const float HalfWidth = LineWidth * 0.5f;

	for (int32 i = 0; i <= NumSegments; ++i)
	{
		const float T = static_cast<float>(i) / static_cast<float>(NumSegments) * 2.0f * PI;
		const FVector Offset = (V1 * FMath::Cos(T) + V2 * FMath::Sin(T));

		// Inner vertex
		Vertices.Add(Center + Offset * (Radius - HalfWidth));
		// Outer vertex
		Vertices.Add(Center + Offset * (Radius + HalfWidth));

		Normals.Add(Axis);
		Normals.Add(Axis);

		UV0.Add(FVector2D(static_cast<float>(i) / static_cast<float>(NumSegments), 0.0f));
		UV0.Add(FVector2D(static_cast<float>(i) / static_cast<float>(NumSegments), 1.0f));

		VertexColors.Add(OrbitColor);
		VertexColors.Add(OrbitColor);
	}

	// Build triangles
	for (int32 i = 0; i < NumSegments; ++i)
	{
		const int32 BaseIdx = i * 2;

		// First triangle
		Triangles.Add(BaseIdx);
		Triangles.Add(BaseIdx + 2);
		Triangles.Add(BaseIdx + 1);

		// Second triangle
		Triangles.Add(BaseIdx + 1);
		Triangles.Add(BaseIdx + 2);
		Triangles.Add(BaseIdx + 3);
	}

	OrbitRingMesh->ClearAllMeshSections();
	OrbitRingMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UV0, VertexColors, TArray<FProcMeshTangent>(), false);
}

void APlanetActor::SyncColliderToVisualSphere()
{
	if (!TriggerSphere) return;

	if (VisualMesh && VisualMesh->GetStaticMesh())
	{
		// Get the bounds of the visual mesh
		const FBoxSphereBounds Bounds = VisualMesh->CalcBounds(VisualMesh->GetComponentTransform());
		VisualWorldRadius = Bounds.SphereRadius;
	}
	else
	{
		VisualWorldRadius = GetEffectiveOrbitRadius();
	}

	// Set trigger radius to 115% of visual radius (matching Unity code)
	TriggerSphere->SetSphereRadius(VisualWorldRadius * 1.15f / GetMaxLossyScale());
}
