# Futures Countdown Game

A professional, state-of-the-art SDL2-based futuristic space shooter game with advanced features, built in C++ with only two core source files and a CMake configuration.

## 🎮 Game Concept

The "Futures Countdown" game is set in a dystopian future where humanity's last hope rests on your shoulders. With only 2 days left until the "Futures Event," you must pilot your advanced spacecraft through increasingly challenging waves of enemies, collecting power-ups and achieving high scores to save humanity.

## 🚀 Features

### Core Gameplay
- **Smooth SDL2-based graphics** with futuristic visual effects
- **Progressive difficulty system** that adapts to player skill
- **Multiple enemy types** with unique behaviors and patterns
- **Power-up system** with 5 different types:
  - Speed Boost (Yellow Lightning Bolt)
  - Shield (Blue Circle)
  - Score Multiplier (Green Star)
  - Time Extension (Purple Clock)
  - Weapon Upgrade (Red Cross)

### Advanced Features
- **Boss Battles** with unique AI patterns and phases
- **Combo System** for consecutive hits and score multipliers
- **Achievement System** with unlockable rewards
- **Parallax Scrolling Backgrounds** for immersive depth
- **Environmental Hazards** to avoid
- **Weapon Special Abilities** with cooldowns
- **Particle Effects** and visual feedback
- **Save/Load Game Functionality**
- **High Score Tracking** with persistent leaderboards

### Visual Effects
- **Holographic UI Elements** with grid backgrounds
- **Animated HUD** with radar display
- **Dynamic Lighting Effects**
- **Smooth Animations** and transitions
- **Futuristic Color Scheme** with neon accents

## 🛠️ Technical Implementation

### Architecture
- **Component-based design** for game objects
- **State management system** for game states
- **Event-driven input handling**
- **Modular code structure** for easy expansion

### Files Structure
```
├── game.h          # Main game header with all structures and enums
├── game.cpp        # Core game implementation
├── level_editor.h  # Level editor header
├── level_editor.cpp # Level editor implementation
├── main.cpp        # Entry point with command line argument parsing
├── CMakeLists.txt  # Build configuration
└── README.md       # This documentation
```

### Dependencies
- **SDL2** for graphics and window management
- **SDL2_ttf** for text rendering
- **SDL2_mixer** for sound effects and music
- **CMake** for build configuration
- **C++17** compatible compiler

## 🎯 Controls

### Game Controls
- **Arrow Keys** or **WASD**: Move spacecraft
- **Space**: Fire weapons
- **P**: Pause game
- **ESC**: Return to menu

### Level Editor Controls
- **Mouse Click**: Place selected entity
- **Number Keys 1-5**: Select entity type
- **S**: Save level
- **L**: Load level
- **C**: Clear level
- **ESC**: Exit editor

## 🏆 Game Mechanics

### Scoring System
- Base points for destroying enemies
- Combo multipliers for consecutive hits
- Power-up score bonuses
- Time-based score rewards

### Enemy Types
1. **Basic Enemy** (Red Triangle) - Standard foe
2. **Fast Enemy** (Green Triangle) - Quick but fragile
3. **Heavy Enemy** (Orange Hexagon) - Slow but tough
4. **Sniper Enemy** (Light Red Square) - Long-range attacks
5. **Wave Enemy** (Light Blue Square) - Moves in patterns
6. **Boss Enemy** (Large Purple Circle) - Powerful with phases

### Power-up Effects
- **Speed Boost**: Increases movement speed temporarily
- **Shield**: Provides protection from one hit
- **Score Multiplier**: Doubles score points for a duration
- **Time Extension**: Adds extra time to the game
- **Weapon Upgrade**: Enhances weapon firepower

## 🎨 Visual Design

### Color Scheme
- **Primary**: Neon blue and cyan for UI elements
- **Secondary**: Orange and yellow for accents
- **Background**: Dark space theme with grid overlay
- **Enemies**: Various colors based on type

### UI Elements
- **Holographic-style buttons** with glow effects
- **Radar display** showing enemy positions
- **Status indicators** for health, score, and time
- **Achievement notifications** with animations

## 📦 Building and Installation

### Prerequisites
- CMake 3.10 or higher
- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- SDL2 development libraries
- SDL2_ttf development libraries
- SDL2_mixer development libraries

### Build Instructions
```bash
# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build the project
make

# Run the game
./bin/futures_game

# Run the level editor
./bin/futures_game --editor
```

### Installation (Optional)
```bash
# Install to system (requires sudo)
sudo make install
```

## 🎮 Game Modes

### Main Game
- **Survival Mode**: Survive as long as possible
- **Time Attack**: Complete objectives within time limits
- **Boss Rush**: Face consecutive boss battles

### Level Editor
- **Visual Level Creation**: Place enemies, power-ups, and hazards
- **Save/Load System**: Create and share custom levels
- **Real-time Preview**: Test levels immediately

## 🏅 Achievements

The game includes a comprehensive achievement system:
- **First Blood**: Destroy your first enemy
- **Combo Master**: Achieve a 10x combo
- **Shield Bearer**: Collect 10 shields
- **Speed Demon**: Reach maximum speed boost
- **Time Keeper**: Survive for 5 minutes
- **Boss Slayer**: Defeat your first boss
- **Perfect Shot**: Hit 100 enemies without missing
- **High Scorer**: Reach 10,000 points
- **Survivor**: Complete a full game without dying
- **Collector**: Gather all power-up types

## 🔧 Configuration

### Game Settings
- **Difficulty Levels**: Easy, Normal, Hard
- **Sound Volume**: Adjustable for effects and music
- **Display Resolution**: Supports multiple screen sizes
- **Control Schemes**: Customizable key bindings

### Level Editor Settings
- **Grid Size**: Adjustable placement grid
- **Entity Limits**: Configurable max entities per level
- **Auto-save**: Optional automatic saving

## 🚀 Future Enhancements

Planned features for future updates:
- **Multiplayer Support**: Cooperative and competitive modes
- **Custom Ship Skins**: Unlockable spacecraft designs
- **Soundtrack Expansion**: Additional music tracks
- **Mod Support**: Community-created content
- **Steam Workshop**: Level sharing platform
- **VR Support**: Immersive virtual reality experience

## 🤝 Contributing

This project is designed to be easily extensible. Key areas for contribution:
- **New Enemy Types**: Create unique enemy behaviors
- **Power-up Ideas**: Suggest new power-up mechanics
- **Visual Effects**: Enhance the futuristic aesthetic
- **Level Design**: Create challenging and fun levels
- **Performance Optimization**: Improve frame rates and efficiency

## 📄 License

This project is licensed under the MIT License. See the LICENSE file for details.

## 🙏 Acknowledgments

- **SDL Community** for the excellent game development framework
- **Font Awesome** for icon inspiration
- **Retro Gaming Community** for classic space shooter inspiration
- **Open Source Contributors** whose libraries made this project possible

## 📞 Contact

For questions, suggestions, or bug reports:
- Create an issue on the project repository
- Join the community Discord server
- Follow the project on social media for updates

---

**Built with passion for retro-futuristic gaming!**