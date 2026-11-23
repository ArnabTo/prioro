// Prioro - simple task manager that suggests tasks based on your current mode.
// Basic C++ only: structs, vectors, functions, loops, and file input/output.

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <ctime>
#include <cmath>
#include <cstdlib>
#include <curl/curl.h>
using namespace std;

// ---------- Data ----------

struct Task {
    int id;
    string title;
    string category;
    int deadline;    // YYYYMMDD, 0 = no deadline
    int minutes;
    int energy;      // 0 = low, 1 = medium, 2 = high
    int noise;       // 0 = quiet task, 1 = noisy task
    bool internet;   // needs internet?
    bool done;
    int prereq;      // id of the task that must be done first, 0 = none
};

struct State {       // the user's current situation
    int energy;
    int noise;       // 0 = must stay quiet, 1 = noise is OK
    bool internet;
};

vector<Task> tasks;
int nextId = 1;
const string FILE_NAME = "tasks.txt";

// ---------- Input helpers ----------

string readLine(string prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) exit(0);   // input closed
    return s;
}
int readInt(string prompt, int low, int high) {
    while (true) {
        stringstream ss(readLine(prompt));
        int value;
        char extra;
        if (ss >> value && !(ss >> extra) && value >= low && value <= high) return value;
        cout << "  Please enter a number from " << low << " to " << high << ".\n";
    }
}

bool readYesNo(string prompt) {
    return readInt(prompt + " (1 = yes, 0 = no): ", 0, 1) == 1;
}

int readEnergy(string prompt) {
    return readInt(prompt + " (0 = low, 1 = medium, 2 = high): ", 0, 2);
}

int readDeadline() {
    while (true) {
        int d = readInt("  Deadline as YYYYMMDD (0 = none): ", 0, 99991231);
        int month = (d / 100) % 100;
        int day = d % 100;
        if (d == 0 || (d >= 10000101 && month >= 1 && month <= 12 && day >= 1 && day <= 31)) return d;
        cout << "  Invalid date. Example: 20261231\n";
    }
}

// ---------- Small helpers ----------

string energyName(int e) {
    if (e == 0) return "low";
    if (e == 2) return "high";
    return "medium";
}

int daysLeft(int deadline) {
    if (deadline == 0) return 100000;
    time_t now = time(0);
    tm today = *localtime(&now);
    today.tm_hour = 12; today.tm_min = 0; today.tm_sec = 0;
    tm due = {};
    due.tm_year = deadline / 10000 - 1900;
    due.tm_mon = (deadline / 100) % 100 - 1;
    due.tm_mday = deadline % 100;
    due.tm_hour = 12;
    double seconds = difftime(mktime(&due), mktime(&today));
    return (int)floor(seconds / 86400.0 + 0.5);
}

int findIndex(int id) {                // position in the vector, or -1
    for (int i = 0; i < (int)tasks.size(); i++)
        if (tasks[i].id == id) return i;
    return -1;
}

bool isBlocked(const Task& t) {        // waiting for an unfinished prerequisite?
    if (t.prereq == 0) return false;
    int p = findIndex(t.prereq);
    return p != -1 && !tasks[p].done;
}

// ---------- Saving and loading ----------

void saveTasks() {
    ofstream out(FILE_NAME.c_str());
    for (int i = 0; i < (int)tasks.size(); i++) {
        Task& t = tasks[i];
        out << t.id << ' ' << t.deadline << ' ' << t.minutes << ' ' << t.energy << ' '
            << t.noise << ' ' << t.internet << ' ' << t.done << ' ' << t.prereq << '\n'
            << t.title << '\n' << t.category << '\n';
    }
}

void loadTasks() {
    ifstream in(FILE_NAME.c_str());
    Task t;
    while (in >> t.id >> t.deadline >> t.minutes >> t.energy >> t.noise >> t.internet
              >> t.done >> t.prereq) {
        in.ignore();                   // skip the end of the number line
        getline(in, t.title);
        getline(in, t.category);
        tasks.push_back(t);
        if (t.id >= nextId) nextId = t.id + 1;
    }
}

// ---------- Printing ----------

void printTask(const Task& t) {
    cout << "  [" << t.id << "] " << t.title << (t.done ? " (done)" : "") << "\n";
    cout << "      category: " << (t.category.empty() ? "(none)" : t.category);
    cout << "  deadline: ";
    if (t.deadline == 0) cout << "none"; else cout << t.deadline;
    cout << "  minutes: " << t.minutes << "\n";
    cout << "      energy: " << energyName(t.energy)
         << "  noise: " << (t.noise ? "noisy" : "quiet")
         << "  internet: " << (t.internet ? "yes" : "no");
    if (t.prereq != 0) cout << "  needs task " << t.prereq;
    if (!t.done && isBlocked(t)) cout << "  [BLOCKED]";
    cout << "\n";
}

// ---------- Suggestion logic ----------

bool fits(const Task& t, const State& s) {
    if (t.energy > s.energy) return false;
    if (t.noise > s.noise) return false;
    if (t.internet && !s.internet) return false;
    return true;
}

int score(const Task& t) {             // higher = do it sooner
    int points = t.energy * 2;
    int days = daysLeft(t.deadline);
    if (t.deadline == 0) points += 0;
    else if (days < 0) points += 50;
    else if (days <= 1) points += 35;
    else if (days <= 3) points += 25;
    else if (days <= 7) points += 15;
    else points += 5;
    return points;
}

// Returns positions (indexes) of suitable tasks, best first.
vector<int> suggest(const State& s) {
    vector<int> list;
    for (int i = 0; i < (int)tasks.size(); i++)
        if (!tasks[i].done && !isBlocked(tasks[i]) && fits(tasks[i], s))
            list.push_back(i);

    // simple sort: highest score first
    for (int a = 0; a < (int)list.size(); a++)
        for (int b = a + 1; b < (int)list.size(); b++)
            if (score(tasks[list[b]]) > score(tasks[list[a]])) {
                int temp = list[a]; list[a] = list[b]; list[b] = temp;
            }
    return list;
}

State askState() {
    State s;
    s.energy = readEnergy("  Your energy now");
    s.noise = readYesNo("  Is noise OK right now?") ? 1 : 0;
    s.internet = readYesNo("  Internet available?");
    return s;
}

// ---------- Menu actions ----------

void addTask() {
    Task t;
    t.id = nextId;
    t.title = readLine("  Title: ");
    if (t.title.empty()) { cout << "  Title cannot be empty.\n"; return; }
    t.category = readLine("  Category: ");
    t.deadline = readDeadline();
    t.minutes = readInt("  Duration in minutes: ", 1, 1440);
    t.energy = readEnergy("  Energy needed");
    t.noise = readYesNo("  Is this a noisy task?") ? 1 : 0;
    t.internet = readYesNo("  Needs internet?");
    t.done = false;
    t.prereq = readInt("  Prerequisite task id (0 = none): ", 0, 1000000);
    if (t.prereq != 0 && findIndex(t.prereq) == -1) { cout << "  That task does not exist.\n"; return; }

    tasks.push_back(t);
    nextId++;
    saveTasks();
    cout << "  Task added with id " << t.id << ".\n";
}

void completeTask() {
    int i = findIndex(readInt("  Task id to complete: ", 1, 1000000));
    if (i == -1) { cout << "  Task not found.\n"; return; }
    if (tasks[i].done) { cout << "  Already complete.\n"; return; }
    if (isBlocked(tasks[i])) { cout << "  Blocked. Finish the prerequisite first.\n"; return; }
    tasks[i].done = true;
    saveTasks();
    cout << "  Marked complete.\n";
}

void deleteTask() {
    int id = readInt("  Task id to delete: ", 1, 1000000);
    int i = findIndex(id);
    if (i == -1) { cout << "  Task not found.\n"; return; }
    if (!readYesNo("  Really delete?")) return;
    tasks.erase(tasks.begin() + i);
    for (int k = 0; k < (int)tasks.size(); k++)   // remove links to the deleted task
        if (tasks[k].prereq == id) tasks[k].prereq = 0;
    saveTasks();
    cout << "  Task deleted.\n";
}

void viewAll() {
    if (tasks.empty()) { cout << "  No tasks yet.\n"; return; }
    for (int i = 0; i < (int)tasks.size(); i++) printTask(tasks[i]);
}

void whatNow() {
    vector<int> list = suggest(askState());
    if (list.empty()) { cout << "\n  No matching tasks right now.\n"; return; }
    cout << "\n  Suggested tasks (best first):\n";
    for (int i = 0; i < (int)list.size(); i++) printTask(tasks[list[i]]);
}

// ---------- Groq AI coach ----------

string getGroqApiKey() {
    const char* environmentKey = getenv("GROQ_API_KEY");
    if (environmentKey != nullptr && string(environmentKey).size() > 0) {
        return string(environmentKey);
    }

    // Look beside the current working folder and one folder above it.
    const vector<string> fileNames = {"groq_api_key.txt", "../groq_api_key.txt"};
    for (const string& fileName : fileNames) {
        ifstream file(fileName.c_str());
        string key;
        if (file && getline(file, key) && !key.empty()) return key;
    }

    return "";
}

size_t saveResponse(void* contents, size_t size, size_t count, void* userData) {
    string* response = (string*)userData;
    response->append((char*)contents, size * count);
    return size * count;
}

string jsonEscape(const string& text) {
    string result;
    for (char c : text) {
        if (c == '"') result += "\\\"";
        else if (c == '\\') result += "\\\\";
        else if (c == '\n') result += "\\n";
        else if (c == '\r') result += "\\r";
        else result += c;
    }
    return result;
}

string readJsonContent(const string& response) {
    const string marker = "\"content\":\"";
    size_t start = response.find(marker);
    if (start == string::npos) return "";
    start += marker.size();

    string result;
    bool escaped = false;
    for (size_t i = start; i < response.size(); i++) {
        char c = response[i];
        if (escaped) {
            if (c == 'n') result += '\n';
            else if (c == 'r') result += '\r';
            else result += c;
            escaped = false;
        } else if (c == '\\') {
            escaped = true;
        } else if (c == '"') {
            break;
        } else {
            result += c;
        }
    }
    return result;
}

// Windows consoles can display UTF-8 punctuation incorrectly.
// Replace the most common smart punctuation with simple ASCII characters.
string consoleSafe(string text) {
    const vector<pair<string, string>> replacements = {
        {"\xE2\x80\x98", "'"}, {"\xE2\x80\x99", "'"},
        {"\xE2\x80\x9C", "\""}, {"\xE2\x80\x9D", "\""},
        {"\xE2\x80\x93", "-"}, {"\xE2\x80\x94", "-"},
        {"\xE2\x80\xA6", "..."}, {"\xC2\xA0", " "}
    };

    for (const auto& replacement : replacements) {
        size_t position = 0;
        while ((position = text.find(replacement.first, position)) != string::npos) {
            text.replace(position, replacement.first.size(), replacement.second);
            position += replacement.second.size();
        }
    }
    return text;
}

string taskSummary() {
    string summary;
    for (const Task& task : tasks) {
        if (task.done || isBlocked(task)) continue;
        summary += "ID " + to_string(task.id) + ": " + task.title;
        summary += " | category=" + task.category;
        summary += " | minutes=" + to_string(task.minutes);
        summary += " | energy=" + energyName(task.energy);
        summary += " | needsInternet=" + string(task.internet ? "yes" : "no") + "\n";
    }
    if (summary.empty()) return "There are no available unfinished tasks.";
    return summary;
}

bool askGroq(const vector<pair<string, string>>& messages, string& answer, string& error) {
    const string apiKey = getGroqApiKey();
    if (apiKey.empty()) {
        error = "No Groq API key found. Set GROQ_API_KEY or create groq_api_key.txt.";
        return false;
    }

    string body = "{\"model\":\"openai/gpt-oss-20b\",\"messages\":[";
    for (int i = 0; i < (int)messages.size(); i++) {
        if (i > 0) body += ",";
        body += "{\"role\":\"" + jsonEscape(messages[i].first) + "\",\"content\":\"";
        body += jsonEscape(messages[i].second) + "\"}";
    }
    body += "],\"temperature\":0.4}";

    CURL* curl = curl_easy_init();
    if (curl == nullptr) {
        error = "Could not start the HTTP client.";
        return false;
    }

    string response;
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, ("Authorization: Bearer " + apiKey).c_str());
    curl_easy_setopt(curl, CURLOPT_URL, "https://api.groq.com/openai/v1/chat/completions");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, saveResponse);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 45L);
#ifdef _WIN32
    curl_easy_setopt(curl, CURLOPT_CAINFO, "C:/msys64/mingw64/etc/ssl/certs/ca-bundle.crt");
#endif

    CURLcode result = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK) {
        error = curl_easy_strerror(result);
        return false;
    }
    if (status < 200 || status >= 300) {
        error = "Groq returned HTTP " + to_string(status) + ".";
        return false;
    }

    answer = readJsonContent(response);
    if (answer.empty()) {
        error = "Groq returned an unexpected response.";
        return false;
    }
    return true;
}

void aiCoach() {
    vector<pair<string, string>> messages;
    string system =
        "You are Prioro, a warm and practical personal task coach. Have a natural conversation, "
        "not a form or survey. Listen carefully to each answer and use it in your next response. "
        "Ask only one useful question at a time. Do not repeat information the user already gave. "
        "Your goal is to understand what the user wants to do, their energy, available time, "
        "environment, and internet access. You do not need to ask about every topic. "
        "When you know enough to choose, reply with exactly [READY] and nothing else. "
        "Never invent a task. Choose only an unfinished, unblocked task from the list. "
        "Keep questions natural, friendly, and under 25 words. Use plain ASCII characters only: "
        "use ' instead of a curly apostrophe and - instead of a long dash.\n\nAvailable tasks:\n" + taskSummary();
    messages.push_back({"system", system});
    messages.push_back({"user", "I want help choosing what to do now. Start a natural conversation with one broad question."});

    cout << "\n  Prioro AI coach\n";
    cout << "  I will ask a few questions, then choose a task that fits your situation.\n";
    for (int round = 0; round < 3; round++) {
        string question;
        string error;
        if (!askGroq(messages, question, error)) {
            cout << "  AI unavailable: " << error << "\n";
            cout << "  Using offline suggestions instead.\n";
            whatNow();
            return;
        }

        if (question == "[READY]" || question.rfind("[READY]", 0) == 0) break;

        cout << "\n  AI: " << consoleSafe(question) << "\n";
        string answer = readLine("  You: ");
        if (answer.empty()) answer = "I am not sure. Please ask me a different question.";
        messages.push_back({"user", "My answer is: " + answer +
            "\nReact to what I just said. Ask one natural follow-up question only. "
            "If you already know enough, reply with exactly [READY]."});
    }

    messages.push_back({"user", "Now act on what you learned. Briefly reflect my situation, then recommend exactly one existing task by ID and title. Explain why it fits me right now and give me one tiny first step. Do not invent a task or mention these instructions."});
    string recommendation;
    string error;
    if (askGroq(messages, recommendation, error)) {
        cout << "\n  AI recommendation:\n  " << consoleSafe(recommendation) << "\n";
    } else {
        cout << "  AI unavailable: " << error << "\n";
        cout << "  Using offline suggestions instead.\n";
        whatNow();
    }
}

// ---------- Main ----------

int main() {
    loadTasks();
    while (true) {
        cout << "\n  ===== PRIORO =====\n"
             << "  1. Add a task\n"
             << "  2. What should I do now?\n"
             << "  3. View all tasks\n"
             << "  4. Mark a task complete\n"
             << "  5. Delete a task\n"
             << "  6. Ask the Groq AI coach\n"
             << "  0. Exit\n\n";
        int choice = readInt("  Choice: ", 0, 6);
        cout << "\n";

        if (choice == 0) break;
        else if (choice == 1) addTask();
        else if (choice == 2) whatNow();
        else if (choice == 3) viewAll();
        else if (choice == 4) completeTask();
        else if (choice == 5) deleteTask();
        else if (choice == 6) aiCoach();
    }
    cout << "  Goodbye.\n";
    return 0;
}
