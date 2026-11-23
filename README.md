# Prioro

C++17 terminal task manager. Spec: `prioro-context.md`. Docs: [`docs/BEGINNER-GUIDE.md`](docs/BEGINNER-GUIDE.md) (easy code guide), [`docs/PROJECT.md`](docs/PROJECT.md) (overview), [`docs/CODE.md`](docs/CODE.md) (historical walkthrough).

## Build

```bat
set PATH=C:\msys64\mingw64\bin;%PATH%
build.bat
build\prioro.exe
```

Linux / WSL: `./build.sh` then `./build/prioro`

## Code layout (simple)

```
src/main.cpp    TaskManager, storage, graph, recommendations, stats, and menu
data/           tasks.txt, deps.txt
```

The project intentionally uses one C++17 source file and one simple `TaskManager` class.
It uses `std::vector` and `std::map` instead of fixed arrays, while keeping the code readable
with ordinary STL algorithms and file streams.
