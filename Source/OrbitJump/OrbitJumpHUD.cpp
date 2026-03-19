// OrbitJumpHUD.cpp
#include "OrbitJumpHUD.h"
#include "OrbitJumpGameMode.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void UOrbitJumpHUD::NativeConstruct()
{
	Super::NativeConstruct();

	// Hide game over panel initially
	if (GameOverPanel)
	{
		GameOverPanel->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Bind restart button
	if (RestartButton)
	{
		RestartButton->OnClicked.AddDynamic(this, &UOrbitJumpHUD::OnRestartClicked);
	}

	// Set initial text
	if (ScoreText)
	{
		ScoreText->SetText(FText::FromString(TEXT("Score: 0")));
	}
	if (FuelText)
	{
		FuelText->SetText(FText::FromString(TEXT("Fuel: 2")));
	}

	// Bind to game mode events
	if (AOrbitJumpGameMode* GM = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->OnAsteroidCaptured.AddDynamic(this, &UOrbitJumpHUD::OnScoreUpdated);
		GM->OnTapCountChanged.AddDynamic(this, &UOrbitJumpHUD::OnFuelUpdated);
		GM->OnGameOver.AddDynamic(this, &UOrbitJumpHUD::OnGameOverTriggered);
	}

	UE_LOG(LogTemp, Log, TEXT("[OrbitJumpHUD] Constructed"));
}

void UOrbitJumpHUD::NativeDestruct()
{
	if (RestartButton)
	{
		RestartButton->OnClicked.RemoveAll(this);
	}

	// Unbind game mode events
	if (AOrbitJumpGameMode* GM = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->OnAsteroidCaptured.RemoveDynamic(this, &UOrbitJumpHUD::OnScoreUpdated);
		GM->OnTapCountChanged.RemoveDynamic(this, &UOrbitJumpHUD::OnFuelUpdated);
		GM->OnGameOver.RemoveDynamic(this, &UOrbitJumpHUD::OnGameOverTriggered);
	}

	// Clear timers
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ScorePulseHandle);
		World->GetTimerManager().ClearTimer(FuelPulseHandle);
	}

	Super::NativeDestruct();
}

// ------------------------------------------------------------------
// Score
// ------------------------------------------------------------------

void UOrbitJumpHUD::OnScoreUpdated(AActor* CapturingPlanet)
{
	if (!ScoreText) return;

	// Get actual score from game mode
	if (AOrbitJumpGameMode* GM = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		ScoreText->SetText(FText::FromString(FString::Printf(TEXT("Score: %d"), GM->CurrentScore)));
		PlayPulseAnimation(ScoreText);
	}
}

// ------------------------------------------------------------------
// Fuel
// ------------------------------------------------------------------

void UOrbitJumpHUD::OnFuelUpdated(int32 NewFuelCount)
{
	if (!FuelText) return;

	FuelText->SetText(FText::FromString(FString::Printf(TEXT("Fuel: %d"), NewFuelCount)));
	PlayPulseAnimation(FuelText);
}

// ------------------------------------------------------------------
// Game Over
// ------------------------------------------------------------------

void UOrbitJumpHUD::OnGameOverTriggered()
{
	if (GameOverPanel)
	{
		GameOverPanel->SetVisibility(ESlateVisibility::Visible);
	}

	// Get high score from game mode
	if (HighScoreText)
	{
		if (AOrbitJumpGameMode* GM = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			HighScoreText->SetText(FText::FromString(FString::Printf(TEXT("High Score: %d"), GM->HighScore)));
		}
	}
}

void UOrbitJumpHUD::HideGameOver()
{
	if (GameOverPanel)
	{
		GameOverPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

// ------------------------------------------------------------------
// Restart
// ------------------------------------------------------------------

void UOrbitJumpHUD::OnRestartClicked()
{
	if (AOrbitJumpGameMode* GM = Cast<AOrbitJumpGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->RestartGame();
	}
}

// ------------------------------------------------------------------
// Pulse Animation
// ------------------------------------------------------------------

void UOrbitJumpHUD::PlayPulseAnimation(UWidget* Target)
{
	if (!Target) return;

	// Simple scale pulse: scale up, then back to normal
	// Since UMG doesn't have direct tween support like LeanTween,
	// we use render transform scale with a timer

	const FVector2D OriginalScale(1.0f, 1.0f);
	const FVector2D PulseScaleVec(PulseScale, PulseScale);

	// Scale up immediately
	Target->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Target->SetRenderScale(PulseScaleVec);

	// Scale back down after pulse duration
	FTimerHandle& TimerHandle = (Target == ScoreText) ? ScorePulseHandle : FuelPulseHandle;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimerHandle);
		World->GetTimerManager().SetTimer(TimerHandle, [Target, OriginalScale]()
		{
			if (Target)
			{
				Target->SetRenderScale(OriginalScale);
			}
		}, PulseDuration, false);
	}
}
