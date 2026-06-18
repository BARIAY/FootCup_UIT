# FootCup UIT

FootCup UIT is a comprehensive soccer tournament management application built in C++ using the Simple and Fast Multimedia Library (SFML).

## Features

- **Tournament Management**: Create and manage custom soccer tournaments with dynamic team allocation.
- **Group Stage (Poules)**: Manage group stages, match schedules, and auto-calculate standings based on match results.
- **Knockout Stage (Phase Finale)**: Generate an elimination bracket all the way to the finals.
- **Custom UI**: Features a custom graphical user interface built from scratch in SFML, including interactive input fields and menus.
- **Data Persistence**: Automatically save and load your tournament progress using JSON serialization.
- **Global History**: Maintains a persistent record of past tournament winners and top scorers.

## Technologies Used

- **C++17**: Modern C++ standards.
- **SFML (Simple and Fast Multimedia Library)**: Used for window creation, rendering, and event handling.
- **CMake**: Cross-platform build system.
- **nlohmann/json**: For serializing and deserializing tournament data.

## Getting Started

### Prerequisites
- A modern C++ compiler (MSVC, GCC, or Clang)
- CMake (version 3.10 or higher)
- SFML 2.5.x installed on your system

### Building the Project

1. Clone the repository:
   ```bash
   git clone https://github.com/yourusername/footcup-uit.git
   cd footcup-uit
   ```

2. Create a build directory and run CMake:
   ```bash
   mkdir build
   cd build
   cmake ..
   ```

3. Compile the application:
   ```bash
   cmake --build .
   ```

4. Run the executable generated in the build directory.

## Project Structure

- `src/`: Contains the C++ source files and headers (Application, Equipe, Match, Poule, PhaseFinale, etc.)
- `include/`: Contains third-party libraries (e.g., `json.hpp`).
- `assets/`: Contains images, fonts, and other resources required by the UI.

## License

This project is licensed under the MIT License - see the LICENSE file for details.
