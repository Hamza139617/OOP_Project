# Metal Slug – OOP Project (C++ / SFML)

A 2D side-scrolling run-and-gun game inspired by **Metal Slug**, written in **C++20** with **SFML 2.6**.
It was built as an Object-Oriented Programming project, so the code focuses on clean class design:
inheritance, polymorphism, abstract classes, encapsulation, and the State and Strategy patterns.

On top of the classic gameplay, the game also includes:

- terrain generated with Perlin noise,
- an AI that learns with **NEAT** (neuroevolution),
- a game that **learns your play style**,
- **voice-activated** game start,
- **rewind and alternate timelines**,
- a custom **Urdu-keyword command terminal**.

> **Platform:** Windows only (uses the Win32 audio API and Visual Studio).

---

## Table of Contents

1. [Features](#features)
2. [Game Modes](#game-modes)
3. [Controls](#controls)
4. [Urdu Command Terminal](#urdu-command-terminal)
5. [OOP Design](#oop-design)
6. [Project Structure](#project-structure)
7. [Build and Run](#build-and-run)
8. [Tests](#tests)
9. [Data Files](#data-files)
10. [Credits and Disclaimer](#credits-and-disclaimer)

---

## Features

**Gameplay**
- 4 playable soldiers: **Marco, Tarma, Eri, Fiolina** (switch between them during play).
- 5 weapons: Pistol, Heavy Machine Gun, Rocket Launcher, Flame Shot, Laser Gun.
- 2 grenade types: Hand Grenade and Fire Bomb. Knife melee attack.
- Drivable vehicles: **Metal Slug** tank, **Slug Flyer**, and the **Mariner / Amphibious** craft.
- Enemies: Zombies, Mummies, Rebel Soldiers (normal, shielded, bazooka, grenadier), Martians, Factory Robots and drones.
- Enemy vehicles and **bosses**: Bradley, Iron, Flying Tara, Enemy Submarine, Hairbuster, Sea Satan.
- Pickups: food (health), supply crates (ammo and weapons), and prisoners (POWs) to rescue.
- Weather (rain), craters in the terrain, and three biomes: **aerial, plains, aquatic**.

**Technical highlights**
- **Procedural terrain** using Perlin noise with three terrain profiles (Amplified, Flat, Normal).
- **NEAT AI** (NeuroEvolution of Augmenting Topologies) with 30 sensors, 12 actions, and a population of 24. The AI evolves both the player agent and the enemy agent.
- **Player-style fingerprint:** the game records how you play, and you can export it as a CSV and import it as a "ghost" ally.
- **Adaptive spawning:** the game remembers where and how you died and adjusts enemy waves (`EncounterMemory` + `SpawnManager`).
- **Time control:** rewind 10 seconds, or branch into alternate timelines (`MissionTimeline` / `MissionArchive`).
- **Voice start:** say *"Valar Morghulis"* into the microphone on the main menu to begin. The game matches your voice against a reference recording (`Sprites/ValarMorghulis.wav`).
- **Leaderboard** saved to a CSV file, with name entry and paging.
- **Urdu assembly-style terminal** to change lives, ammo, grenades, health and score (see below).

---

## Game Modes

| Menu option | What it does |
|---|---|
| **Survival Mode** | Fight waves of enemies on a fixed seed (42). Survive as long as you can. |
| **Campaign Mode** | Play through **4 levels**; the last level is the boss level. Use **Left / Right** on the menu to choose the terrain profile: *Amplified*, *Flat*, or *Normal*. |
| **Self Play** | Watch the NEAT AI train. It plays the game, and its best genome (champion) is saved and reused. |
| **Leaderboard** | View the top scores (name, score, mode, level, flawless run, date). |
| **Exit** | Close the game. |

---

## Controls

These are the same controls shown in the in-game **Field Manual** (press `F1`).

| Key | Action |
|---|---|
| **Arrow keys** | Move / jump / crouch (or fly, in a flyer) |
| `W` / `S` | Aim up / down |
| `X` | Fire |
| `K` | Knife |
| `G` | Throw grenade / fire missile |
| `H` | Switch grenade type |
| `V` | Special power |
| `C` | Change weapon / missile |
| `Hold Q` | Take ammo from a crate instead of swapping guns |
| `E` | Enter / exit vehicle |
| `Z` | Switch soldier |
| `F` | Summon wingman |
| `1`–`4` | Select fusion team members |
| `F6` | Reflex autopilot (15 seconds) |
| `F8` / `F9` | Export your play-style profile / import a ghost profile |
| `R` | Rewind 10 seconds |
| `F7` / `Shift+F7` | Switch to alternate timeline / older fork |
| `F3` | Change effects volume |
| `F1` | Open / close the Field Manual |
| `F2` | Retry microphone (main menu) |
| `Esc` | Back to main menu |

**Flyer extras:** `I / J / K / L` aim the turret, or point and hold the left mouse button.
**Combat tips:** Mummies rise again after 3 seconds, so finish them with fire or an explosion. Shields block frontal bullets, so shoot when the soldier turns away to reload.

---

## Urdu Command Terminal

A small interpreter built inside the game. Press **`D` three times quickly** (within 2 seconds) during play to open it. Press `Esc` to close it.

| Command | Meaning | Example |
|---|---|---|
| `JAMA field, value` | Add (جمع) | `JAMA LIVES, 3` |
| `NIKALO field, value` | Subtract (نکالو) | `NIKALO HEALTH, 20` |
| `RAKH field, value` | Set (رکھ) | `RAKH AMMO, 99` |
| `DIKHA field` | Show (دکھا) | `DIKHA SCORE` |

**Fields:** `LIVES`, `AMMO`, `GRENADES`, `HEALTH`, `SCORE`.

Use the **Up / Down** arrows to browse command history.

**How it works (a mini compiler pipeline):**
`Tokenizer` → `TokenList` → `Parser` → `Instruction` (`AddInstruction`, `SubtractInstruction`, `SetInstruction`, `PrintInstruction`) → `Interpreter` → `GameRunTime`.

> Pressing `D` once during play also turns on **developer mode** (invincibility and a full arsenal).

---

## OOP Design

### Entity hierarchy (inheritance and polymorphism)

```
Entity  (abstract: update(), render())
├── DamagableEntity
│   ├── Soldier (abstract)
│   │   └── PlayerSoldier ── Marco, Tarma, Eri, Fiolina
│   ├── Enemy
│   │   ├── Undead  ── Mummy, Zombie
│   │   └── Shooter ── rebelSoldier (Grenadier), shieldedSoldier, bazookaSoldier, Martian
│   ├── FactoryRobot
│   └── Vehicle
│       ├── GroundVehicle ── MetalSlug
│       ├── AerialVehicle ── slugFlyer, Mariner (Amphibious)
│       └── EnemyVehicle ── Bradley, Iron (boss), FlyingTara (Hairbuster boss), EnemySub (SeaSatan boss)
├── InteractableObject ── Pow, Supply
├── Collectible ── Turkey
└── Wingman

Weapons  (abstract: fire(), reload(), startFiring(), stopFiring())
├── Firearm ── Pistol, HeavyMachineGun, RocketLauncher, FlameShot, LaserGun
└── Grenade ── HandGrenade, FireBombGrenade
```

### Design patterns and concepts used

| Concept | Where |
|---|---|
| **Abstract classes / pure virtual functions** | `Entity`, `Weapons`, `GameState`, `Instruction`, `PerlinNoiseProfile` |
| **State pattern** | `GameState` → `Menu`, `PlayState`, `LeaderboardState`, `SelfPlayState`, managed by `GameStateManager` |
| **Strategy pattern** | `PerlinNoiseProfile` → `AmplifiedProfile`, `FlatProfile`, `NormalProfile` (created by `LvlProfileMaker`) |
| **Command pattern** | Terminal `Instruction` classes, executed by the `Interpreter` |
| **Encapsulation** | Protected and private members with getters and setters across the entity classes |
| **Composition** | `PlayState` owns `EntityManager`, `LevelManager`, `SpawnManager`, `MissionTimeline`, `PlayerStyle` |
| **RAII / smart pointers** | `std::unique_ptr` for sounds, reserve soldiers, wingman avatars, and self-play trials |
| **Friend classes** | `MissionArchive` can save and restore private state for rewind |
| **Manager classes** | `EntityManager`, `LevelManager`, `SpawnManager` |
| **Hand-written utilities** | `MemHelper.h` (memory helpers), `HelperMath.h` (sqrt, sin, cos), `VoiceDetector.h` (FFT, microphone input), char-array string handling in the terminal and leaderboard |

### Game loop in short

1. `main()` creates a `Game` and calls `run()`.
2. `Game` owns the window, the `GameStateManager`, the leaderboard and the terminal.
3. Each frame: `handleEvent` → `handleInput` → `update(dt)` → `render`.
4. `PlayState::update` runs the entities, terrain, spawns, timeline capture, and AI/style recording.

---

## Project Structure

```
OOP_Project/
├── OOP_Project.slnx              # Visual Studio solution
├── OOP_Project/                  # Game source, assets and runtime DLLs
│   ├── Source.cpp                # Program entry point (main)
│   ├── Game.h / Game.cpp         # Game, Menu, PlayState, GameStateManager, LeaderboardState
│   ├── Entity.h / .cpp           # Entity, DamagableEntity, EntityManager, attacks
│   ├── Soldier.h / .cpp          # PlayerSoldier + Marco, Tarma, Eri, Fiolina
│   ├── Enemy.h / .cpp            # Enemy types and FactoryRobot
│   ├── Vehicle.h / .cpp          # Player and enemy vehicles, bosses
│   ├── Weapon.h / .cpp           # Weapons and grenades
│   ├── InteractableObject.*      # POWs and supply crates
│   ├── Collectible.*             # Food pickups
│   ├── LevelManager.h / .cpp     # Perlin noise, terrain profiles, levels, craters, rain
│   ├── SpawnManager.h / .cpp     # Waves, vehicles, boss phases, adaptive difficulty
│   ├── Renderer.* / GameTextures.h  # Drawing helpers and texture loading
│   ├── Neat.* / NeatCheckpoint.cpp  # NEAT genomes, network, population, save/load
│   ├── CombatPolicy.*            # Starting genomes and enemy sensor view
│   ├── SelfPlay.*                # Self Play (AI training) state
│   ├── PlayerStyle.*             # Play-style fingerprint and encounter memory
│   ├── Wingman.*                 # Ally / ghost soldier
│   ├── MissionTimeline.*         # Rewind and alternate timelines
│   ├── MissionAudio.*            # Music, sound effects, voice start
│   ├── MissionDisplay.*          # HUD, menu art, stage transitions
│   ├── UrduTerminal.h            # Tokenizer, parser, interpreter, terminal UI
│   ├── LeaderBoard.h             # Score entries, name entry, CSV saving
│   ├── VoiceDetector.h           # FFT and microphone classes
│   ├── MemHelper.h / HelperMath.h  # Custom helper functions
│   ├── Constants.h / .cpp        # Global constants
│   ├── Sprites/                  # Images, sounds, music, font
│   ├── leaderboard.csv           # Saved high scores
│   ├── profile-schema.csv        # Empty play-style profile template
│   └── evolution-profile.csv     # Starting parameters for the AI
├── External/SFML/                # SFML 2.6 headers and libraries
├── tests/                        # Regression tests + verify.cmd
└── .vscode/                      # VS Code build and debug setup
```

Note: `25I-0686_25I-0985_main.cpp` is a copy of `Source.cpp` named for submission. It is not part of the Visual Studio build.

---

## Build and Run

### Requirements
- **Windows 10/11 (64-bit)**
- **Visual Studio** with the *Desktop development with C++* workload (project uses toolset `v145` and C++20). The `.slnx` solution format needs a recent Visual Studio version.
- A **microphone** (optional, for the voice start)

SFML 2.6.0 headers, libraries and DLLs are already included, so there is nothing else to install.

### Option 1: Visual Studio
1. Clone the repository:
   ```bash
   git clone https://github.com/Hamza139617/OOP_Project.git
   ```
2. Open `OOP_Project.slnx`.
3. Select **x64** and **Debug** or **Release**.
4. Build and run (`F5`).

### Option 2: VS Code
1. Open the repository folder in VS Code (with the *C/C++* extension).
2. Press `F5` and choose **Metal Slug (Debug x64)**. It builds with `.vscode/build.ps1` (MSBuild) and launches the game.

> **Important:** the game must run with `OOP_Project/OOP_Project` as the working directory, because it loads assets with relative paths such as `Sprites/ARCADE_N.TTF`. Both setups above do this for you. If you start the `.exe` by hand, run it from that folder.

---

## Tests

The `tests/` folder contains five regression tests:

| Test | Checks |
|---|---|
| `PhysicsRegression` | Terrain collision, gravity, movement, projectile hits |
| `MissionRegression` | Missions, enemy behaviour, rewind/save-state, HUD |
| `NeatRegression` | NEAT networks, mutation, save and load |
| `CombatPilotRegression` | AI pilot control and combat |
| `DuelRegression` | Player vs enemy AI co-evolution and deterministic training |

Run them all from the repository root:

```bat
tests\verify.cmd
```

The script builds the Release x64 project, compiles each test, and runs it. It prints `PASS` or `FAIL` for each check.

---

## Data Files

| File | Purpose |
|---|---|
| `leaderboard.csv` | High scores: `name, score, mode, level, flawless, date` (top 10 kept) |
| `profile-schema.csv` | Blank template for the play-style fingerprint |
| `evolution-profile.csv` | Starting parameters used to create the first AI genomes |
| `%LOCALAPPDATA%\OOP_Project\` | Saved at runtime: AI champions and sessions, your play-style fingerprint, and encounter memory |

---

## Credits and Disclaimer

- Built by **Hamza Khan** and **Usama Bhutta** for an Object-Oriented Programming course project.
- Game library: [SFML](https://www.sfml-dev.org/) 2.6.0.
- Metal Slug artwork and characters belong to **SNK / Playmore**. Sprite sheets were ripped by community members (e.g. Gussprint); see `Sprites/combat-art-credits.txt`.
- Industrial Robot Factory art by **CookieEfedu**, licensed [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) (see `Sprites/RobotFactory/CREDITS.txt`).
- This is a **non-commercial, educational project** and is not affiliated with or endorsed by SNK. All third-party art and audio remain the property of their owners.
