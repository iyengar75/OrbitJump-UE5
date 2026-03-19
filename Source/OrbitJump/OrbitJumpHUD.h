// OrbitJumpHUD.h — Main HUD widget showing score, fuel, and game-over panel
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "OrbitJumpHUD.generated.h"

class UTextBlock;
class UButton;
class UCanvasPanel;
class UWidgetAnimation;

/**
 * Main in-game HUD widget.
 *
 * Shows:
 *  - Score text (with pulse animation on update)
 *  - Fuel / tap count text (with pulse animation on update)
 *  - High score text (shown on game-over)
 *  - Game-over overlay panel with a restart button
 *
 * Binds to AOrbitJumpGameMode delegates:
 *  - OnAsteroidCaptured  -> OnScoreUpdated()
 *  - OnTapCountChanged   -> OnFuelUpdated()
 *  - OnGameOver          -> OnGameOverTriggered()
 *
 * Pulse animations use UWidgetAnimation references created in the UMG
 * designer.  If no animation is assigned, a code-driven render-transform
 * scale tween is used as fallback.
 *
 * Ported from Unity ScoreUI.cs + TapUI.cs + GameOverScreen.cs.
 */
UCLASS(Blueprintable)
class ORBITJUMP_API UOrbitJumpHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Bind to widgets and subscribe to GameMode events. */
	virtual void NativeConstruct() override;

	/** Unsubscribe from events. */
	virtual void NativeDestruct() override;

	// ------------------------------------------------------------------
	// Widget bindings  (names must match widgets in the UMG blueprint)
	// ------------------------------------------------------------------

	/** Current score display.  Updated on each planet capture. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ScoreText;

	/** Fuel / tap count display.  Updated on each fuel change. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> FuelText;

	/** High score display (visible on game-over panel). */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HighScoreText;

	/** The game-over overlay panel (hidden during play). */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> GameOverPanel;

	/** Restart button inside the game-over panel. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RestartButton;

	// ------------------------------------------------------------------
	// Optional UMG animations (created in the widget blueprint)
	// ------------------------------------------------------------------

	/** Score pulse animation.  If nullptr, code-driven fallback is used. */
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> ScorePulseAnim;

	/** Fuel pulse animation.  If nullptr, code-driven fallback is used. */
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> FuelPulseAnim;

	// ------------------------------------------------------------------
	// Update methods (bound to GameMode delegates)
	// ------------------------------------------------------------------

	/** Called when asteroid is captured — updates score display and pulses. */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void OnScoreUpdated(AActor* CapturingPlanet);

	/** Called when fuel count changes — updates fuel display and pulses. */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void OnFuelUpdated(int32 NewFuelCount);

	/** Called on game-over — shows game-over panel and high score. */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void OnGameOverTriggered();

	/** Hide the game-over panel (for restart flow). */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void HideGameOver();

	// ------------------------------------------------------------------
	// Pulse settings (code-driven fallback)
	// ------------------------------------------------------------------

	/** Scale multiplier for the pulse effect (1.25 = 125%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pulse")
	float PulseScale;

	/** Duration of each half of the pulse (scale-up phase). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pulse")
	float PulseDuration;

private:
	/** Restart button click handler — calls GameMode::RestartGame(). */
	UFUNCTION()
	void OnRestartClicked();

	/** Code-driven scale-pulse fallback for a widget. */
	void PlayPulseAnimation(UWidget* Target);

	FTimerHandle ScorePulseHandle;
	FTimerHandle FuelPulseHandle;
};
