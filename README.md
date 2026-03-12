# Webcam Snake

A Snake game controlled by your body using a webcam. Built with C++, OpenCV, and OpenGL.

---

## Requirements

- Windows 10/11
- Visual Studio 2022 (with **Desktop development with C++** workload)
- CMake 3.16+
- vcpkg
- A webcam

---

## Dependencies

Installed automatically via vcpkg:

| Library | Purpose |
|---------|---------|
| OpenCV 4 | Webcam capture + motion detection |
| GLFW 3 | Window creation + input |

Installed manually:

| Library | Purpose |
|---------|---------|
| GLAD | OpenGL function loader |

---

## Setup

### 1. Install vcpkg

```powershell
cd C:\
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install
```

### 2. Install dependencies

```powershell
cd C:\Users\<you>\Desktop\cv_character
C:\vcpkg\vcpkg install
```

This reads `vcpkg.json` and installs OpenCV + GLFW automatically.
> This takes 10–20 minutes the first time.

### 3. Get GLAD

1. Go to **https://glad.dav1d.de/**
2. Set: Language = `C/C++`, gl = `3.3`, Profile = `Core`, tick **Generate a loader**
3. Click **GENERATE** → Download zip
4. Copy from the zip:

```
include/glad/glad.h         →  project/include/glad/glad.h
include/KHR/khrplatform.h  →  project/include/KHR/khrplatform.h
src/glad.c                 →  project/src/glad.c
```

---

## Project Structure

```
cv_character/
├── CMakeLists.txt
├── vcpkg.json
├── src/
│   ├── main.cpp
│   ├── glad.c              ← from GLAD website
│   ├── shader.cpp
│   ├── snake.cpp
│   └── cv_processor.cpp
├── include/
│   ├── common.h
│   ├── shader.h
│   ├── snake.h
│   ├── cv_processor.h
│   ├── glad/
│   │   └── glad.h          ← from GLAD website
│   └── KHR/
│       └── khrplatform.h   ← from GLAD website
└── shaders/
    ├── character.vert
    └── character.frag
```

---

## Build

Open the project folder in **Visual Studio 2022**:

```
File → Open → Folder → select cv_character
```

Visual Studio detects `CMakeLists.txt` automatically. If libraries are not found, go to:

```
Project → CMake Settings → CMake toolchain file
```

Set it to:
```
C:/vcpkg/scripts/buildsystems/vcpkg.cmake
```

Then build:

```
Build → Build All   (or Ctrl+Shift+B)
```

---

## Run

```
Debug → Start Without Debugging   (or Ctrl+F5)
```

Two windows will open:
- 🎮 **Game window** — the Snake game
- 📷 **Camera Feed** — what your webcam sees with the motion grid overlay

---

## How to Play

The camera is divided into a grid. Move your body or wave your hand into a region to steer the snake:

```
┌─────────┬─────────┬─────────┐
│         │   UP    │         │
├─────────┼─────────┼─────────┤
│  LEFT   │  NONE   │  RIGHT  │
├─────────┼─────────┼─────────┤
│         │  DOWN   │         │
└─────────┴─────────┴─────────┘
```

- The snake wraps around — exit one side, enter the other
- Eat the **red food** to grow and score points
- Avoid running into **yourself**
- Press **R** to restart after game over
- Press **ESC** to quit

---

## Tuning

All settings are in `include/common.h`:

| Setting | Default | Effect |
|---------|---------|--------|
| `GRID_SIZE` | 30 | Map size (bigger = more cells) |
| `MOVE_INTERVAL` | 0.12f | Seconds per step (lower = faster) |
| `MOTION_THRESH` | 20.0f | Motion sensitivity (lower = more sensitive) |
| `AREA_MIN` | 300.0f | Minimum movement area to detect |
| `CMD_THRESHOLD` | 2 | Hits needed to trigger a direction |

---

## Troubleshooting

| Problem | Fix |
|---------|-----|
| Libraries not found | Set vcpkg toolchain file in CMake Settings |
| Camera not opening | Try passing camera index as argument: `CVCharacter.exe 1` |
| Snake not responding | Move more — use large arm/body gestures |
| Too sensitive / jittery | Increase `CMD_THRESHOLD` or `MOTION_THRESH` in `common.h` |
| Shaders not found | Make sure `shaders/` folder is next to the `.exe` |

---

## Built With

- [OpenCV](https://opencv.org/) — Computer vision
- [GLFW](https://www.glfw.org/) — Window + input
- [GLAD](https://glad.dav1d.de/) — OpenGL loader
- [OpenGL 3.3](https://www.opengl.org/) — Rendering
