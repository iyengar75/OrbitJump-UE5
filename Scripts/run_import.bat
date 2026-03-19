@echo off
REM OrbitJump Asset Import - Run from Windows Command Prompt
REM This script imports all staged assets into UE5 using the editor commandlet

SET UE_EDITOR="C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
SET PROJECT="C:\Users\TPOTMedXR\Documents\UE5\OrbitJump_UE5\OrbitJump.uproject"
SET SCRIPT="C:\Users\TPOTMedXR\Documents\UE5\OrbitJump_UE5\Scripts\import_assets.py"

echo ============================================
echo OrbitJump UE5 Asset Import Pipeline
echo ============================================
echo.
echo Project: %PROJECT%
echo Editor:  %UE_EDITOR%
echo Script:  %SCRIPT%
echo.

REM Step 1: Generate project files
echo [Step 1] Generating project files...
%UE_EDITOR% %PROJECT% -run=GenerateProjectFiles -log
echo.

REM Step 2: Build the project (compile C++ code)
echo [Step 2] Building C++ code...
SET UBT="C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe"
%UBT% OrbitJumpEditor Win64 Development %PROJECT% -waitmutex
echo.

REM Step 3: Run the Python import script
echo [Step 3] Running asset import script...
%UE_EDITOR% %PROJECT% -ExecutePythonScript=%SCRIPT% -stdout -fullstdoutlogoutput -unattended -nopause
echo.

REM Step 4: Save all packages
echo [Step 4] Saving all packages...
%UE_EDITOR% %PROJECT% -run=ResavePackages -VERIFY -PROJECTONLY -unattended -nopause
echo.

echo ============================================
echo Import pipeline complete!
echo Check Tools\import_report.json for results
echo ============================================
pause
