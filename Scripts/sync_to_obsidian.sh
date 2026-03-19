#!/bin/bash
# OrbitJump UE5 → Obsidian Sync Script
# Run from WSL when Obsidian Local REST API is accessible

OBSIDIAN_KEY="930b00d12d149e5c5d7e7ae1b5e4aa566146d08279603939ad45a48254885914"
OBSIDIAN_API="https://172.23.48.1:27124"
VAULT_PATH="GitHub/OrbitJump-UE5"

echo "=== OrbitJump UE5 → Obsidian Sync ==="
echo "Testing Obsidian connectivity..."

# Test connection
if ! curl -s -k --connect-timeout 5 -H "Authorization: Bearer $OBSIDIAN_KEY" "$OBSIDIAN_API/" > /dev/null 2>&1; then
    echo "ERROR: Cannot reach Obsidian at $OBSIDIAN_API"
    echo "Please ensure:"
    echo "  1. Obsidian is running on Windows"
    echo "  2. Local REST API plugin is enabled"
    echo "  3. Windows Firewall allows port 27124 from WSL"
    exit 1
fi

echo "Connected to Obsidian!"

# Create main repo note
echo "Creating main repo note..."
cat <<'NOTEEOF' | curl -s -k -X PUT \
    -H "Authorization: Bearer $OBSIDIAN_KEY" \
    -H "Content-Type: text/markdown" \
    --data-binary @- \
    "$OBSIDIAN_API/vault/${VAULT_PATH}.md"
---
tags:
  - github
  - unreal-engine
  - game-dev
  - unity-conversion
source: https://github.com/iyengar75/OrbitJump-UE5
synced: 2026-03-19
type: repo-note
---

# OrbitJump-UE5

**2.5D space arcade game converted from Unity 6 to Unreal Engine 5.7**

## Overview
OrbitJump is a mobile arcade game where players control an asteroid navigating through space by orbiting planets and jumping between them.

## Conversion Stats
| Metric | Value |
|--------|-------|
| Source | Unity 6 (URP, 762 files) |
| Target | UE5.7 |
| .uasset files | 326 |
| C++ files | 31 (15 headers + 16 implementations) |
| Static Meshes | 57 |
| Textures | 175 |
| Audio | 51 |
| Materials | 16 (programmatic) |
| Fonts | 2 |

## Game Mechanics
- **Core Loop**: Orbit planets → tap to jump → reach destination → endless generation
- **Fuel System**: Start with 2, -1 per jump, +2 per generation cycle
- **Hazards**: Rubble collision, black hole suction, off-screen timeout
- **Scoring**: +10 per planet capture, persistent high score

## Key Files
| File | Purpose |
|------|---------|
| `Source/OrbitJump/AsteroidPawn.h/cpp` | Player-controlled asteroid |
| `Source/OrbitJump/PlanetActor.h/cpp` | Orbital mechanics, capture system |
| `Source/OrbitJump/BlackHoleActor.h/cpp` | Black hole hazard |
| `Source/OrbitJump/EndlessGenerationSubsystem.h/cpp` | Procedural level progression |
| `Source/OrbitJump/ObjectPoolSubsystem.h/cpp` | Actor pooling system |
| `Source/OrbitJump/OrbitJumpGameMode.h/cpp` | Game state, scoring, fuel |
| `Scripts/import_assets.py` | UE5 Python import pipeline |

## Status
- [x] Asset import (326 .uasset files)
- [x] C++ game code ported from 20 Unity C# scripts
- [x] Materials created (PBR asteroid, pixel planets, black hole, skybox)
- [ ] C++ compilation (needs Visual Studio 2022)
- [ ] Blueprint setup (formations, game mode, HUD)
- [ ] Level design (reconstruct SampleScene)
- [ ] Playtesting

## Links
- [[00-GitHub-Master-Index|GitHub Master Index]]
- Source: [[OrbitJump-master]] (Unity)
NOTEEOF

echo "Main note created!"

# Update Master Index
echo "Updating GitHub Master Index..."
curl -s -k -X POST \
    -H "Authorization: Bearer $OBSIDIAN_KEY" \
    -H "Content-Type: application/json" \
    --data '{"content": "\n- [[GitHub/OrbitJump-UE5|OrbitJump-UE5]] — UE5.7 conversion of 2.5D space arcade game (326 assets, 31 C++ files)\n"}' \
    "$OBSIDIAN_API/vault/GitHub/00-GitHub-Master-Index.md" 2>/dev/null

echo "=== Sync complete! ==="
