# Prioro Feature Roadmap

This file records which features are available now and which features will be added later.

## Phase 1 - Teacher presentation

The first prototype intentionally has only two menu options:

1. Add a task
2. Exit

The Add Task screen currently collects:

- task title
- category
- deadline
- estimated duration in minutes

After saving, the program shows the new task and the file where it was saved.

The code uses beginner-level C++ ideas:

- a `class` for `Task`
- a `class` for `TaskManager`
- a fixed array with space for 100 tasks
- functions
- loops
- strings
- basic file input and output

## Features removed from the Phase 1 menu

These features are not deleted from the project idea. They are hidden until a later phase:

- View all tasks
- Mark a task complete
- Delete a task
- Task dependencies
- Blocked-task checking
- Energy and environment matching
- Internet requirement checking
- Task recommendations
- Statistics
- Groq AI coach
- Edit task
- Time planning and the 90-minute plan

## Planned order after the presentation

### Phase 2 - View tasks

Add a menu option that displays all saved tasks.

### Phase 3 - Complete tasks

Allow the user to mark a task as complete.

### Phase 4 - Delete tasks

Allow the user to remove an unwanted task.

### Phase 5 - Task dependencies

Allow one task to wait for another task, then prevent completion while it is blocked.

### Phase 6 - Suggestions

Ask about energy, noise, internet, and available time. Suggest a suitable task.

### Phase 7 - AI coach

Connect the Groq API after the basic offline features are stable.

### Phase 8 - Statistics and planning

Add statistics, category totals, and a time-based task plan.

## Important rule

When adding a new phase, add one small feature at a time. Keep the code simple enough that a beginner can explain every class, function, loop, and array in the presentation.
