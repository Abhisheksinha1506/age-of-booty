# Age of Booty 

Age of Booty is a pirate-themed casual real-time strategy (RTS) video game originally developed by Certain Affinity and published by Capcom. This repository contains the source code, game engine, and assets used to build the game.

![age-of-booty Architecture](docs/architecture.svg)

<details>
<summary>Technical Architecture &amp; Audit Flowchart (Mermaid)</summary>

```mermaid
flowchart TB
    subgraph Entry["1. Entry & Interface (C++/C)"]
        UI["XuiLayer.cpp, cpp_re.cpp"]
    end
    subgraph Core["2. Audited Code Modules"]
        Logic["Search, SearchReply"]
    end
    subgraph Data["3. State, Assets & Integrations"]
        Store["Local Runtime"]
        Audit["[AUDIT] No CI/CD workflow (.github/workflows)"]
    end
    UI -->|"Invokes / Events"| Logic
    Logic -->|"Reads / Writes"| Store
    Logic -.->|"Audit Finding"| Audit
```

</details>

## Project Structure

The project encompasses the entirety of the game's components, including its engine codebase, configuration tuning files, and multimedia assets.

### 🎮 Game Assets & Configuration
The root directory serves as the asset and configuration staging ground:

*   **`Config.txt`**: The core configuration file for tuning gameplay logic, handling values for camera settings, ship speeds, town capture timings, ship upgrades, and combat mechanics.
*   **`AI.txt`**: Contains AI personality profiles (e.g., "Trained Monkey", "Black Jack", "Admiral Enis") defining how different AI opponents behave and what resources or targets they prioritize.
*   **`Team.txt`**: Outlines team definitions, UI elements (flags, badges), and team colors.
*   **`Adventure.txt` / `AI.txt` / `Team.txt`**: Various scenario and campaign configurations.
*   **Multimedia Directories**: 
    *   `Audio/`: Contains the game's audio assets and sound effects.
    *   `Models/` & `Textures/`: Houses 3D models and 2D textures for pirate ships, towns, and environment tiles.
    *   `UI/` & `Fonts/`: User interface elements and typographies.
    *   `Maps/`: Built map data files.

### 💻 Source Code (`src/`)
The game is written in C++ and uses a custom internal engine tailored for console and PC gaming platforms (historically Xbox 360, PlayStation 3, and Windows). 

Key subsystems located in the `src/` directory include:

*   **`Game.cpp` / `Game.h`**: The primary game loop and state management.
*   **`Network/`**: Handles multiplayer connectivity and matchmaking.
*   **`Render/` & `Shaders/`**: Manages the graphical rendering pipeline using DirectX.
*   **`World/`**: Controls map generation, entity placement, and environment logic.
*   **`UI/` & `Xui/`**: Manages the in-game heads-up display and menus (heavily relying on Xbox UI systems).
*   **`Pirates360.vcproj`**: The primary Visual Studio project file for compiling the game.

## Building and Running

The repository includes a pre-compiled Windows executable (`AgeOfBootyR.exe` and `testapp.exe`).

To compile the source code from scratch, you will need a Windows environment with Visual Studio. Open the `src/Pirates360.vcproj` file and build the project using the required Windows SDK / DirectX SDK dependencies.

## Game Mechanics
Age of Booty puts players in control of a pirate ship with the goal of capturing towns, plundering resources (Gold, Wood, and Rum), upgrading their ship, and sinking enemy fleets. 

*   **Upgrades**: Ships can be upgraded in three categories: Speed, Armor, and Cannons.
*   **Towns**: Players capture towns by occupying adjacent hexes. Towns passively generate resources.
*   **Curses**: Special power-ups like "Ghost Ship", "Bomb", or "Whirlpool" add an element of chaos to the RTS gameplay.
