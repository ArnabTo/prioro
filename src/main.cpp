#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
using namespace std;

const int MAX_TASKS = 100;
const string FILE_NAME = "data/tasks.txt";

int numberFromText(string text) {
    int number = 0;
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] >= '0' && text[i] <= '9') {
            number = number * 10 + (text[i] - '0');
        }
    }
    return number;
}

// This class stores one task.
class Task {
public:
    int id;
    string title;
    string category;
    string deadline;
    int minutes;
    int energy;
    int noise;
    bool internet;
    bool done;
    int prereq;
    int reschedule;

    Task() {
        id = 0;
        deadline = "";
        minutes = 0;
        energy = 1;
        noise = 0;
        internet = false;
        done = false;
        prereq = 0;
        reschedule = 0;
    }
};

// This class stores all tasks and works with the task file.
class TaskManager {
public:
    Task tasks[MAX_TASKS];
    int taskCount;
    int nextId;

    TaskManager() {
        taskCount = 0;
        nextId = 1;
        loadTasks();
    }

    bool addTask(Task task) {
        if (taskCount >= MAX_TASKS) return false;

        task.id = nextId;
        tasks[taskCount] = task;

        taskCount++;
        nextId++;
        saveTasks();
        return true;
    }

    void showLastTask() {
        if (taskCount == 0) return;

        Task& task = tasks[taskCount - 1];
        cout << "\n  Task added successfully!\n";
        cout << "  ID: " << task.id << "\n";
        cout << "  Title: " << task.title << "\n";
        cout << "  Category: " << task.category << "\n";
        cout << "  Deadline: ";
        if (task.deadline == "0" || task.deadline.empty()) cout << "None\n";
        else cout << task.deadline << "\n";
        cout << "  Duration: " << task.minutes << " minutes\n";
        cout << "  Saved in: " << FILE_NAME << "\n";
    }

    void saveTasks() {
        ofstream file(FILE_NAME.c_str());
        if (!file) {
            cout << "  Could not open the task file.\n";
            return;
        }

        for (int i = 0; i < taskCount; i++) {
            Task& task = tasks[i];

            file << task.id << '|' << task.title << '|' << task.category << '|'
                 << task.deadline << '|' << task.minutes << '|' << task.energy << '|'
                 << task.noise << '|' << task.internet << '|' << task.done << '|'
                 << task.reschedule << '\n';
        }
    }

    void loadTasks() {
        ifstream file(FILE_NAME.c_str());
        if (!file) return;

        string line;
        while (taskCount < MAX_TASKS && getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;

            string fields[10];
            int fieldCount = 0;
            string word = "";

            for (int i = 0; i <= (int)line.length(); i++) {
                if (i == (int)line.length() || line[i] == '|') {
                    if (fieldCount < 10) fields[fieldCount] = word;
                    fieldCount++;
                    word = "";
                } else {
                    word += line[i];
                }
            }

            if (fieldCount != 10) continue;

            Task task;
            task.id = numberFromText(fields[0]);
            task.title = fields[1];
            task.category = fields[2];
            task.deadline = fields[3];
            task.minutes = numberFromText(fields[4]);
            task.energy = numberFromText(fields[5]);
            task.noise = numberFromText(fields[6]);
            task.internet = numberFromText(fields[7]) == 1;
            task.done = numberFromText(fields[8]) == 1;
            task.reschedule = numberFromText(fields[9]);

            tasks[taskCount] = task;
            taskCount++;
            if (task.id >= nextId) nextId = task.id + 1;
        }
    }
};

string readLine(string message) {
    cout << message;
    string answer;
    if (!getline(cin, answer)) exit(0);
    return answer;
}

// Reads a number and checks whether it is in the allowed range.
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

void addTaskScreen(TaskManager& manager) {
    cout << "\n  --- Add a Task ---\n";

    Task task;
    task.title = readLine("  Task title: ");
    if (task.title.empty()) {
        cout << "  The title cannot be empty.\n";
        return;
    }

    task.category = readLine("  Category: ");
    task.deadline = readLine("  Deadline (YYYYMMDD or 0 for none): ");
    if (task.deadline.empty()) task.deadline = "0";
    task.minutes = readNumber("  Duration in minutes: ", 1, 1440);

    if (manager.addTask(task)) {
        manager.showLastTask();
    } else {
        cout << "  The task list is full.\n";
    }
}

int main() {
    TaskManager manager;

    while (true) {
        cout << "\n  ===== PRIORO - PHASE 1 =====\n";
        cout << "  1. Add a task\n";
        cout << "  0. Exit\n\n";

        int choice = readNumber("  Choose an option: ", 0, 1);

        if (choice == 1) {
            addTaskScreen(manager);
        } else {
            cout << "\n  Thank you for using Prioro.\n";
            break;
        }
    }

    return 0;
}
