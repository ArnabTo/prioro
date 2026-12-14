#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#include <direct.h>
#else
#include <unistd.h>
#endif

using namespace std;

const int MAX_TASKS = 100;
const int NEAR_DEADLINE_DAYS = 3;
const string FILE_NAME = "data/tasks.txt";
const string SUBMITTED_FILE = "data/submitted.txt";

struct Task {
    int id;
    string title;
    string deadline;
    int minutes;
    int energy;
    int noise;
    bool internet;
    bool done;
    int reschedule;
};

Task tasks[MAX_TASKS];
int taskCount = 0;
int nextId = 1;

void waitMilliseconds(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

void ensureDataDir() {
#ifdef _WIN32
    _mkdir("data");
#else
    mkdir("data", 0755);
#endif
}

int getTodayYmd() {
    time_t now = time(0);
    struct tm* t = localtime(&now);
    int y = t->tm_year + 1900;
    int m = t->tm_mon + 1;
    int d = t->tm_mday;
    return y * 10000 + m * 100 + d;
}

bool isValidYmd(int ymd) {
    int y = ymd / 10000;
    int m = (ymd / 100) % 100;
    int d = ymd % 100;
    if (y < 2000 || y > 2100) return false;
    if (m < 1 || m > 12) return false;
    if (d < 1 || d > 31) return false;
    return true;
}

bool parseDeadlineToYmd(const string& text, int& ymd) {
    if (text == "0" || text.empty()) return false;
    if ((int)text.length() != 8) return false;
    for (int i = 0; i < 8; i++) {
        if (text[i] < '0' || text[i] > '9') return false;
    }
    ymd = atoi(text.c_str());
    return isValidYmd(ymd);
}

int ymdToDayNumber(int ymd) {
    int y = ymd / 10000;
    int m = (ymd / 100) % 100;
    int d = ymd % 100;
    struct tm t;
    t.tm_year = y - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = d;
    t.tm_hour = 12;
    t.tm_min = 0;
    t.tm_sec = 0;
    t.tm_isdst = -1;
    time_t seconds = mktime(&t);
    return (int)(seconds / (60 * 60 * 24));
}

// Days from today until deadline (negative = overdue). 99999 = no real deadline.
int daysUntilDeadline(const string& deadline) {
    int ymd;
    if (!parseDeadlineToYmd(deadline, ymd)) return 99999;
    return ymdToDayNumber(ymd) - ymdToDayNumber(getTodayYmd());
}

string formatDeadline(const string& deadline) {
    int ymd;
    if (!parseDeadlineToYmd(deadline, ymd)) return "None";
    int y = ymd / 10000;
    int m = (ymd / 100) % 100;
    int d = ymd % 100;
    string s = "";
    s = s + to_string(y) + "-";
    if (m < 10) s = s + "0";
    s = s + to_string(m) + "-";
    if (d < 10) s = s + "0";
    s = s + to_string(d);
    return s;
}

void deadlineStatusLine(int daysLeft) {
    if (daysLeft < 0) cout << "      *** OVERDUE by " << (-daysLeft) << " day(s) ***\n";
    else if (daysLeft == 0) cout << "      *** DUE TODAY ***\n";
    else if (daysLeft <= NEAR_DEADLINE_DAYS)
        cout << "      *** Due in " << daysLeft << " day(s) ***\n";
}

void showDeadlineReminders() {
    cout << "\n  ===== Deadline reminder =====\n";
    bool any = false;

    for (int i = 0; i < taskCount; i++) {
        int daysLeft = daysUntilDeadline(tasks[i].deadline);
        if (daysLeft > NEAR_DEADLINE_DAYS) continue;

        any = true;
        cout << "  [" << tasks[i].id << "] " << tasks[i].title << "\n";
        cout << "      Due: " << formatDeadline(tasks[i].deadline) << "\n";
        deadlineStatusLine(daysLeft);
        cout << "\n";
    }

    if (!any) cout << "  No overdue or upcoming deadlines (next " << NEAR_DEADLINE_DAYS
                   << " days).\n";
    cout << "  =============================\n";
}

bool saveTasks() {
    ensureDataDir();
    ofstream file(FILE_NAME);
    if (!file) {
        cout << "  Could not save tasks. Run the program from the project folder.\n";
        return false;
    }
    file << "# id|title|deadline|minutes|energy|noise|needsInternet|completed|reschedule\n";
    for (int i = 0; i < taskCount; i++) {
        file << tasks[i].id << '|'
             << tasks[i].title << '|'
             << tasks[i].deadline << '|'
             << tasks[i].minutes << '|'
             << tasks[i].energy << '|'
             << tasks[i].noise << '|'
             << (tasks[i].internet ? 1 : 0) << '|'
             << (tasks[i].done ? 1 : 0) << '|'
             << tasks[i].reschedule << '\n';
    }
    return true;
}

bool parseTaskLine(const string& line, Task& task) {
    if (line.empty() || line[0] == '#') return false;

    string fields[11];
    int fieldCount = 0;
    string word = "";

    for (int i = 0; i <= (int)line.length(); i++) {
        if (i == (int)line.length() || line[i] == '|') {
            if (fieldCount < 11) fields[fieldCount] = word;
            fieldCount++;
            word = "";
        } else {
            word = word + line[i];
        }
    }

    if (fieldCount == 9) {
        task.id = atoi(fields[0].c_str());
        task.title = fields[1];
        task.deadline = fields[2];
        task.minutes = atoi(fields[3].c_str());
        task.energy = atoi(fields[4].c_str());
        task.noise = atoi(fields[5].c_str());
        task.internet = (atoi(fields[6].c_str()) == 1);
        task.done = (atoi(fields[7].c_str()) == 1);
        task.reschedule = atoi(fields[8].c_str());
        return true;
    }

    // old lines with category field (10 parts)
    if (fieldCount == 10) {
        task.id = atoi(fields[0].c_str());
        task.title = fields[1];
        task.deadline = fields[3];
        task.minutes = atoi(fields[4].c_str());
        task.energy = atoi(fields[5].c_str());
        task.noise = atoi(fields[6].c_str());
        task.internet = (atoi(fields[7].c_str()) == 1);
        task.done = (atoi(fields[8].c_str()) == 1);
        task.reschedule = atoi(fields[9].c_str());
        return true;
    }

    return false;
}

void loadTasksFromFile(bool showMessage) {
    taskCount = 0;
    nextId = 1;

    ifstream file(FILE_NAME);
    if (!file) {
        if (showMessage) cout << "  No task file yet. Add a task first.\n";
        return;
    }

    string line;
    while (taskCount < MAX_TASKS && getline(file, line)) {
        Task task;
        if (!parseTaskLine(line, task)) continue;
        if (task.done) continue;

        tasks[taskCount] = task;
        taskCount++;
        if (task.id >= nextId) nextId = task.id + 1;
    }

    if (showMessage) {
        cout << "  Loaded " << taskCount << " active task(s) from " << FILE_NAME << ".\n";
    }
}

int findTaskIndex(int id) {
    for (int i = 0; i < taskCount; i++) {
        if (tasks[i].id == id) return i;
    }
    return -1;
}

void appendSubmitted(const Task& task) {
    ensureDataDir();
    ofstream file(SUBMITTED_FILE, ios::app);
    if (!file) {
        cout << "  Could not write to " << SUBMITTED_FILE << ".\n";
        return;
    }
    file << task.id << '|'
         << task.title << '|'
         << task.deadline << '|'
         << task.minutes << '|'
         << task.energy << '|'
         << task.noise << '|'
         << (task.internet ? 1 : 0) << '|'
         << "1|"
         << task.reschedule << '\n';
}

void removeTaskAt(int index) {
    for (int j = index; j < taskCount - 1; j++) {
        tasks[j] = tasks[j + 1];
    }
    taskCount--;
}

void submitCompletedTask(int index) {
    Task finished = tasks[index];
    finished.done = true;
    appendSubmitted(finished);
    removeTaskAt(index);
    saveTasks();
    cout << "  Task submitted. Saved to " << SUBMITTED_FILE << ".\n";
}

void printOneTask(const Task& task) {
    cout << "  [" << task.id << "] " << task.title << "\n";
    cout << "      Deadline: " << formatDeadline(task.deadline) << "\n";
    int daysLeft = daysUntilDeadline(task.deadline);
    if (daysLeft <= NEAR_DEADLINE_DAYS) deadlineStatusLine(daysLeft);
    cout << "      Duration: " << task.minutes << " min\n";
}

void viewAllTasks() {
    if (taskCount == 0) {
        cout << "  (no active tasks)\n";
        return;
    }
    for (int i = 0; i < taskCount; i++) {
        printOneTask(tasks[i]);
        cout << "\n";
    }
}

void loadAndViewTasks() {
    cout << "\n  --- Load and View Tasks ---\n";
    loadTasksFromFile(false);
    ifstream check(FILE_NAME);
    if (!check) {
        cout << "  No " << FILE_NAME << " yet. Add a task first (option 1).\n";
        return;
    }
    cout << "  Loaded " << taskCount << " active task(s).\n\n";
    viewAllTasks();
}

void showLastTask() {
    if (taskCount == 0) return;
    Task task = tasks[taskCount - 1];
    cout << "\n  Task added successfully!\n";
    printOneTask(task);
    cout << "  Saved in: " << FILE_NAME << "\n";
}

string readLine(string message) {
    cout << message;
    string answer;
    if (!getline(cin, answer)) exit(0);
    return answer;
}

int readNumber(string message, int minimum, int maximum) {
    int number;
    cout << message;
    cin >> number;
    while (number < minimum || number > maximum) {
        cout << "  Please enter a number from " << minimum << " to " << maximum << ".\n";
        cout << message;
        cin >> number;
    }
    cin.ignore();
    return number;
}

string readDeadline() {
    while (true) {
        string input = readLine("  Deadline (YYYYMMDD, e.g. 20261220, or 0 for none): ");
        if (input.empty()) input = "0";
        if (input == "0") return "0";
        int ymd;
        if (parseDeadlineToYmd(input, ymd)) return input;
        cout << "  Invalid date. Use 8 digits like 20261220.\n";
    }
}

void addTaskScreen() {
    cout << "\n  --- Add a Task ---\n";
    if (taskCount >= MAX_TASKS) {
        cout << "  The task list is full.\n";
        return;
    }

    Task task;
    task.title = readLine("  Task title: ");
    if (task.title.empty()) {
        cout << "  The title cannot be empty.\n";
        return;
    }
    task.deadline = readDeadline();
    task.minutes = readNumber("  Duration in minutes: ", 1, 1440);

    task.id = nextId;
    task.energy = 1;
    task.noise = 0;
    task.internet = false;
    task.done = false;
    task.reschedule = 0;

    tasks[taskCount] = task;
    taskCount++;
    nextId++;

    if (!saveTasks()) {
        taskCount--;
        nextId--;
        return;
    }
    showLastTask();
}

void editTaskScreen() {
    cout << "\n  --- Edit a Task ---\n";
    if (taskCount == 0) {
        cout << "  No tasks to edit.\n";
        return;
    }
    viewAllTasks();
    int id = readNumber("  Task id to edit: ", 1, 99999);
    int index = findTaskIndex(id);
    if (index < 0) {
        cout << "  Task id not found.\n";
        return;
    }

    Task& task = tasks[index];
    cout << "  Press Enter to keep the current value.\n";

    string line = readLine("  New title [" + task.title + "]: ");
    if (!line.empty()) task.title = line;

    cout << "  Current deadline: " << formatDeadline(task.deadline) << "\n";
    cout << "  Enter new deadline (YYYYMMDD or 0 for none, Enter = keep): ";
    line = readLine("");
    if (!line.empty()) {
        if (line == "0") task.deadline = "0";
        else {
            int ymd;
            if (parseDeadlineToYmd(line, ymd)) task.deadline = line;
            else cout << "  Invalid date, deadline not changed.\n";
        }
    }

    line = readLine("  New duration in minutes (0 = keep): ");
    if (!line.empty()) {
        int m = atoi(line.c_str());
        if (m >= 1 && m <= 1440) task.minutes = m;
    }

    saveTasks();
    cout << "  Task updated.\n";
}

#ifdef _WIN32
void pollPauseKey(bool& paused) {
    while (_kbhit()) {
        int key = _getch();
        if (key == 'p' || key == 'P') paused = !paused;
    }
}
#endif

void runTimerForTask(const Task& task) {
    int left = task.minutes * 60;
    if (left < 1) left = 60;

    bool paused = false;

    cout << "\n  Working on: " << task.title << "\n";
    cout << "  Timer (" << task.minutes << " min).";
#ifdef _WIN32
    cout << " Press P to pause or resume.";
#endif
    cout << "\n\n";

    while (left >= 0) {
        int m = left / 60;
        int s = left % 60;

        if (paused) {
            cout << "\r  PAUSED at " << m << " min " << s << " sec (P = resume)   " << flush;
        } else {
            cout << "\r  Time left: " << m << " min " << s << " sec   " << flush;
        }

        if (left == 0) break;

#ifdef _WIN32
        for (int i = 0; i < 10; i++) {
            waitMilliseconds(100);
            pollPauseKey(paused);
        }
        if (!paused) left--;
#else
        waitMilliseconds(1000);
        if (!paused) left--;
#endif
    }
    cout << "\n  Timer finished.\n";
}

void startTaskScreen() {
    cout << "\n  --- Start a Task ---\n";
    if (taskCount == 0) {
        cout << "  No tasks. Use option 2 to load, or option 1 to add.\n";
        return;
    }

    viewAllTasks();
    int id = readNumber("  Task id to start: ", 1, 99999);
    int index = findTaskIndex(id);
    if (index < 0) {
        cout << "  Task id not found.\n";
        return;
    }

    Task task = tasks[index];
    runTimerForTask(task);
    submitCompletedTask(index);
}

int main() {
    loadTasksFromFile(false);
    showDeadlineReminders();

    while (true) {
        cout << "\n  ===== PRIORO =====\n";
        cout << "  1. Add a task\n";
        cout << "  2. Load and view all tasks\n";
        cout << "  3. Edit a task\n";
        cout << "  4. Start a task (timer, then submit)\n";
        cout << "  0. Exit\n\n";

        int choice = readNumber("  Choose an option: ", 0, 4);

        if (choice == 1) {
            addTaskScreen();
        } else if (choice == 2) {
            loadAndViewTasks();
        } else if (choice == 3) {
            editTaskScreen();
        } else if (choice == 4) {
            startTaskScreen();
        } else {
            cout << "\n  Thank you for using Prioro.\n";
            break;
        }
    }

    return 0;
}