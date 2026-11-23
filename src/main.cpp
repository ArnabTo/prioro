#include <algorithm>
#include <chrono>
#include <cctype>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace fs = std::filesystem;

// One task in the application.
class Task {
public:
  int id = 0;
  string title;
  string category;
  string deadline;
  int minutes = 0;
  int energy = 1;
  int noiseLevel = 0;
  bool needsInternet = false;
  bool completed = false;
  int rescheduleCount = 0;
};

// The user's current situation.
class UserState {
public:
  int energy = 1;
  int noiseLevel = 0;
  bool hasInternet = false;
};

// A dependency means: dependent waits for prerequisite.
class Dependency {
public:
  int dependent = 0;
  int prerequisite = 0;
};

// Remove spaces from the beginning and end of text.
static string trim(string s) {
  const string ws = " \t\r\n";
  const size_t first = s.find_first_not_of(ws);
  if (first == string::npos) return "";
  return s.substr(first, s.find_last_not_of(ws) - first + 1);
}

// Convert text to lowercase.
static string lower(string s) {
  for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
  return s;
}

// Read an integer from text without throwing an exception.
static bool parseInt(const string& text, int& value) {
  stringstream stream(trim(text));
  char extra = 0;
  return (stream >> value) && !(stream >> extra);
}

// Read yes/no-style text.
static bool parseBool(const string& text, bool& value) {
  const string s = lower(trim(text));
  if (s == "1" || s == "yes" || s == "y" || s == "true") { value = true; return true; }
  if (s == "0" || s == "no" || s == "n" || s == "false") { value = false; return true; }
  return false;
}

// Split a line using a delimiter such as '|'.
static vector<string> split(const string& line, char delimiter) {
  vector<string> result;
  stringstream stream(line);
  string part;
  while (getline(stream, part, delimiter)) result.push_back(part);
  if (!line.empty() && line.back() == delimiter) result.push_back("");
  return result;
}

static int parseEnergy(const string& text) {
  const string s = lower(trim(text));
  if (s == "low" || s == "l" || s == "0") return 0;
  if (s == "high" || s == "h" || s == "2") return 2;
  return 1;
}

static bool validEnergy(const string& text) {
  const string s = lower(trim(text));
  return s == "low" || s == "l" || s == "medium" || s == "m" ||
         s == "high" || s == "h" || s == "0" || s == "1" || s == "2";
}

static string energyName(int energy) {
  return energy == 0 ? "low" : energy == 2 ? "high" : "medium";
}

static bool validDate(const string& value) {
  if (value.empty()) return true;
  if (value.size() != 10 || value[4] != '-' || value[7] != '-') return false;
  int year = 0, month = 0, day = 0;
  if (!parseInt(value.substr(0, 4), year) || !parseInt(value.substr(5, 2), month) ||
      !parseInt(value.substr(8, 2), day) || month < 1 || month > 12 || day < 1 || day > 31) return false;
  tm date{};
  date.tm_year = year - 1900; date.tm_mon = month - 1; date.tm_mday = day; date.tm_hour = 12;
  const time_t t = mktime(&date);
  return t != -1 && date.tm_year == year - 1900 && date.tm_mon == month - 1 && date.tm_mday == day;
}

static int daysUntil(const string& value) {
  if (!validDate(value) || value.empty()) return 1000000;
  tm deadline{};
  istringstream(value) >> get_time(&deadline, "%Y-%m-%d");
  deadline.tm_hour = 12;
  const time_t deadlineTime = mktime(&deadline);
  const time_t now = chrono::system_clock::to_time_t(chrono::system_clock::now());
  tm today = *localtime(&now);
  today.tm_hour = 12; today.tm_min = 0; today.tm_sec = 0;
  return static_cast<int>(difftime(deadlineTime, mktime(&today)) / 86400);
}

class TaskManager {
 public:
  TaskManager() : dataDir(findDataDir()) {}

  // Read all saved data.
  void load() {
    tasks.clear();
    dependencies.clear();
    nextId = 1;
    ifstream taskFile(dataDir / "tasks.txt");
    string line;
    while (getline(taskFile, line)) {
      if (line.empty() || line[0] == '#') continue;
      Task task;
      if (parseTask(line, task)) {
        tasks.push_back(task);
        nextId = max(nextId, task.id + 1);
      }
    }
    ifstream dependencyFile(dataDir / "deps.txt");
    while (getline(dependencyFile, line)) {
      if (line.empty() || line[0] == '#') continue;
      const auto parts = split(line, '|');
      int dependent = 0;
      int prerequisite = 0;
      string error;
      if (parts.size() == 2 && parseInt(parts[0], dependent) && parseInt(parts[1], prerequisite)) {
        addDependency(dependent, prerequisite, error);
      }
    }
  }

  // Save all current data.
  bool save() const {
    fs::create_directories(dataDir);
    ofstream taskFile(dataDir / "tasks.txt");
    ofstream dependencyFile(dataDir / "deps.txt");
    if (!taskFile || !dependencyFile) return false;
    taskFile << "# id|title|category|deadline|minutes|energy|noise|needsInternet|completed|reschedule\n";
    for (const Task& t : tasks) {
      taskFile << t.id << '|' << t.title << '|' << t.category << '|' << t.deadline << '|'
               << t.minutes << '|' << t.energy << '|' << t.noiseLevel << '|'
               << (t.needsInternet ? 1 : 0) << '|' << (t.completed ? 1 : 0) << '|'
               << t.rescheduleCount << '\n';
    }
    dependencyFile << "# dependent|prerequisite\n";
    for (const Dependency& d : dependencies) {
      dependencyFile << d.dependent << '|' << d.prerequisite << '\n';
    }
    return true;
  }

  // Add a task and its prerequisites.
  int addTask(Task task, const vector<int>& prerequisites, string& error) {
    if (task.title.empty()) {
      error = "Title cannot be empty.";
      return 0;
    }
    if (hasPipe(task.title) || hasPipe(task.category) || hasPipe(task.deadline)) {
      error = "Title, category, and deadline cannot contain '|'.";
      return 0;
    }
    task.id = nextId++;
    tasks.push_back(task);
    for (int prerequisite : prerequisites) {
      if (!addDependency(task.id, prerequisite, error)) {
        tasks.pop_back();
        nextId--;
        removeDependenciesFor(task.id);
        return 0;
      }
    }
    if (!save()) {
      error = "Could not save task data.";
      return 0;
    }
    return task.id;
  }

  // Edit a task but keep its ID, completion state, and postpone count.
  bool editTask(int id, Task updated, const vector<int>& prerequisites, string& error) {
    Task* current = findTask(id);
    if (!current) {
      error = "Task id not found.";
      return false;
    }
    if (updated.title.empty() || hasPipe(updated.title) || hasPipe(updated.category) || hasPipe(updated.deadline)) {
      error = "Title, category, and deadline are invalid."; return false;
    }
    const auto oldDependencies = dependencies;
    removeDependenciesFor(id);
    for (int prerequisite : prerequisites) {
      if (!addDependency(id, prerequisite, error)) {
        dependencies = oldDependencies;
        return false;
      }
    }

    updated.id = id;
    updated.completed = current->completed;
    updated.rescheduleCount = current->rescheduleCount;
    *current = updated;

    if (!save()) {
      error = "Could not save task data.";
      return false;
    }

    return true;
  }

  // Complete a task only when all prerequisites are complete.
  bool completeTask(int id, string& error) {
    Task* task = findTask(id);
    if (!task) {
      error = "Task id not found.";
      return false;
    }
    if (task->completed) {
      error = "Task is already complete.";
      return false;
    }
    if (isBlocked(id)) {
      error = "Task is blocked. Complete all prerequisites first.";
      return false;
    }

    task->completed = true;
    if (!save()) {
      error = "Could not save task data.";
      return false;
    }

    return true;
  }

  // Delete a task and all dependency lines connected to it.
  bool deleteTask(int id, string& error) {
    if (!findTask(id)) {
      error = "Task id not found.";
      return false;
    }

    tasks.erase(remove_if(tasks.begin(), tasks.end(), [id](const Task& t) { return t.id == id; }), tasks.end());
    dependencies.erase(remove_if(dependencies.begin(), dependencies.end(), [id](const Dependency& d) {
      return d.dependent == id || d.prerequisite == id;
    }), dependencies.end());
    if (!save()) { error = "Could not save task data."; return false; }
    return true;
  }

  Task* findTask(int id) {
    for (Task& task : tasks) if (task.id == id) return &task;
    return nullptr;
  }
  const Task* findTask(int id) const {
    for (const Task& task : tasks) if (task.id == id) return &task;
    return nullptr;
  }
  const vector<Task>& allTasks() const { return tasks; }
  bool blocked(int id) const { return isBlocked(id); }

  // Return unfinished tasks that fit the user's current situation.
  vector<int> recommend(const UserState& state) const {
    vector<const Task*> candidates;
    for (const Task& task : tasks) {
      if (!task.completed && fits(task, state) && !isBlocked(task.id)) {
        candidates.push_back(&task);
      }
    }

    sort(candidates.begin(), candidates.end(), [](const Task* a, const Task* b) {
      return score(*a) > score(*b);
    });

    vector<int> ids;
    for (const Task* task : candidates) {
      ids.push_back(task->id);
    }

    return ids;
  }

  // Choose the best fitting combination of tasks for a time budget.
  vector<int> plan(const UserState& state, int budget) const {
    vector<const Task*> candidates;
    for (const Task& task : tasks) {
      if (!task.completed && task.minutes > 0 && task.minutes <= budget &&
          fits(task, state) && !isBlocked(task.id)) {
        candidates.push_back(&task);
      }
    }

    vector<int> values(budget + 1, 0);
    vector<vector<int>> selected(budget + 1);

    for (const Task* task : candidates) {
      for (int time = budget; time >= task->minutes; --time) {
        const int candidate = values[time - task->minutes] + static_cast<int>(score(*task));
        if (candidate > values[time]) {
          values[time] = candidate;
          selected[time] = selected[time - task->minutes];
          selected[time].push_back(task->id);
        }
      }
    }

    return selected[budget];
  }

  // Count completed tasks by category.
  map<string, int> categoryCounts() const {
    map<string, int> result;
    for (const Task& task : tasks) {
      if (task.completed) {
        result[categoryName(task)]++;
      }
    }

    return result;
  }

  // Add completed minutes by category.
  map<string, int> categoryMinutes() const {
    map<string, int> result;
    for (const Task& task : tasks) {
      if (task.completed) {
        result[categoryName(task)] += task.minutes;
      }
    }

    return result;
  }

 private:
  vector<Task> tasks;
  vector<Dependency> dependencies;
  int nextId = 1;
  fs::path dataDir;

  static fs::path findDataDir() {
    if (fs::exists("data")) return "data";
    if (fs::exists("../data")) return "../data";
    return "data";
  }
  static bool hasPipe(const string& value) { return value.find('|') != string::npos; }
  static string categoryName(const Task& task) { return task.category.empty() ? "(none)" : task.category; }

  static bool parseTask(const string& line, Task& task) {
    const auto parts = split(line, '|');
    if (parts.size() == 8) {
      bool completed = false;
      int oldEnvironment = 0;
      if (!parseInt(parts[0], task.id) || !parseInt(parts[4], task.energy) ||
          !parseInt(parts[5], oldEnvironment) || !parseBool(parts[6], completed) ||
          !parseInt(parts[7], task.rescheduleCount)) return false;
      if (task.id <= 0 || task.energy < 0 || task.energy > 2 || oldEnvironment < 0 || oldEnvironment > 2 ||
          task.rescheduleCount < 0) return false;
      task.title = trim(parts[1]); task.category = trim(parts[2]); task.deadline = trim(parts[3]);
      task.minutes = 1;
      task.noiseLevel = oldEnvironment == 1;
      task.needsInternet = oldEnvironment == 2;
      task.completed = completed;
      return !task.title.empty();
    }
    if (parts.size() != 10) return false;
    bool needsInternet = false, completed = false;
    if (!parseInt(parts[0], task.id) || !parseInt(parts[4], task.minutes) || !parseInt(parts[5], task.energy) ||
        !parseInt(parts[6], task.noiseLevel) || !parseBool(parts[7], needsInternet) ||
        !parseBool(parts[8], completed) || !parseInt(parts[9], task.rescheduleCount)) return false;
    if (task.id <= 0 || task.minutes < 0 || task.energy < 0 || task.energy > 2 ||
        task.noiseLevel < 0 || task.noiseLevel > 1 || task.rescheduleCount < 0 || !validDate(trim(parts[3]))) return false;
    task.title = trim(parts[1]); task.category = trim(parts[2]); task.deadline = trim(parts[3]);
    task.needsInternet = needsInternet; task.completed = completed;
    return !task.title.empty();
  }

  bool addDependency(int dependent, int prerequisite, string& error) {
    if (dependent == prerequisite) { error = "A task cannot depend on itself."; return false; }
    if (!findTask(dependent) || !findTask(prerequisite)) { error = "Every prerequisite must be an existing task."; return false; }
    if (any_of(dependencies.begin(), dependencies.end(), [dependent, prerequisite](const Dependency& d) {
      return d.dependent == dependent && d.prerequisite == prerequisite;
    })) return true;
    if (reaches(prerequisite, dependent)) { error = "Dependency would create a cycle."; return false; }
    dependencies.push_back({dependent, prerequisite});
    return true;
  }
  bool reaches(int from, int target) const {
    vector<int> seen;
    return reaches(from, target, seen);
  }
  bool reaches(int from, int target, vector<int>& seen) const {
    if (from == target) return true;
    if (find(seen.begin(), seen.end(), from) != seen.end()) return false;
    seen.push_back(from);
    for (const Dependency& d : dependencies)
      if (d.dependent == from && reaches(d.prerequisite, target, seen)) return true;
    return false;
  }
  bool isBlocked(int id) const {
    for (const Dependency& d : dependencies) if (d.dependent == id) {
      const Task* prerequisite = findTask(d.prerequisite);
      if (!prerequisite || !prerequisite->completed) return true;
    }
    return false;
  }
  void removeDependenciesFor(int id) {
    dependencies.erase(remove_if(dependencies.begin(), dependencies.end(), [id](const Dependency& d) {
      return d.dependent == id;
    }), dependencies.end());
  }
  static bool fits(const Task& task, const UserState& state) {
    return state.energy >= task.energy && state.noiseLevel >= task.noiseLevel && (!task.needsInternet || state.hasInternet);
  }
  static double score(const Task& task) {
    double result = task.rescheduleCount * 10.0;
    const int days = daysUntil(task.deadline);
    if (days < 0) result += 50;
    else if (days <= 1) result += 35;
    else if (days <= 3) result += 25;
    else if (days <= 7) result += 15;
    else if (days != 1000000) result += 5;
    return result + task.energy * 2;
  }
};

static string readLine(const string& prompt) {
  cout << prompt;
  string value;
  getline(cin, value);
  return trim(value);
}

static int readInt(const string& prompt, int minimum, int maximum) {
  while (true) {
    int value = 0;
    if (parseInt(readLine(prompt), value) && value >= minimum && value <= maximum) return value;
    cout << "  Invalid number. Enter a value from " << minimum << " to " << maximum << ".\n";
  }
}

static bool readYesNo(const string& prompt) {
  while (true) {
    bool value = false;
    if (parseBool(readLine(prompt), value)) return value;
    cout << "  Please answer yes or no.\n";
  }
}

static int readEnergy(const string& prompt) {
  while (true) {
    const string value = readLine(prompt);
    if (validEnergy(value)) return parseEnergy(value);
    cout << "  Please enter low, medium, or high.\n";
  }
}

static int readNoise(const string& prompt) {
  while (true) {
    const string value = lower(readLine(prompt));
    if (value == "quiet" || value == "q") return 0;
    if (value == "noisy" || value == "n") return 1;
    cout << "  Please enter quiet or noisy.\n";
  }
}

static string readDeadline(const string& prompt, const string& current = "") {
  while (true) {
    const string value = readLine(prompt);
    if (value.empty() && !current.empty()) return current;
    if (validDate(value)) return value;
    cout << "  Use YYYY-MM-DD, or leave it empty for no deadline.\n";
  }
}

static vector<int> readPrerequisites(const TaskManager& manager, const string& prompt) {
  while (true) {
    const string text = readLine(prompt);
    if (text.empty() || text == "0") return {};
    vector<int> ids;
    bool valid = true;
    for (const string& part : split(text, ',')) {
      int id = 0;
      if (!parseInt(part, id) || id <= 0 || !manager.findTask(id)) valid = false;
      else ids.push_back(id);
    }
    if (valid && !ids.empty()) {
      sort(ids.begin(), ids.end());
      ids.erase(unique(ids.begin(), ids.end()), ids.end());
      return ids;
    }
    cout << "  Enter existing task ids separated by commas, or 0 for none.\n";
  }
}

static void printTask(const Task& task, const TaskManager& manager) {
  cout << "  [" << task.id << "] " << task.title << (task.completed ? " (done)" : "") << "\n"
            << "      category: " << (task.category.empty() ? "(none)" : task.category)
            << "  deadline: " << (task.deadline.empty() ? "none" : task.deadline)
            << "  minutes: " << task.minutes << "\n"
            << "      energy: " << energyName(task.energy)
            << "  noise: " << (task.noiseLevel ? "noisy" : "quiet")
            << "  internet: " << (task.needsInternet ? "yes" : "no")
            << "  postponed: " << task.rescheduleCount;
  if (!task.completed && manager.blocked(task.id)) cout << "  [blocked]";
  cout << "\n";
}

static Task readTaskDetails() {
  Task task;
  task.title = readLine("  Title: ");
  task.category = readLine("  Category: ");
  task.deadline = readDeadline("  Deadline (YYYY-MM-DD, empty for none): ");
  task.minutes = readInt("  Duration in minutes: ", 1, 1440);
  task.energy = readEnergy("  Required energy [low/medium/high]: ");
  task.noiseLevel = readNoise("  Required noise level [quiet/noisy]: ");
  task.needsInternet = readYesNo("  Needs internet? [yes/no]: ");
  return task;
}

static void handleAdd(TaskManager& manager) {
  const Task task = readTaskDetails();
  const auto prerequisites = readPrerequisites(manager, "  Prerequisites (comma-separated ids, 0 = none): ");
  string error;
  const int id = manager.addTask(task, prerequisites, error);
  cout << (id ? "  Task added with id " + to_string(id) + ".\n" : "  Failed: " + error + "\n");
}

static void handleEdit(TaskManager& manager) {
  if (manager.allTasks().empty()) { cout << "  No tasks yet.\n"; return; }
  const int id = readInt("  Task id to edit: ", 1, 1000000000);
  Task* current = manager.findTask(id);
  if (!current) { cout << "  Task id not found.\n"; return; }
  Task updated = *current;
  const string title = readLine("  Title [" + current->title + "]: ");
  const string category = readLine("  Category [" + current->category + "]: ");
  if (!title.empty()) updated.title = title;
  if (!category.empty()) updated.category = category;
  updated.deadline = readDeadline("  Deadline [" + current->deadline + "]: ", current->deadline);
  const string minutes = readLine("  Minutes [" + to_string(current->minutes) + "]: ");
  if (!minutes.empty() && (!parseInt(minutes, updated.minutes) || updated.minutes < 1 || updated.minutes > 1440)) {
    cout << "  Minutes must be 1 to 1440.\n"; return;
  }
  const string energy = readLine("  Energy [" + energyName(current->energy) + "]: ");
  if (!energy.empty()) {
    if (!validEnergy(energy)) { cout << "  Invalid energy.\n"; return; }
    updated.energy = parseEnergy(energy);
  }
  const string noise = lower(readLine("  Noise [" + string(current->noiseLevel ? "noisy" : "quiet") + "]: "));
  if (!noise.empty()) {
    if (noise != "quiet" && noise != "q" && noise != "noisy" && noise != "n") { cout << "  Invalid noise.\n"; return; }
    updated.noiseLevel = noise == "noisy" || noise == "n";
  }
  const string internet = readLine("  Needs internet [" + string(current->needsInternet ? "yes" : "no") + "]: ");
  if (!internet.empty() && !parseBool(internet, updated.needsInternet)) { cout << "  Invalid yes/no value.\n"; return; }
  const auto prerequisites = readPrerequisites(manager, "  Prerequisites (comma-separated ids, 0 = none): ");
  string error;
  cout << (manager.editTask(id, updated, prerequisites, error) ? "  Task updated.\n" : "  Failed: " + error + "\n");
}

static UserState promptState() {
  UserState state;
  state.energy = readEnergy("  Energy [low/medium/high]: ");
  state.noiseLevel = readNoise("  Current noise [quiet/noisy]: ");
  state.hasInternet = readYesNo("  Internet available? [yes/no]: ");
  return state;
}

static void handleNow(const TaskManager& manager) {
  cout << "\n  Quick check-in\n";
  const auto ids = manager.recommend(promptState());
  if (ids.empty()) { cout << "\n  No matching tasks (blocked, wrong state, or all done).\n"; return; }
  cout << "\n  Suggested tasks:\n";
  for (int id : ids) printTask(*manager.findTask(id), manager);
}

static void handlePlan(const TaskManager& manager) {
  const int budget = readInt("  Available minutes: ", 1, 1440);
  const auto ids = manager.plan(promptState(), budget);
  if (ids.empty()) { cout << "  No fitting tasks with a duration.\n"; return; }
  int total = 0;
  cout << "\n  Plan:\n";
  for (int id : ids) { const Task* task = manager.findTask(id); printTask(*task, manager); total += task->minutes; }
  cout << "  Total planned time: " << total << " minutes.\n";
}

static void handleStats(const TaskManager& manager) {
  int completed = 0, debt = 0;
  for (const Task& task : manager.allTasks()) { completed += task.completed; debt += task.rescheduleCount >= 3; }
  cout << "\n  Stats\n  Total: " << manager.allTasks().size() << "  Done: " << completed
            << "  Pending: " << manager.allTasks().size() - completed
            << "\n  High time-debt (3+ postpones): " << debt << "\n  Completed by category:\n";
  for (const auto& item : manager.categoryCounts()) cout << "    " << item.first << ": " << item.second << "\n";
  cout << "  Completed minutes by category:\n";
  for (const auto& item : manager.categoryMinutes()) cout << "    " << item.first << ": " << item.second << "\n";
}

static void printHeader() {
  cout << "\n  +-------------------------------------+\n"
            << "  |              P R I O R O            |\n"
            << "  |   Your AI-powered activity partner  |\n"
            << "  +-------------------------------------+\n\n";
}

int main() {
  TaskManager manager;
  manager.load();
  bool running = true;
  while (running) {
    printHeader();
    cout << "  1. Add a task\n  2. What should I do now?\n  3. View all tasks\n"
              << "  4. Mark a task complete\n  5. Edit a task\n  6. Delete a task\n"
              << "  7. View stats\n  8. Plan tasks by available time\n  9. Chat with Prioro (AI)\n  0. Exit\n\n";
    const int choice = readInt("  Choice: ", 0, 9);
    cout << "\n";
    if (choice == 1) handleAdd(manager);
    else if (choice == 2) handleNow(manager);
    else if (choice == 3) {
      if (manager.allTasks().empty()) cout << "  No tasks yet.\n";
      else for (const Task& task : manager.allTasks()) printTask(task, manager);
    } else if (choice == 4) {
      const int id = readInt("  Task id to complete: ", 1, 1000000000);
      string error;
      cout << (manager.completeTask(id, error) ? "  Marked complete.\n" : "  " + error + "\n");
    } else if (choice == 5) handleEdit(manager);
    else if (choice == 6) {
      const int id = readInt("  Task id to delete: ", 1, 1000000000);
      if (readYesNo("  Delete this task? [yes/no]: ")) {
        string error;
        cout << (manager.deleteTask(id, error) ? "  Task deleted.\n" : "  " + error + "\n");
      }
    } else if (choice == 7) handleStats(manager);
    else if (choice == 8) handlePlan(manager);
    else if (choice == 9) {
      if (!readLine("  Message: ").empty()) cout << "\n  [AI offline stub] Use the recommendation menu for offline suggestions.\n";
    } else running = false;
    if (running) readLine("\n  Press Enter to return to menu...");
  }
  cout << "\n  Goodbye.\n";
}
