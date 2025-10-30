// exam_full_phase1.cpp
//
// Console-only C++ Online Exam Portal (Phase 1)
//
// FEATURES:
// - Admin menu is password protected.
// - Admin view is sorted by question ID for consistency.
// - Student test is shuffled for fairness.
// - Per-question timed exam with a visible live countdown.
// - Admin panel to Add, View (with IDs), and Delete questions.
// - Student panel (IDs are hidden from students).
// - Question IDs are auto-generated and incremented (1, 2, 3...).
// - Data Structures:
//   - Singly Linked List (QuestionList): Holds questions in memory.
//   - Binary Search Tree (ScoreBST): Holds scores for leaderboard display.
// - Persistence:
//   - questions.json: Stores the question bank.
//   - scores.json: Stores all student test results.
// - Cross-Platform Timed Input.
//
// BUILD (Windows MinGW):
//   g++ -std=c++17 exam_full_phase1.cpp -o exam_full_phase1.exe
//
// REQUIRED:
// - Put json.hpp (nlohmann::json single-header library) in the same folder.
//

// -----------------------------
// Include order note (important for MinGW/Windows):
// -----------------------------
#if defined(_WIN32) || defined(_WIN64)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h> // For Sleep(), console handles, and other Windows API functions
#include <conio.h>   // For _kbhit(), _getch() (non-blocking keyboard input on Windows)
#endif

// Standard C++ includes
#include <iostream>  // For cin, cout, endl (standard console I/O)
#include <string>    // For std::string class
#include <fstream>   // For ifstream, ofstream (file reading/writing)
#include <vector>    // For std::vector (used to shuffle questions)
#include <chrono>    // For std::chrono::system_clock (used for timestamps and timers)
#include <random>    // For std::random_device, std::mt19937 (high-quality shuffling)
#include <algorithm> // For std::shuffle and std::sort
#include <limits>    // For std::numeric_limits (used to clear cin buffer)
#include <cmath>     // For round() (used in percentage calculation)
#include <cctype>    // For isprint() (used in timed input)

// The single-header JSON library
#include "json.hpp"

// Use nlohmann's json type and the standard namespace
using json = nlohmann::json;
using namespace std;

// POSIX-specific includes (for Linux/macOS)
#if !defined(_WIN32) && !defined(_WIN64)
#include <sys/select.h> // For select() (non-blocking I/O on POSIX)
#include <unistd.h>     // For STDIN_FILENO (standard input file descriptor)
#endif

// -----------------------------
// DATA STRUCTURES
// -----------------------------

/**
 * @struct Question
 * @brief A node in the QuestionList linked list.
 * Holds all data for a single question.
 */
struct Question
{
    string id;
    string text;
    string options[4];
    string resource;  // e.g., a URL or book chapter to review
    int correctIndex; // 0-based (0-3)
    Question *next;   // Pointer to the next question in the list
};

/**
 * @class QuestionList
 * @brief A Singly Linked List to hold the questions.
 * This list will be sorted for the admin and shuffled for the student.
 */
class QuestionList
{
private:
    Question *head;
    Question *tail;

public:
    // Constructor initializes an empty list
    QuestionList() : head(nullptr), tail(nullptr) {}

    /**
     * @brief Appends a new question to the end (tail) of the list.
     */
    void addQuestion(const string &id, const string &qText, const string opts[4], const string &res, int correct)
    {
        // Create the new node
        Question *newQ = new Question;
        newQ->id = id;
        newQ->text = qText;
        for (int i = 0; i < 4; ++i)
            newQ->options[i] = opts[i];
        newQ->resource = res;
        newQ->correctIndex = correct;
        newQ->next = nullptr;

        // If list is empty, new node is both head and tail
        if (!head)
        {
            head = tail = newQ;
        }
        else
        {
            // Otherwise, append to the tail and update the tail pointer
            tail->next = newQ;
            tail = newQ;
        }
    }

    /**
     * @brief Deletes all nodes and frees their memory.
     */
    void clear()
    {
        Question *cur = head;
        while (cur)
        {
            Question *nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        head = tail = nullptr;
    }

    /**
     * @brief Iterates through the list and prints all questions and options.
     * This is for the ADMIN, so it *includes* the ID.
     */
    void displayAll() const
    {
        if (!head)
        {
            cout << "\nNo questions available.\n";
            return;
        }
        int i = 1;
        for (Question *t = head; t; t = t->next)
        {
            cout << "\nQ" << i++ << " [ID: " << t->id << "] : " << t->text << "\n";
            for (int j = 0; j < 4; ++j)
                cout << "  " << (j + 1) << ") " << t->options[j] << "\n";
            if (!t->resource.empty())
                cout << "  Resource: " << t->resource << "\n";
        }
    }

    /**
     * @brief Returns a pointer to the first question in the list.
     */
    Question *getHead() const { return head; }

    /**
     * @brief Destructor. Automatically calls clear() to prevent memory leaks.
     */
    ~QuestionList() { clear(); }
};

/**
 * @struct ScoreNode
 * @brief A node in the ScoreBST. Holds a student's name and score.
 */
struct ScoreNode
{
    string studentName;
    int score;
    ScoreNode *left;
    ScoreNode *right;
    ScoreNode(const string &n, int s) : studentName(n), score(s), left(nullptr), right(nullptr) {}
};

/**
 * @class ScoreBST
 * @brief A simple Binary Search Tree used to store and display the leaderboard.
 * Nodes are sorted by score.
 */
class ScoreBST
{
private:
    ScoreNode *root;

    /**
     * @brief Recursive helper to insert a new score node.
     */
    ScoreNode *insertNode(ScoreNode *node, const string &name, int score)
    {
        if (!node)
            return new ScoreNode(name, score);
        if (score < node->score)
        {
            node->left = insertNode(node->left, name, score);
        }
        else
        {
            node->right = insertNode(node->right, name, score);
        }
        return node;
    }

    /**
     * @brief Performs a REVERSE in-order traversal (Right, Node, Left).
     * This prints the nodes from highest score to lowest.
     */
    void inorderDesc(ScoreNode *node) const
    {
        if (!node)
            return;
        inorderDesc(node->right); // Go to highest scores first
        cout << "  " << node->studentName << "\t" << node->score << "\n";
        inorderDesc(node->left); // Then go to lower scores
    }

    /**
     * @brief Recursive helper to delete all nodes and free memory.
     */
    void freeNode(ScoreNode *node)
    {
        if (!node)
            return;
        freeNode(node->left);
        freeNode(node->right);
        delete node;
    }

public:
    ScoreBST() : root(nullptr) {}
    ~ScoreBST() { freeNode(root); }

    /**
     * @brief Public method to add a new score to the BST.
     */
    void addScore(const string &name, int score)
    {
        root = insertNode(root, name, score);
    }

    /**
     * @brief Public method to display the leaderboard (high to low).
     */
    void displayDescending() const
    {
        cout << "\n--- Leaderboard (High to Low) ---\n";
        inorderDesc(root);
        cout << "--------------------------------" << "\n";
    }
};

// -----------------------------
// UTILITIES
// -----------------------------

// ANSI escape codes for console colors
static const string COLOR_RESET = "\033[0m";
static const string COLOR_RED = "\033[31m";
static const string COLOR_GREEN = "\033[32m";
static const string COLOR_YELLOW = "\033[33m";
static const string COLOR_CYAN = "\033[36m";

/**
 * @brief Enables ANSI color processing on modern Windows terminals.
 */
void enableAnsiColorsOnWindows()
{
#if defined(_WIN32) || defined(_WIN64)
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE)
        return;
    DWORD dwMode = 0;
    if (!GetConsoleMode(hOut, &dwMode))
        return;
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
#endif
}

/**
 * @brief Helper function to remove leading/trailing whitespace from a string.
 */
string trim(const string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos)
        return ""; // String is all whitespace
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// -----------------------------
// JSON FILE HELPERS
// -----------------------------

// --- Function Prototypes (Forward Declarations) ---
json readQuestionsJson(const string &filename);
void writeQuestionsJson(const string &filename, const json &arr);
void loadQuestionsIntoListSorted(const string &filename, QuestionList &qList);
void loadQuestionsIntoListShuffled(const string &filename, QuestionList &qList);
string readLine(); // Declaring this here as it's used by adminMenu

/**
 * @brief Reads questions.json, finds the highest numeric ID, and returns the next number.
 * @return The next sequential ID as a string (e.g., "1", "2", "7").
 */
string getNextQuestionID(const string &filename)
{
    json arr = readQuestionsJson(filename);
    int maxId = 0;
    for (const auto &q : arr)
    {
        string idStr = q.value("id", "0");
        try
        {
            int idNum = stoi(idStr);
            if (idNum > maxId)
            {
                maxId = idNum;
            }
        }
        catch (...)
        {
            // Ignore non-numeric IDs
        }
    }
    return to_string(maxId + 1);
}

/**
 * @brief Deletes a question from the JSON file by its ID.
 * @return true if a question was found and deleted, false otherwise.
 */
bool deleteQuestionFromJson(const string &filename, const string &idToDelete)
{
    json arr = readQuestionsJson(filename);
    if (arr.empty())
        return false;

    json newArr = json::array();
    bool found = false;

    for (const auto &q : arr)
    {
        if (q.value("id", "") == idToDelete)
        {
            found = true;
        }
        else
        {
            newArr.push_back(q);
        }
    }

    if (found)
    {
        writeQuestionsJson(filename, newArr);
    }

    return found;
}

/**
 * @brief Safely reads a JSON array from a file.
 * @return A json array object. Returns an empty array on failure.
 */
json readQuestionsJson(const string &filename)
{
    ifstream fin(filename);
    if (!fin)
        return json::array();
    try
    {
        json j;
        fin >> j;
        if (!j.is_array())
            return json::array();
        return j;
    }
    catch (...)
    {
        return json::array();
    }
}

/**
 * @brief Writes a JSON array to a file, pretty-printed with 2 spaces.
 */
void writeQuestionsJson(const string &filename, const json &arr)
{
    ofstream fout(filename);
    fout << arr.dump(2);
    fout.close();
}

/**
 * @brief Appends a new student score record to the scores JSON file.
 */
void appendScoreJson(const string &filename, const string &student, int score, int total)
{
    json arr = json::array();
    ifstream fin(filename);
    if (fin)
    {
        try
        {
            fin >> arr;
        }
        catch (...)
        {
            arr = json::array();
        }
    }
    fin.close();

    json rec;
    rec["student"] = student;
    rec["score"] = score;
    rec["total"] = total;
    int pct = 0;
    if (total > 0)
        pct = (int)round((double)score * 100.0 / total);
    rec["percentage"] = pct;

    auto now = chrono::system_clock::now();
    time_t t = chrono::system_clock::to_time_t(now);
    tm gtm{};
#if defined(_WIN32) || defined(_WIN64)
    gmtime_s(&gtm, &t);
#else
    gmtime_r(&t, &gtm);
#endif
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &gtm);
    rec["ts"] = string(buf);

    arr.push_back(rec);
    ofstream fout(filename);
    fout << arr.dump(2);
    fout.close();
}

/**
 * @brief Loads all scores from the scores JSON into the in-memory BST.
 */
void loadScoresJsonToBST(const string &filename, ScoreBST &bst)
{
    ifstream fin(filename);
    if (!fin)
        return;
    try
    {
        json arr;
        fin >> arr;
        if (!arr.is_array())
            return;
        for (auto &it : arr)
        {
            string s = it.value("student", "");
            int sc = it.value("score", 0);
            bst.addScore(s, sc);
        }
    }
    catch (...)
    {
        return;
    }
}

// -----------------------------
// CORE LOGIC
// -----------------------------

/**
 * @brief [NEW] Loads questions from JSON and builds the list *sorted by ID*.
 * This is used for the Admin panel.
 */
void loadQuestionsIntoListSorted(const string &filename, QuestionList &qList)
{
    qList.clear();
    json arr = readQuestionsJson(filename);
    if (!arr.is_array() || arr.empty())
        return;

    // 1. Copy JSON objects into a std::vector
    vector<json> v;
    for (const auto &it : arr)
        v.push_back(it);

    // 2. Sort the vector by ID (numerically)
    sort(v.begin(), v.end(), [](const json &a, const json &b)
         {
        int idA = 0;
        int idB = 0;
        try { idA = stoi(a.value("id", "0")); } catch (...) {}
        try { idB = stoi(b.value("id", "0")); } catch (...) {}
        return idA < idB; });

    // 3. Build the linked list from the *sorted* vector
    for (const auto &item : v)
    {
        string id = item.value("id", "");
        string text = item.value("question", "");
        string opts[4];
        if (item.contains("options") && item["options"].is_array())
        {
            for (int k = 0; k < 4; ++k)
            {
                if ((int)item["options"].size() > k)
                    opts[k] = item["options"][k].get<string>();
                else
                    opts[k] = "";
            }
        }
        string res = item.value("resource", "");
        int correct = item.value("correctIndex", 0);
        qList.addQuestion(id, text, opts, res, correct);
    }
}

/**
 * @brief Loads questions from JSON into the linked list and *shuffles* them.
 * This is used for the Student test.
 */
void loadQuestionsIntoListShuffled(const string &filename, QuestionList &qList)
{
    qList.clear();
    json arr = readQuestionsJson(filename);
    if (!arr.is_array() || arr.empty())
        return;

    // 1. Copy JSON objects into a std::vector
    vector<json> v;
    for (const auto &it : arr)
        v.push_back(it);

    // 2. Shuffle the vector
    random_device rd;
    mt19937 g(rd());
    shuffle(v.begin(), v.end(), g);

    // 3. Build the linked list from the *shuffled* vector
    for (const auto &item : v)
    {
        string id = item.value("id", "");
        string text = item.value("question", "");
        string opts[4];
        if (item.contains("options") && item["options"].is_array())
        {
            for (int k = 0; k < 4; ++k)
            {
                if ((int)item["options"].size() > k)
                    opts[k] = item["options"][k].get<string>();
                else
                    opts[k] = "";
            }
        }
        string res = item.value("resource", "");
        int correct = item.value("correctIndex", 0);
        qList.addQuestion(id, text, opts, res, correct);
    }
}

/**
 * @brief Reads an integer within a time limit, showing a live countdown.
 * This is the core of the timed exam.
 * @return A pair<bool, int>.
 * - {true, value} if successful.
 * - {false, -1} if timed out or input was invalid.
 */
pair<bool, int> timedReadIntInRange(int lo, int hi, int seconds)
{
    if (seconds <= 0)
        seconds = 30; // Default fallback

#if defined(_WIN32) || defined(_WIN64)
    // --- Windows implementation using _kbhit() and _getch() ---
    string buffer;
    auto start = chrono::steady_clock::now();
    int last_remaining = seconds;
    cout << flush; // Ensure prompt is visible

    while (true)
    {
        // --- 1. Update Countdown Timer ---
        auto now = chrono::steady_clock::now();
        int elapsed = (int)chrono::duration_cast<chrono::seconds>(now - start).count();
        int remaining = seconds - elapsed;
        if (remaining < 0)
            remaining = 0;

        if (remaining != last_remaining)
        {
            cout << "\r" << COLOR_CYAN << "Time left: " << remaining << "s" << COLOR_RESET << "    ";
            cout.flush();
            last_remaining = remaining;
        }

        // --- 2. Check for Keyboard Input (non-blocking) ---
        while (_kbhit())
        {
            int ch = _getch(); // Read a single character

            if (ch == 13)
            { // Enter key
                cout << '\n';
                string line = trim(buffer);
                if (line.empty())
                    return {false, -1};
                try
                {
                    int x = stoi(line);
                    if (x < lo || x > hi)
                    {
                        cout << COLOR_YELLOW << "Please enter a number between " << lo << " and " << hi << "." << COLOR_RESET << "\n";
                        return {false, -1};
                    }
                    return {true, x};
                }
                catch (...)
                {
                    cout << "Invalid input.\n";
                    return {false, -1};
                }
            }
            else if (ch == 8)
            { // Backspace
                if (!buffer.empty())
                {
                    buffer.pop_back();
                    cout << "\b \b";
                }
            }
            else if (ch == 0 || ch == 224)
            {
                _getch();
            }
            else if (isprint(ch))
            {
                buffer.push_back((char)ch);
                cout << (char)ch;
            }
        }

        // --- 3. Check for Timeout ---
        if (remaining == 0)
        {
            cout << "\n";
            return {false, -1};
        }

        Sleep(50);
    }

#else
    // --- POSIX (Linux/macOS) implementation using select() ---
    int remaining = seconds;
    while (remaining >= 0)
    {
        cout << "\r" << COLOR_CYAN << "Time left: " << remaining << "s" << COLOR_RESET << "    ";
        cout.flush();

        fd_set set;
        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);

        struct timeval tv;
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int rv = select(STDIN_FILENO + 1, &set, NULL, NULL, &tv);

        if (rv == -1)
        {
            cout << "\n";
            return {false, -1};
        }
        else if (rv == 0)
        {
            remaining -= 1;
            if (remaining < 0)
            {
                cout << "\n";
                return {false, -1};
            }
            continue;
        }
        else
        {
            string line;
            if (!getline(cin, line))
            {
                cout << "\n";
                return {false, -1};
            }
            cout << "\n";
            line = trim(line);
            if (line.empty())
                return {false, -1};

            try
            {
                int x = stoi(line);
                if (x < lo || x > hi)
                {
                    cout << COLOR_YELLOW << "Please enter a number between " << lo << " and " << hi << "." << COLOR_RESET << "\n";
                    return {false, -1};
                }
                return {true, x};
            }
            catch (...)
            {
                cout << COLOR_YELLOW << "Invalid input.\n"
                     << COLOR_RESET;
                return {false, -1};
            }
        }
    }
    cout << "\n";
    return {false, -1};
#endif
}

/**
 * @brief Simple wrapper to read a full line of text.
 */
string readLine()
{
    string s;
    getline(cin, s);
    return s;
}

/**
 * @brief Appends a single new question object to the `questions.json` array.
 */
bool addQuestionToJsonFile(const string &filename, const string &id, const string &text, const string opts[4], const string &res, int correctIndex)
{
    json arr = readQuestionsJson(filename);

    json qj;
    qj["id"] = id;
    qj["question"] = text;
    qj["options"] = {opts[0], opts[1], opts[2], opts[3]};
    qj["correctIndex"] = correctIndex;
    qj["resource"] = res;

    arr.push_back(qj);
    writeQuestionsJson(filename, arr);
    return true;
}

/**
 * @brief Displays the main menu for the Admin.
 */
void adminMenu(QuestionList &qList, const string &qFilename, int &perQuestionSeconds)
{
    while (true)
    {
        cout << "\n"
             << COLOR_GREEN << "--- ADMIN MENU ---" << COLOR_RESET << "\n";
        cout << "1. Add Question\n"
             << "2. View Questions\n"
             << "3. Delete Question\n"
             << "4. Set per-question time (current: " << perQuestionSeconds << "s)\n"
             << "5. Export leaderboard CSV\n"
             << "6. Back\nChoice: ";

        int c;
        if (!(cin >> c))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << COLOR_YELLOW << "Invalid input." << COLOR_RESET << "\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (c == 1)
        {
            // --- Add Question ---
            string id = getNextQuestionID(qFilename);
            cout << COLOR_CYAN << "Auto-generating new Question ID: " << id << COLOR_RESET << "\n";

            cout << "Question text: ";
            string q = trim(readLine());
            string opts[4];
            for (int i = 0; i < 4; ++i)
            {
                cout << "Option " << (i + 1) << ": ";
                opts[i] = trim(readLine());
            }
            cout << "Resource (URL or short text) (optional): ";
            string res = trim(readLine());

            cout << "Correct option (1-4): ";
            int corr1;
            while (!(cin >> corr1) || corr1 < 1 || corr1 > 4)
            {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Enter a number between 1 and 4: ";
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            int corr0 = corr1 - 1;

            bool ok = addQuestionToJsonFile(qFilename, id, q, opts, res, corr0);
            if (ok)
            {
                cout << COLOR_GREEN << "Question saved with ID: " << id << COLOR_RESET << "\n";
            }
            else
            {
                cout << COLOR_YELLOW << "Failed to save.\n"
                     << COLOR_RESET;
            }
        }
        else if (c == 2)
        {
            // --- View Questions ---
            // This now displays the *sorted* list loaded in main.
            qList.displayAll();
        }
        else if (c == 3)
        {
            // --- Delete Question ---
            cout << "\n--- Delete Question ---\n";

            // This also displays the *sorted* list.
            qList.displayAll();

            cout << "\nEnter Question ID to delete (or 'c' to cancel): ";
            string idToDelete = trim(readLine());

            if (idToDelete.empty() || idToDelete == "c")
            {
                cout << "Delete cancelled.\n";
            }
            else
            {
                bool deleted = deleteQuestionFromJson(qFilename, idToDelete);
                if (deleted)
                {
                    cout << COLOR_GREEN << "Question ID " << idToDelete << " has been deleted from JSON." << COLOR_RESET << "\n";
                }
                else
                {
                    cout << COLOR_RED << "Question ID " << idToDelete << " was not found." << COLOR_RESET << "\n";
                }
            }
            cout << COLOR_YELLOW << "Note: List will update after exiting Admin menu." << COLOR_RESET << "\n";
        }
        else if (c == 4)
        {
            // --- Set Time ---
            cout << "Enter new per-question time in seconds (10 - 600): ";
            int t;
            while (!(cin >> t) || t < 10 || t > 600)
            {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Enter a number between 10 and 600: ";
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            perQuestionSeconds = t;
            cout << COLOR_GREEN << "Per-question time set to " << perQuestionSeconds << " seconds." << COLOR_RESET << "\n";
        }
        else if (c == 5)
        {
            // --- Export CSV ---
            string scoresFilename = "scores.json";
            ifstream fin(scoresFilename);
            if (!fin)
            {
                cout << COLOR_YELLOW << "No scores.json found to export." << COLOR_RESET << "\n";
                continue;
            }
            json arr;
            try
            {
                fin >> arr;
            }
            catch (...)
            {
                cout << COLOR_YELLOW << "scores.json malformed." << COLOR_RESET << "\n";
                continue;
            }

            ofstream fout("leaderboard_export.csv");
            fout << "student,score,total,percentage,ts\n";
            for (auto &it : arr)
            {
                fout << '"' << it.value("student", "") << '"' << ","
                     << it.value("score", 0) << ","
                     << it.value("total", 0) << ","
                     << it.value("percentage", 0) << ","
                     << it.value("ts", "") << "\n";
            }
            fout.close();
            cout << COLOR_GREEN << "Leaderboard exported to leaderboard_export.csv" << COLOR_RESET << "\n";
        }
        else
        {
            // --- Back ---
            break;
        }
    }
}

/**
 * @brief Runs the exam for a single student.
 * IDs are hidden from the student.
 */
void conductTest(const string &studentName, QuestionList &qList, ScoreBST &scores, const string &scoresFilename, int perQuestionSeconds)
{
    Question *q = qList.getHead();
    if (!q)
    {
        cout << COLOR_YELLOW << "No questions available." << COLOR_RESET << "\n";
        return;
    }

    int score = 0, total = 0;
    vector<string> wrongResources;
    vector<int> wrongQuestionNumbers;

    // Iterate through the (shuffled) linked list
    while (q)
    {
        ++total;

        // The [ID: ...] is REMOVED from the student's view.
        cout << "\n"
             << COLOR_CYAN << "Q" << total << " : " << COLOR_RESET << q->text << "\n";
        for (int i = 0; i < 4; ++i)
            cout << "  " << (i + 1) << ") " << q->options[i] << "\n";

        cout << COLOR_YELLOW;

        auto res = timedReadIntInRange(1, 4, perQuestionSeconds);
        cout << COLOR_RESET;

        if (!res.first)
        {
            // Failed: Timed out or invalid input
            cout << COLOR_RED << "No answer recorded for this question (timed out or invalid)." << COLOR_RESET << "\n";
            if (!q->resource.empty())
                wrongResources.push_back(q->resource);
            wrongQuestionNumbers.push_back(total);
        }
        else
        {
            // Success: Answer was given
            int ans = res.second;
            if ((ans - 1) == q->correctIndex)
            {
                cout << COLOR_GREEN << "Correct!" << COLOR_RESET << "\n";
                ++score;
            }
            else
            {
                cout << COLOR_RED << "Incorrect." << COLOR_RESET << "\n";
                if (!q->resource.empty())
                    wrongResources.push_back(q->resource);
                wrongQuestionNumbers.push_back(total);
            }
        }
        q = q->next;
    }

    // --- Test Finished ---
    cout << "\n"
         << COLOR_CYAN << studentName << " scored " << score << " out of " << total << "." << COLOR_RESET << "\n";

    appendScoreJson(scoresFilename, studentName, score, total);
    scores.addScore(studentName, score);

    if (!wrongResources.empty())
    {
        cout << "\nResources to review for incorrect answers:\n";
        for (size_t i = 0; i < wrongResources.size(); ++i)
            cout << "  " << i + 1 << ") " << wrongResources[i] << "\n";
    }

    if (!wrongQuestionNumbers.empty())
    {
        cout << "\nYou answered these question numbers incorrectly (based on the order you saw them):\n";
        for (size_t i = 0; i < wrongQuestionNumbers.size(); ++i)
        {
            cout << "  Q" << wrongQuestionNumbers[i] << (i + 1 == wrongQuestionNumbers.size() ? "\n" : ", ");
        }
    }
}

/**
 * @brief Handles the student-side logic.
 */
void studentMenu(QuestionList &qList, ScoreBST &scores, const string &scoresFilename, int perQuestionSeconds)
{
    cout << "Enter your name: ";
    string name = trim(readLine());
    if (name.empty())
    {
        cout << COLOR_YELLOW << "Name cannot be empty." << COLOR_RESET << "\n";
        return;
    }

    // **CRITICAL**: This function *still* calls the SHUFFLED loader.
    // It ignores the sorted list used by the admin and creates its own
    // temporary, shuffled list for the test.
    loadQuestionsIntoListShuffled("questions.json", qList);

    conductTest(name, qList, scores, scoresFilename, perQuestionSeconds);
}

// -----------------------------
// MAIN
// -----------------------------
int main()
{
    ios::sync_with_stdio(false);

    // [NEW] Define your hardcoded admin password here
    const string ADMIN_PASSWORD = "admin123";

    enableAnsiColorsOnWindows();

    const string qFilename = "questions.json";
    const string scoresFilename = "scores.json";

    QuestionList qList;
    ScoreBST scores;

    int perQuestionSeconds = 30;

    // Load initial data on startup (SORTED for admin)
    loadQuestionsIntoListSorted(qFilename, qList);
    loadScoresJsonToBST(scoresFilename, scores);

    // Main menu loop
    while (true)
    {
        cout << "\n"
             << COLOR_GREEN << "=== ONLINE EXAM PORTAL (Phase 1) ===" << COLOR_RESET << "\n";
        cout << "1. Admin\n"
             << "2. Student\n"
             << "3. View Leaderboard\n"
             << "4. Exit\nChoice: ";

        int ch;
        if (!(cin >> ch))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << COLOR_YELLOW << "Invalid input." << COLOR_RESET << "\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (ch == 1)
        {
            // --- [MODIFIED] Admin Password Check ---
            cout << COLOR_YELLOW << "Enter admin password: " << COLOR_RESET;
            string pass_attempt = trim(readLine()); // Read password attempt

            if (pass_attempt == ADMIN_PASSWORD)
            {
                // Password is correct, show the admin menu
                cout << COLOR_GREEN << "Access Granted." << COLOR_RESET << "\n";
                adminMenu(qList, qFilename, perQuestionSeconds);

                // After admin makes changes, reload the *SORTED* list
                loadQuestionsIntoListSorted(qFilename, qList);
            }
            else
            {
                // Password is wrong
                cout << COLOR_RED << "Access Denied." << COLOR_RESET << "\n";
                // We do nothing, and the loop will just show the main menu again.
            }
        }
        else if (ch == 2)
        {
            // --- Student ---
            // The studentMenu calls its OWN loader
            // (loadQuestionsIntoListShuffled) internally.
            studentMenu(qList, scores, scoresFilename, perQuestionSeconds);
        }
        else if (ch == 3)
        {
            // --- Leaderboard ---
            ScoreBST temp;
            loadScoresJsonToBST(scoresFilename, temp);
            temp.displayDescending();
        }
        else
        {
            // --- Exit ---
            break;
        }
    }

    cout << COLOR_CYAN << "Goodbye." << COLOR_RESET << "\n";
    return 0;
}