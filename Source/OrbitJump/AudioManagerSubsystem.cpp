// AudioManagerSubsystem.cpp
#include "AudioManagerSubsystem.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

void UAudioManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Create two audio components for music crossfading
	// They'll be attached to the game instance's outer world actor
	UGameInstance* GI = GetGameInstance();
	if (GI)
	{
		MusicSourceA = NewObject<UAudioComponent>(GI, TEXT("MusicSourceA"));
		if (MusicSourceA)
		{
			MusicSourceA->bAutoActivate = false;
			MusicSourceA->bIsUISound = true;
			MusicSourceA->bAllowSpatialization = false;
			MusicSourceA->RegisterComponent();
		}

		MusicSourceB = NewObject<UAudioComponent>(GI, TEXT("MusicSourceB"));
		if (MusicSourceB)
		{
			MusicSourceB->bAutoActivate = false;
			MusicSourceB->bIsUISound = true;
			MusicSourceB->bAllowSpatialization = false;
			MusicSourceB->RegisterComponent();
		}
	}

	bFirstSourceIsPlaying = false;
	MusicVolumeMultiplier = 1.0f;
	SFXVolumeMultiplier = 0.3f;

	UE_LOG(LogTemp, Log, TEXT("[AudioManager] Subsystem initialized"));
}

void UAudioManagerSubsystem::Deinitialize()
{
	if (MusicSourceA)
	{
		MusicSourceA->Stop();
		MusicSourceA->DestroyComponent();
		MusicSourceA = nullptr;
	}
	if (MusicSourceB)
	{
		MusicSourceB->Stop();
		MusicSourceB->DestroyComponent();
		MusicSourceB = nullptr;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWorld* World = GI->GetWorld())
		{
			World->GetTimerManager().ClearTimer(CrossFadeTimerHandle);
		}
	}

	Super::Deinitialize();
}

// ------------------------------------------------------------------
// Music
// ------------------------------------------------------------------

void UAudioManagerSubsystem::PlayMusic(USoundBase* MusicClip)
{
	if (!MusicClip) return;

	UAudioComponent* Active = bFirstSourceIsPlaying ? MusicSourceA : MusicSourceB;
	if (!Active) return;

	Active->SetSound(MusicClip);
	Active->SetVolumeMultiplier(MusicVolumeMultiplier);
	Active->Play();

	UE_LOG(LogTemp, Log, TEXT("[AudioManager] Playing music: %s"), *MusicClip->GetName());
}

void UAudioManagerSubsystem::PlayMusicWithCrossFade(USoundBase* NewClip, float TransitionTime)
{
	if (!NewClip) return;

	UAudioComponent* Active = bFirstSourceIsPlaying ? MusicSourceA : MusicSourceB;
	UAudioComponent* Next = bFirstSourceIsPlaying ? MusicSourceB : MusicSourceA;
	bFirstSourceIsPlaying = !bFirstSourceIsPlaying;

	if (!Active || !Next) return;

	// Start new source
	Next->SetSound(NewClip);
	Next->SetVolumeMultiplier(0.0f);
	Next->Play();

	// Set up crossfade state
	FadingOutSource = Active;
	FadingInSource = Next;
	CrossFadeMaxVolume = MusicVolumeMultiplier;
	CrossFadeTime = TransitionTime;
	CrossFadeElapsed = 0.0f;
	bIsCrossFading = true;

	// Start crossfade timer
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWorld* World = GI->GetWorld())
		{
			World->GetTimerManager().ClearTimer(CrossFadeTimerHandle);
			World->GetTimerManager().SetTimer(CrossFadeTimerHandle,
				FTimerDelegate::CreateUObject(this, &UAudioManagerSubsystem::TickCrossFade),
				0.016f, true);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[AudioManager] Crossfading to: %s over %.1fs"), *NewClip->GetName(), TransitionTime);
}

void UAudioManagerSubsystem::TickCrossFade()
{
	if (!bIsCrossFading) return;

	const float DeltaTime = 0.016f;
	CrossFadeElapsed += DeltaTime;

	const float Normalized = FMath::Clamp(CrossFadeElapsed / CrossFadeTime, 0.0f, 1.0f);

	if (FadingOutSource)
	{
		FadingOutSource->SetVolumeMultiplier(CrossFadeMaxVolume * (1.0f - Normalized));
	}
	if (FadingInSource)
	{
		FadingInSource->SetVolumeMultiplier(CrossFadeMaxVolume * Normalized);
	}

	if (Normalized >= 1.0f)
	{
		if (FadingOutSource)
		{
			FadingOutSource->Stop();
		}

		bIsCrossFading = false;
		FadingOutSource = nullptr;
		FadingInSource = nullptr;

		if (UGameInstance* GI = GetGameInstance())
		{
			if (UWorld* World = GI->GetWorld())
			{
				World->GetTimerManager().ClearTimer(CrossFadeTimerHandle);
			}
		}
	}
}

// ------------------------------------------------------------------
// SFX
// ------------------------------------------------------------------

void UAudioManagerSubsystem::PlaySFX(USoundBase* Clip)
{
	if (!Clip) return;

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWorld* World = GI->GetWorld())
		{
			UGameplayStatics::PlaySound2D(World, Clip, SFXVolumeMultiplier);
		}
	}
}

// ------------------------------------------------------------------
// Volume
// ------------------------------------------------------------------

void UAudioManagerSubsystem::SetMusicVolume(float Volume)
{
	MusicVolumeMultiplier = FMath::Clamp(Volume, 0.0f, 1.0f);

	if (MusicSourceA && MusicSourceA->IsPlaying())
	{
		MusicSourceA->SetVolumeMultiplier(MusicVolumeMultiplier);
	}
	if (MusicSourceB && MusicSourceB->IsPlaying())
	{
		MusicSourceB->SetVolumeMultiplier(MusicVolumeMultiplier);
	}
}

void UAudioManagerSubsystem::SetSFXVolume(float Volume)
{
	SFXVolumeMultiplier = FMath::Clamp(Volume, 0.0f, 1.0f);
}
