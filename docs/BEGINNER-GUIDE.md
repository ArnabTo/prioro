# Prioro: Beginner Code Guide

This document explains the Prioro project in very simple words.

You do not need advanced C++ knowledge to read it. Start from the top and follow the sections in order.

---

## 1. What is Prioro?

Prioro is a small terminal program for managing personal tasks.

You can:

- add a task
- view all tasks
- edit a task
- delete a task
- complete a task
- connect tasks with dependencies
- ask which task is best to do now
- plan tasks inside a time limit
- view simple statistics

Example:

> “Write report” depends on “Collect information.”

Prioro will not let you complete “Write report” until “Collect information” is complete.

The program saves tasks in text files, so the data remains after the program closes.

---

## 2. Project folders and files

```text
prioro-group-proj/
│
├── src/
│   └── main.cpp       The complete C++ program
│
├── data/
│   ├── tasks.txt      Saved task information
│   └── deps.txt       Saved dependency information
│
├── docs/
│   ├── PROJECT.md     General project notes
│   ├── CODE.md        Older code walkthrough
│   └── BEGINNER-GUIDE.md  This guide
│
├── build.bat          Build command for Windows
├── build.sh           Build command for Linux/WSL
└── README.md          Short project instructions
```

The current version intentionally uses one source file: `src/main.cpp`.

This makes the project easier to submit, read, and explain in a beginner C++ class.

---

## 3. How the program is organized

The program has three simple layers inside `main.cpp`:

```text
Helper functions
        ↓
TaskManager class
        ↓
Menu and user interaction
```

### Helper functions

These are small functions that do one job:

- remove extra spaces
- convert text to lowercase
- safely read an integer
- check a date
- split a file line into pieces

### `TaskManager`

This is the main engine of the program.

It stores tasks and applies the rules of the application.

For example, it decides:

- whether a task exists
- whether a dependency creates a cycle
- whether a task is blocked
- whether a task can be completed
- which task should be recommended

### Menu code

The menu talks to the user.

It asks questions, calls the correct `TaskManager` function, and prints the result.

---

## 4. Important C++ ideas used here

### `struct`

A `struct` groups related data together.

```cpp
struct Task {
  int id;
  std::string title;
  int minutes;
  bool completed;
};
```

One `Task` object represents one task.

### `class`

A class groups data and functions together.

```cpp
class TaskManager {
 private:
  std::vector<Task> tasks;

 public:
  void load();
  bool save() const;
};
```

The `tasks` vector belongs to the `TaskManager` object.

The class functions are the only normal way the rest of the program changes the task data.

### `std::vector`

`vector` is a flexible list.

The old version used a fixed array of 100 tasks. The new version uses:

```cpp
std::vector<Task> tasks;
```

This list grows when new tasks are added.

Useful operations:

```cpp
tasks.push_back(task);  // add one task
tasks.size();           // count tasks
tasks.erase(...);       // remove a task
```

### `std::map`

`map` stores values using a key.

For statistics, the category is the key and the count is the value:

```text
study  ->  4 completed tasks
work   ->  2 completed tasks
```

### `const`

`const` means “do not change this value.”

For example, recommendation code only reads tasks, so it can use a `const` function.

---

## 5. The `Task` structure

The actual task data contains these fields:

| Field | Meaning |
|---|---|
| `id` | Unique number for the task |
| `title` | Task name |
| `category` | Example: study, work, personal |
| `deadline` | Date such as `2026-12-31` |
| `minutes` | Estimated duration |
| `energy` | Required energy: low, medium, or high |
| `noiseLevel` | Required place: quiet or noisy |
| `needsInternet` | Whether internet is required |
| `completed` | `true` if finished, otherwise `false` |
| `rescheduleCount` | How many times the task was postponed |

Energy is stored as numbers:

```text
0 = low
1 = medium
2 = high
```

Noise is stored as numbers:

```text
0 = quiet
1 = noisy
```

Numbers are convenient for comparison. For example:

```cpp
state.energy >= task.energy
```

This means the user has enough energy for the task.

---

## 6. User state

When the user chooses “What should I do now?”, Prioro asks about the current situation.

```cpp
struct UserState {
  int energy;
  int noiseLevel;
  bool hasInternet;
};
```

Example:

```text
energy: high
noise: quiet
internet: yes
```

Prioro compares this state with every unfinished task.

---

## 7. Dependencies

A dependency means one task must wait for another task.

```text
Task B depends on Task A
```

Task B is called the **dependent** task.

Task A is called the **prerequisite** task.

The program stores this relationship like this:

```cpp
struct Dependency {
  int dependent;
  int prerequisite;
};
```

Example:

```text
dependent = 2
prerequisite = 1
```

This means task 2 waits for task 1.

### Multiple prerequisites

A task can depend on more than one task:

```text
Write report depends on:
- Collect data
- Read instructions
```

The menu accepts IDs separated by commas:

```text
1, 3, 5
```

All of those tasks must be complete before the dependent task can be completed.

### Blocked task check

`isBlocked()` checks every prerequisite.

In simple words:

```text
for every prerequisite:
    if it does not exist or is not complete:
        the task is blocked
```

This check is used in two places:

1. blocked tasks are not recommended
2. blocked tasks cannot be completed

### Cycle detection

A dependency cycle is impossible work such as:

```text
A depends on B
B depends on A
```

The program uses a simple depth-first search idea:

1. Start at the proposed prerequisite.
2. Follow its prerequisites.
3. If we reach the original task, a cycle exists.
4. Reject the new dependency.

This prevents the task graph from becoming impossible to finish.

---

## 8. Saving and loading files

### Loading

When the program starts:

```text
main()
  ↓
TaskManager manager
  ↓
manager.load()
  ↓
read data/tasks.txt
read data/deps.txt
  ↓
show menu
```

`load()` reads one line at a time.

It skips:

- empty lines
- comment lines beginning with `#`
- malformed task lines

Malformed lines are skipped instead of crashing the program.

### Saving

After adding, editing, completing, or deleting a task, the program calls `save()`.

`save()` writes the current data back to both files.

The program uses `std::filesystem` to create the `data` folder if needed.

It can find data when started from either:

- the project root
- the `build` folder

---

## 9. Task file format

`data/tasks.txt` uses one task per line.

```text
id|title|category|deadline|minutes|energy|noise|needsInternet|completed|reschedule
```

Example:

```text
1|Read chapter|study|2026-12-20|30|0|0|0|0|0
```

This means:

| Value | Meaning |
|---|---|
| `1` | Task ID |
| `Read chapter` | Title |
| `study` | Category |
| `2026-12-20` | Deadline |
| `30` | 30 minutes |
| `0` | Low energy |
| `0` | Quiet place |
| `0` | Internet not required |
| `0` | Not complete |
| `0` | Never postponed |

The pipe character `|` separates fields.

Therefore, titles and categories cannot contain `|`.

### Dependency file format

`data/deps.txt` uses:

```text
dependentId|prerequisiteId
```

Example:

```text
2|1
```

This means task 2 depends on task 1.

---

## 10. Safe input handling

The old code used this pattern:

```cpp
int choice;
std::cin >> choice;
```

If the user typed `abc`, `cin` entered a failed state. The program kept trying to read the same bad input forever.

The new code reads a complete line first:

```cpp
std::string text = readLine(prompt);
```

Then it checks the text with `parseInt()`.

This is safer because the bad input is already removed from the input stream.

If the value is invalid, the program asks again.

The same idea is used for:

- yes/no answers
- energy values
- quiet/noisy values
- dates
- prerequisite IDs

---

## 11. Adding a task

The add flow is:

```text
User chooses Add
  ↓
readTaskDetails()
  ↓
read prerequisites
  ↓
TaskManager::addTask()
  ↓
check title and fields
  ↓
give the task a new ID
  ↓
check every dependency
  ↓
save files
```

`nextId` stores the next available ID.

When a task is added:

```cpp
task.id = nextId++;
```

The old value is assigned to the task, then `nextId` increases for the next task.

---

## 12. Editing a task

The edit menu first finds the task by ID.

Empty text input means “keep the old value.”

The user can change:

- title
- category
- deadline
- minutes
- energy
- noise level
- internet requirement
- prerequisites

The task keeps its original ID, completion state, and postpone count.

That is important because other tasks may already depend on its ID.

---

## 13. Completing a task

The complete flow is:

```text
find task
  ↓
does it exist?
  ↓
is it already complete?
  ↓
is it blocked?
  ↓
mark completed = true
  ↓
save
```

The important rule is:

```cpp
if (isBlocked(id)) {
  return false;
}
```

This protects the dependency system.

---

## 14. Deleting a task

When a task is deleted:

1. Find the task.
2. Remove it from the task vector.
3. Remove dependencies where it is the dependent.
4. Remove dependencies where it is the prerequisite.
5. Save the files.

Removing the dependency edges prevents references to a task that no longer exists.

---

## 15. Recommendations

The recommendation system checks every task.

A task is ignored when:

- it is already complete
- the user does not have enough energy
- the place is too quiet for a noisy task or too noisy for a quiet task
- internet is required but unavailable
- a prerequisite is unfinished

The remaining tasks are candidates.

Each candidate receives a score.

### Score rules

The score becomes higher when:

- the task was postponed many times
- the deadline is near
- the deadline has already passed
- the task needs more energy

Deadline score example:

```text
overdue       +50
today/tomorrow +35
within 3 days +25
within 7 days +15
later          +5
no valid date   +0
```

Finally, `std::sort()` puts the highest-scoring tasks first.

---

## 16. Time planning and knapsack

The planning menu asks for available time, such as 90 minutes.

It only considers tasks that:

- are unfinished
- are not blocked
- match the current state
- have a duration
- fit inside the time limit

The program uses a 0/1 knapsack-style dynamic programming table.

The simple idea is:

```text
For each task:
    try adding it to every possible time total
    keep the combination with the best score
```

Each task can be selected at most once.

Example:

```text
Available time: 90 minutes

Task A: 30 minutes, score 40
Task B: 60 minutes, score 30
Task C: 45 minutes, score 50
```

The program compares combinations and chooses the highest total score that fits within 90 minutes.

---

## 17. Statistics

The statistics menu calculates:

- total number of tasks
- completed tasks
- pending tasks
- tasks with high time debt
- completed tasks per category
- completed minutes per category

The category results use a map:

```cpp
std::map<std::string, int> result;
```

For every completed task:

```cpp
result[task.category]++;
```

If the category is `study`, the value for `study` increases by one.

The class returns the map. The menu prints it.

This keeps calculation logic separate from screen printing.

---

## 18. Complete program flow

```text
Program starts
    ↓
Create TaskManager object
    ↓
Load tasks and dependencies from files
    ↓
Show menu
    ↓
Read a valid menu number
    ↓
Run the selected action
    ↓
Save changes when needed
    ↓
Return to menu
    ↓
Exit when user chooses 0
```

Inside `main()` the menu repeats while `running` is true:

```cpp
while (running) {
  show menu;
  read choice;
  run selected action;
}
```

Choosing `0` changes `running` to `false`, so the loop ends.

---

## 19. Build and run

### Windows

Open a terminal in the project root:

```bat
set PATH=C:\msys64\mingw64\bin;%PATH%
build.bat
build\prioro.exe
```

### Linux or WSL

```bash
chmod +x build.sh
./build.sh
./build/prioro
```

The program should be run from the project root or from the `build` folder.

### Optional Groq AI coach

Prioro can ask the user a few questions and then suggest one existing task using Groq.

First set the API key in the terminal:

```bat
set GROQ_API_KEY=your-groq-api-key
```

Then run the program and choose:

```text
6. Ask the Groq AI coach
```

The API key is read from the environment. It is not written into `main.cpp` or `tasks.txt`.
If the key is missing, or the internet request fails, the program uses the offline suggestion feature.

You can also create a file named `groq_api_key.txt` in the project root and put the key on its first line:

```text
gsk_your_key_here
```

This file is ignored by Git. It is convenient for local use, but it is still plain text, so do not share it.

---

## 20. Easy demo for a beginner class

Try this example:

1. Add `Collect information`.
2. Add `Write report`.
3. Make `Write report` depend on task 1.
4. Try to complete task 2.
5. Prioro should say that task 2 is blocked.
6. Complete task 1.
7. Complete task 2.
8. Open statistics.
9. Try the recommendation menu with different energy and internet values.
10. Try the planning menu with 60 or 90 minutes.

This demo shows tasks, dependencies, validation, completion, recommendations, and planning.

---

## 21. Simple explanation for a viva or presentation

You can explain Prioro like this:

> Prioro is a C++17 terminal task manager. It stores tasks in a vector and saves them in text files. The `TaskManager` class handles task operations and dependency rules. A dependency graph prevents a task from being completed before its prerequisites. The recommendation system filters tasks using the user’s energy, noise level, and internet availability, then ranks the remaining tasks using deadline and postpone information. The program also uses a dynamic programming approach to choose useful tasks within a time limit.

---

## 22. Where to start reading the code

Read `src/main.cpp` in this order:

1. `Task`, `UserState`, and `Dependency` structures.
2. Small helper functions such as `parseInt()` and `validDate()`.
3. The public functions inside `TaskManager`.
4. Private dependency and scoring functions.
5. Input functions such as `readInt()` and `readPrerequisites()`.
6. Menu handlers such as `handleAdd()` and `handlePlan()`.
7. `main()`.

Do not try to understand every line at once.

First understand the data. Then understand one menu action. Then follow the function calls made by that action.
