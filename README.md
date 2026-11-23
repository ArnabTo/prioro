# Prioro

C++17 terminal task manager. Spec: `prioro-context.md`. Docs: [`docs/BEGINNER-GUIDE.md`](docs/BEGINNER-GUIDE.md) (easy code guide), [`docs/PROJECT.md`](docs/PROJECT.md) (overview), [`docs/CODE.md`](docs/CODE.md) (historical walkthrough).

## Build

```bat
set PATH=C:\msys64\mingw64\bin;%PATH%
build.bat
build\prioro.exe
```

Linux / WSL: `./build.sh` then `./build/prioro`

## Optional Groq AI coach

The menu includes an AI coach that asks two short questions and then recommends one existing task.
Set the API key as an environment variable before running the program:

```bat
set GROQ_API_KEY=your-groq-api-key
build\prioro.exe
```

Alternatively, create `groq_api_key.txt` in the project root and put only the API key on its first line.
The file is ignored by Git and must never be committed.

The key is not stored in the source code. If the key is missing or the network request fails,
Prioro falls back to its offline recommendation system.

## Code layout (simple)

```
src/main.cpp    TaskManager, storage, graph, recommendations, stats, and menu
data/           tasks.txt, deps.txt
```

The project intentionally uses one C++17 source file and one simple `TaskManager` class.
It uses `std::vector` and `std::map` instead of fixed arrays, while keeping the code readable
with ordinary STL algorithms and file streams.
