# OrbitJump Unity-to-UE5 Conversion Log

## Project Overview

| Field | Value |
|-------|-------|
| **Source** | Unity 6 project "OrbitJump" -- 2.5D space arcade game, URP rendering, mobile-first |
| **Target** | UE5.7 project at `C:\Users\TPOTMedXR\Documents\UE5\OrbitJump_UE5` |
| **Date** | 2026-03-19 |
| **Unity Source Files** | 762 (excluding .meta) |
| **UE5 .uasset Files Generated** | 326 |
| **C++ Files Written** | 31 (15 headers + 16 implementations) |
| **Unity C# Scripts Ported** | 20 |

---

## Tools Used

- **UnrealEditor-Cmd.exe** (UE5.7) for asset import via Python scripting
- **Python import script** (`Scripts/import_assets.py`) running inside UE5 editor
- **WSL2** for orchestration and file staging
- **No external converters needed** -- all assets were in UE5-compatible formats (FBX, OBJ, PNG, TIF, EXR, TGA, JPG, WAV, TTF)

---

## Pipeline Steps

1. **Audited** 762 Unity source files (excluding `.meta` files) to inventory convertible assets and scripts.
2. **Created UE5.7 project structure** with directories: `Source/`, `Content/`, `Config/`, `Scripts/`, `Tools/`.
3. **Wrote 31 C++ source files** (15 headers + 16 implementations) porting 20 Unity C# scripts to Unreal C++.
4. **Staged 294 raw assets** into `Content/` organized by type:
   - `Content/Meshes/` (Asteroid, Planets, PixelPlanets, Rocks, Ships, Shield, Explosives, Environment, Effects)
   - `Content/Textures/` (matching subcategories plus BlackHole, Skybox, UI)
   - `Content/Audio/SFX/`
   - `Content/Fonts/`
5. **Created Unreal Python import script** (`Scripts/import_assets.py`) to automate asset factory imports.
6. **Temporarily removed** C++ module from `.uproject` to allow the editor to load without compilation.
7. **Ran import script** via `UnrealEditor-Cmd.exe -ExecutePythonScript` in unattended mode with `-nullrhi`.
8. **326 .uasset files generated** successfully (meshes, textures, audio, fonts, materials).
9. **Restored** C++ module reference in `.uproject` for future compilation.

---

## Key Conversion Decisions

### Coordinate System
| Unity | UE5 |
|-------|-----|
| Meters | Centimeters (x100 scale factor) |
| Y-up | Z-up coordinate swap |
| Left-handed | Left-handed (same) |

### Architecture Mapping

| Unity Concept | UE5 Equivalent |
|---------------|----------------|
| Unity C# MonoBehaviour | UE5 C++ AActor / UActorComponent |
| Unity events (Action, UnityEvent) | UE5 delegates (`DECLARE_DYNAMIC_MULTICAST_DELEGATE`) |
| LeanTween animations | `FTimerHandle`-based interpolation + Timelines |
| `OnTriggerEnter` / `OnCollisionEnter` | `OnComponentBeginOverlap` / `OnComponentHit` |
| Unity LineRenderer | UE5 `UProceduralMeshComponent` |
| Unity Object Pooling (`EfficientSpawner`) | `UObjectPoolSubsystem` (`UWorldSubsystem`) |
| Unity `PlayerPrefs` | `UOrbitJumpSaveGame` (`USaveGame`) |
| Unity New Input System | UE5 Enhanced Input (`UInputAction`, `UInputMappingContext`) |
| Unity URP materials | UE5 Lit materials with proper texture channel assignment |
| Unity ShaderGraph (Black Hole) | Approximated with UE5 Fresnel + HDR emissive material |
| Unity TextMesh Pro | UE5 UMG text widgets |
| Unity Prefabs | UE5 Blueprints (planned, not yet created) |
| Unity Scenes | UE5 Levels/Maps (planned, not yet created) |
| Unity `IOrbitingObject` interface | UE5 `UInterface` with `IOrbitingObject` |
| Unity `IPooledObject` interface | UE5 `UInterface` with pooling callbacks |

### Material Conversions
- **Unity URP Lit** materials recreated as **UE5 M_Lit** materials
- Texture channels remapped: Unity _MetallicGlossMap -> UE5 Metallic/Roughness split
- Unity ShaderGraph **Black Hole** effect -> UE5 `M_BlackHole` using Fresnel node, world-position offset, and HDR emissive color
- **9 PixelPlanet materials** created programmatically with individual diffuse textures
- **M_SpaceSkybox** created for cubemap-based space background

---

## Asset Import Statistics

| Asset Type | Count | Import Method |
|------------|-------|---------------|
| Static Meshes | 57 | FBX + OBJ via `unreal.AssetToolsHelpers` |
| Textures (Texture2D) | 175 | TIF, PNG, EXR, TGA, JPG via texture factory |
| Audio (SoundWave) | 51 | WAV via sound factory |
| Fonts | 2 | TTF via font factory |
| Materials (programmatic) | 16 | Created via Python `unreal.MaterialFactoryNew` |
| Auto-generated materials (FBX) | 25+ | Generated automatically during FBX import |
| **Total .uasset files** | **326** | |

### Breakdown by Content Directory

| Directory | Count | Description |
|-----------|-------|-------------|
| Textures/Effects | 135 | Particle, environment, weapon, VFX textures |
| Audio/SFX | 51 | Sound effects (DM_CGS series + ExplosionSFX) |
| Meshes/Environment | 20 | Floor, wall, stairs, railing pieces |
| Meshes/Effects | 19 | Ellen character, candle, debris, ice, rock meshes |
| Meshes/Planets | 10 | Planet meshes (egipt, forest, havay, ice, orange, pine, skysphere) |
| Meshes/PixelPlanets | 10 | Pixel-art style planet meshes (GG, NL, RP, SE series) |
| Materials/PixelPlanets | 9 | Per-planet materials with unique diffuse textures |
| Textures/PixelPlanets | 9 | Pixel planet texture atlas images |
| Meshes/Ships | 8 | Player ships (Beamer, Cutter, Scout, Skimmer, Swirler, The_Ram, Tri-Shot, V-Shooter) |
| Textures/Ships | 7 | Ship cubemap faces + model texture |
| Textures/BlackHole | 7 | Skybox cubemap faces + black hole blob texture |
| Meshes/Rocks | 6 | Stylized rock variants (SM_Rock_01, SM_Rocks_01-05) |
| Textures/Explosives | 4 | Diffuse, normals, specular maps |
| Textures/Asteroid | 4 | Diffuse, metallic, normal, roughness (Meshy AI generated) |
| Meshes/Asteroid | 4 | Asteroid mesh + torus + auto-generated assets |
| Textures/Shield | 3 | Bump, diffuse, specular maps |
| Meshes/Shield | 3 | Shield mesh + spheres + auto-generated |
| Textures/Rocks | 2 | Base color + normal map |
| Textures/Planets | 2 | color_webgl + stars |
| Meshes/Explosives | 2 | Explosives package mesh + auto-generated material |
| Fonts | 2 | LiberationSans + PixelifySans |
| Other Materials | 7 | M_Asteroid, M_StylizedRock, M_Shield, M_Explosives, M_OrbitRing, M_BlackHole, M_SpaceSkybox |
| Textures/Skybox | 1 | Space photograph skybox |
| Textures/UI | 1 | Refresh icon |

---

## Files Requiring Manual Steps

### C++ Compilation
The game module `OrbitJump` contains 31 C++ files but has not been compiled. Building requires:
- Opening the project in **Visual Studio 2022** (or later) on Windows
- Or running **Unreal Build Tool (UBT)** from a Windows command prompt
- WSL2 cannot compile UE5 C++ modules (requires MSVC toolchain)

### Blueprint Creation
The following Blueprints need to be manually created in the UE5 Editor:
- `BP_AsteroidPawn` -- based on `AAsteroidPawn` C++ class
- `BP_Planet` -- based on `APlanetActor` with mesh variants
- `BP_BlackHole` -- based on `ABlackHoleActor`
- `BP_Rubble` -- based on `ARubbleActor`
- `BP_FuelCan` -- based on `AFuelCanActor`
- `BP_OrbitJumpGameMode` -- based on `AOrbitJumpGameMode`
- `WBP_GameHUD` -- based on `UOrbitJumpHUD` (UMG Widget Blueprint)
- Planet Formation Blueprints (7 formations)

### Level Design
- `SampleScene` (the main gameplay scene) needs manual reconstruction as a UE5 Level
- Planet formation layouts need to be spatially arranged in the level editor

---

## Project Directory Structure (Final)

```
OrbitJump_UE5/
  OrbitJump.uproject
  Config/
    DefaultEngine.ini
    DefaultGame.ini
    DefaultEditor.ini
    DefaultInput.ini
  Content/
    Audio/SFX/          (51 .uasset)
    Blueprints/         (empty, to be populated)
    Collections/
    Data/
    Effects/
    Fonts/              (2 .uasset)
    Maps/               (empty, to be populated)
    Materials/          (16 .uasset)
      Asteroid/
      BlackHole/
      Effects/
      Explosives/
      PixelPlanets/
      Rocks/
      Shield/
      Skybox/
    Meshes/             (57 .uasset + auto-generated materials)
      Asteroid/
      Effects/
      Environment/
      Explosives/
      Planets/
      PixelPlanets/
      Rocks/
      Shield/
      Ships/
    Textures/           (175 .uasset)
      Asteroid/
      BlackHole/
      Effects/
      Explosives/
      Planets/
      PixelPlanets/
      Rocks/
      Shield/
      Ships/
      Skybox/
      UI/
  Scripts/
    import_assets.py
  Source/
    OrbitJump/          (31 C++ files + Build.cs)
    OrbitJump.Target.cs
    OrbitJumpEditor.Target.cs
  Tools/
  DerivedDataCache/
  Intermediate/
  Saved/
```
