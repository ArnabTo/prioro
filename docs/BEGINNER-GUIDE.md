# Prioro Beginner Guide - Phase 1

This guide explains the small version that will be shown in the Phase 1 presentation.

## What the program does

The program lets a user add a task and save it in a text file.

Example task:

```text
Title: Read C++ chapter
Deadline: 20261126 (YYYYMMDD)
Duration: 30 minutes
```

On startup the app lists tasks that are **overdue**, **due today**, or **due within 3 days**.

## Menu

```text
1. Add a task
2. Load and view all tasks
3. Edit a task
4. Start a task (timer, then move to submitted file)
0. Exit
```

Active tasks live in `data/tasks.txt`. Finished tasks are appended to `data/submitted.txt` and removed from the active list.

## Important C++ ideas

### Class

The `Task` class groups the information about one task:

```cpp
class Task {
public:
    int id;
    string title;
    string category;
};
```

The `TaskManager` class stores and saves many tasks.

### Array

The program uses a basic fixed array:

```cpp
Task tasks[100];
```

This means the program can store up to 100 tasks. An array is used because it is easy to explain in a beginner C++ class.

### Function

A function performs one job. For example:

- `readLine()` reads text
- `readNumber()` reads a valid number
- `addTaskScreen()` asks the user for task information
- `saveTasks()` writes tasks to the file

### Loop

The menu uses a loop so it can appear again after adding a task:

```cpp
while (true) {
    show the menu;
    read the choice;
}
```

The loop stops when the user selects `0`.

### String

`string` stores text such as the task title and category.

## How adding works

```text
User chooses 1
    ↓
Program asks for the title
    ↓
Program asks for the category
    ↓
Program asks for the deadline
    ↓
Program asks for the duration
    ↓
TaskManager stores the task in the array
    ↓
TaskManager saves the task to data/tasks.txt
    ↓
Program shows a success message
```

## How input checking works

The program reads the complete input as a string first. Then `readNumber()` checks each character.

If the user types letters where a number is required, the program prints an error and asks again. This prevents the input loop problem caused by directly using `cin >> number`.

## How the file works

`data/tasks.txt` keeps the tasks after the program closes. The program reads this file when it starts and writes it after adding a task.

Run the executable from the project root so this path works correctly:

```text
data/tasks.txt
```

## Easy presentation explanation

You can say:

> Prioro Phase 1 is a simple C++ task manager. The `Task` class stores one task, and the `TaskManager` class stores tasks in a fixed array. The program uses functions to read input and save data in a text file. For this prototype, the user can add a task and exit. More features will be added in later phases.
