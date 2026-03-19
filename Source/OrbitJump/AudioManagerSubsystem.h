// AudioManagerSubsystem.h — Game instance subsystem for audio management
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AudioManagerSubsystem.generated.h"

class UAudioComponent;

/**
 * Manages music playback (with crossfade), SFX one-shots, and volume
 * control.  Persists across level loads as a UGameInstanceSubsystem.
 *
 * Two UAudioComponents are used for music so crossfade can smoothly
 * blend between tracks.  SFX are played as fire-and-forget via
 * UGameplayStatics::PlaySound2D with the SFX volume multiplier.
 *
 * Volume settings default to:
 *  - Music: 1.0
 *  - SFX:   0.3   (matches Unity SettingMenu vfxVolume default)
 *
 * Ported from Unity AudioManager.cs.
 */
UCLASS()
class ORBITJUMP_API UAudioManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override { return true; }

	// ------------------------------------------------------------------
	// Music
	// ------------------------------------------------------------------

	/** Play music immediately (stops any current track). */
	UFUNCTION(BlueprintCallable, Category = "Audio|Music")
	void PlayMusic(USoundBase* MusicClip);

	/** Crossfade from the current track to a new one over TransitionTime seconds. */
	UFUNCTION(BlueprintCallable, Category = "Audio|Music")
	void PlayMusicWithCrossFade(USoundBase* NewClip, float TransitionTime = 1.0f);

	/** Fade out the current music over TransitionTime, then play NewClip. */
	UFUNCTION(BlueprintCallable, Category = "Audio|Music")
	void PlayMusicWithFade(USoundBase* NewClip, float TransitionTime = 1.0f);

	/** Stop all music immediately. */
	UFUNCTION(BlueprintCallable, Category = "Audio|Music")
	void StopMusic();

	// ------------------------------------------------------------------
	// SFX
	// ------------------------------------------------------------------

	/** Play a one-shot SFX at the current SFX volume. */
	UFUNCTION(BlueprintCallable, Category = "Audio|SFX")
	void PlaySFX(USoundBase* Clip);

	// ------------------------------------------------------------------
	// Volume
	// ------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Audio|Volume")
	void SetMusicVolume(float Volume);

	UFUNCTION(BlueprintCallable, Category = "Audio|Volume")
	void SetSFXVolume(float Volume);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Audio|Volume")
	float GetSFXVolume() const { return SFXVolumeMultiplier; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Audio|Volume")
	float GetMusicVolume() const { return MusicVolumeMultiplier; }

private:
	/** Per-frame crossfade tick. */
	void TickCrossFade();

	/** Music source A (used in ping-pong crossfade). */
	UPROPERTY()
	TObjectPtr<UAudioComponent> MusicSourceA;

	/** Music source B. */
	UPROPERTY()
	TObjectPtr<UAudioComponent> MusicSourceB;

	/** Which source is currently the "active" one. */
	bool bFirstSourceIsPlaying;

	/** Master volume multipliers. */
	float MusicVolumeMultiplier;
	float SFXVolumeMultiplier;

	// Crossfade state
	bool bIsCrossFading;
	float CrossFadeTime;
	float CrossFadeElapsed;
	float CrossFadeMaxVolume;

	UPROPERTY()
	TObjectPtr<UAudioComponent> FadingOutSource;

	UPROPERTY()
	TObjectPtr<UAudioComponent> FadingInSource;

	FTimerHandle CrossFadeTimerHandle;
};
