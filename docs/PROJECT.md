# Prioro Phase 1 Project Notes

## What the prototype does

Prioro is a small terminal program for adding personal tasks.

The Phase 1 menu contains only:

```text
1. Add a task
0. Exit
```

When the user adds a task, Prioro asks for:

- title
- category
- deadline
- duration in minutes

The task is saved in `data/tasks.txt`.

## Simple code structure

All code is in `src/main.cpp` so a beginner can read it from top to bottom.

```text
Task class
    ↓
TaskManager class
    ↓
Input functions
    ↓
Add Task screen
    ↓
main menu
```

### `Task` class

One object of this class represents one task. It stores the task ID, title, category, deadline, and duration.

Some extra fields are kept in the class for later phases, but Phase 1 does not ask the user about them yet.

### `TaskManager` class

This class stores tasks in:

```cpp
Task tasks[100];
```

This is a fixed array. It is easy to understand and gives space for 100 tasks.

The class also loads old tasks when the program starts and saves tasks after a new task is added.

### Input functions

`readLine()` reads text.

`readNumber()` reads a number and checks whether it is inside the allowed range. It uses a loop to ask again when the input is wrong.

## File format

The program uses `data/tasks.txt`. Each task uses three lines:

```text
id deadline minutes energy noise internet done prerequisite
title
category
```

The file is plain text, so it can be opened with Notepad.

## Run flow

```text
main()
  ↓
create TaskManager
  ↓
load tasks from data/tasks.txt
  ↓
show menu
  ↓
user chooses Add a task
  ↓
read task information
  ↓
save task
  ↓
show menu again
```

## Future work

See [`PHASE-ROADMAP.md`](PHASE-ROADMAP.md). Future features will be added one at a time after the Phase 1 presentation.
