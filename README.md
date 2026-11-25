# Prioro

Prioro is a beginner-friendly C++ task manager prototype.

## Current presentation version

Phase 1 has only two menu options:

1. Add a task
2. Exit

The program asks for a title, category, deadline, and duration. It saves the task in `data/tasks.txt`.

The complete feature plan is in [`docs/PHASE-ROADMAP.md`](docs/PHASE-ROADMAP.md).

## Build and run on Windows

Open a terminal in the project folder and run:

```bat
set PATH=C:\msys64\mingw64\bin;%PATH%
build.bat
build\prioro.exe
```

Run the executable from the project root so the program can find `data/tasks.txt`.

## Code style

The current code is intentionally simple. It uses:

- `class`
- fixed arrays
- functions
- loops
- strings
- basic file input and output

It does not use `vector`, `map`, AI libraries, or advanced sorting algorithms in Phase 1.
