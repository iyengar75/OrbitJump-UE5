@echo off
REM Fallback import method using UE5 ImportAssets commandlet
REM Use this if Python scripting doesn't work

SET UE_EDITOR="C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
SET PROJECT="C:\Users\TPOTMedXR\Documents\UE5\OrbitJump_UE5\OrbitJump.uproject"
SET CONTENT="C:\Users\TPOTMedXR\Documents\UE5\OrbitJump_UE5\Content"

echo ============================================
echo OrbitJump UE5 Commandlet-Based Import
echo ============================================

REM Import meshes
echo [1/4] Importing Meshes...
for /R "%CONTENT%\Meshes" %%f in (*.fbx *.FBX *.obj *.OBJ) do (
    echo   Importing: %%~nxf
    %UE_EDITOR% %PROJECT% -run=ImportAssets -source="%%f" -dest="/Game/Meshes" -nosave -unattended 2>nul
)

REM Import textures
echo [2/4] Importing Textures...
for /R "%CONTENT%\Textures" %%f in (*.png *.tif *.tiff *.exr *.tga *.jpg *.jpeg) do (
    echo   Importing: %%~nxf
    %UE_EDITOR% %PROJECT% -run=ImportAssets -source="%%f" -dest="/Game/Textures" -nosave -unattended 2>nul
)

REM Import audio
echo [3/4] Importing Audio...
for /R "%CONTENT%\Audio" %%f in (*.wav) do (
    echo   Importing: %%~nxf
    %UE_EDITOR% %PROJECT% -run=ImportAssets -source="%%f" -dest="/Game/Audio" -nosave -unattended 2>nul
)

REM Save all
echo [4/4] Saving all packages...
%UE_EDITOR% %PROJECT% -run=ResavePackages -PROJECTONLY -unattended -nopause

echo ============================================
echo Import complete!
echo ============================================
pause
