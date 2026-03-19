// OrbitJumpSaveGame.cpp
#include "OrbitJumpSaveGame.h"

const FString UOrbitJumpSaveGame::SaveSlotName = TEXT("OrbitJumpSave");
const int32 UOrbitJumpSaveGame::UserIndex = 0;

UOrbitJumpSaveGame::UOrbitJumpSaveGame()
	: HighScore(0)
	, SFXVolume(0.3f)
	, MusicVolume(1.0f)
	, bCameraShakeEnabled(true)
{
}
