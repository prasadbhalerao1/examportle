## Console C++ Online Exam Portal (Phase 1)

A console-only exam system with an admin panel, a timed student test, and a leaderboard. Questions and scores are persisted in JSON files.

### Build (Windows MinGW)
```bash
g++ -std=c++17 exam_full_phase1.cpp -o exam_full_phase1.exe
```
Place `json.hpp` (nlohmann single-header) next to the source.

### Run
```bash
./exam_full_phase1.exe
```

## Files
- `exam_full_phase1.cpp`: Application source
- `questions.json`: Question bank (array of objects)
- `scores.json`: Test attempts (array of objects, auto-appended)

## Modules (6 total, 2 per slide)

### 1) QuestionList (Singly Linked List)
Purpose: In-memory store of questions; supports display for admin and is populated via loaders (sorted/shuffled).

Pseudocode:
```text
struct Question { id, text, options[4], resource, correctIndex, next }
class QuestionList:
  init(): head=null, tail=null
  addQuestion(id, text, opts[4], res, correct):
    node = new Question(...)
    if head is null: head=tail=node else: tail.next=node; tail=node
  clear():
    walk nodes and delete
  displayAll():
    if empty: print 'No questions'; return
    i=1; for t from head: print Q(i++) [ID: t.id], options, resource
  getHead(): return head
```

### 2) ScoreBST (Leaderboard Binary Search Tree)
Purpose: Keeps scores in a BST; printed in descending order via reverse in-order traversal.

Pseudocode:
```text
struct ScoreNode { studentName, score, left, right }
class ScoreBST:
  addScore(name, score): root = insert(root, name, score)
  insert(node, name, score):
    if node is null: return new ScoreNode
    if score < node.score: node.left = insert(node.left,...)
    else: node.right = insert(node.right,...)
    return node
  displayDescending():
    inorderDesc(node): right, print(name, score), left
```

### 3) JSON Persistence (questions.json, scores.json)
Purpose: Safe read/write of arrays; append scores with UTC timestamp.

Pseudocode:
```text
readQuestionsJson(file):
  ifstream; on fail: return []
  try parse JSON; if not array: return []
  return array

writeQuestionsJson(file, arr):
  ofstream << pretty JSON

appendScoreJson(file, student, score, total):
  arr = read existing [] if fail
  pct = round(score*100/total) if total>0 else 0
  ts = UTC ISO8601 now
  push {student, score, total, percentage: pct, ts}
  write back
```

### 4) Loading Strategies (Sorted vs Shuffled)
Purpose: Admin sees questions sorted by numeric `id`; students get a shuffled order for fairness.

Pseudocode:
```text
loadQuestionsIntoListSorted(file, qList):
  arr = readQuestionsJson
  v = copy arr to vector
  sort v by int(id)
  for each item in v: qList.addQuestion(...)

loadQuestionsIntoListShuffled(file, qList):
  arr = readQuestionsJson
  v = copy arr to vector
  shuffle(v) with mt19937
  for each item in v: qList.addQuestion(...)
```

### 5) Timed Input with Live Countdown
Purpose: Read a numeric answer [1..4] with a per-question time limit; shows countdown, handles timeout.

Pseudocode:
```text
TimedReadIntInRange(lo, hi, seconds):
  start timer
  while time remains:
    print/update "Time left: Xs" when changed
    if key available (platform-specific):
      read chars to buffer; handle backspace; on Enter:
        line = trim(buffer)
        if empty or invalid or out of range: return {false,-1}
        else return {true, value}
    if time expired: return {false,-1}
```

### 6) Menus and Test Flow (Admin, Student, Leaderboard)
Purpose: Top-level UI: Admin maintains bank and settings; Student takes test; Leaderboard displays scores.

Pseudocode:
```text
main():
  enable ANSI colors (Windows)
  loadQuestionsIntoListSorted(questions.json, qList)
  loadScoresJsonToBST(scores.json, scores)
  loop:
    print main menu
    if Admin:
      adminMenu(qList, questions.json, perQuestionSeconds)
      reload sorted list (reflect changes)
    if Student:
      studentMenu(qList, scores, scores.json, perQuestionSeconds)
    if Leaderboard:
      load scores to temp BST; displayDescending
    if Exit: break

adminMenu(...):
  options: Add, View, Delete, Set Time, Export CSV, Back

studentMenu(...):
  prompt name; loadQuestionsIntoListShuffled; conductTest(name,...)
```

## JSON Shapes
- Question: `{ "id": "1", "question": "...", "options": ["A","B","C","D"], "correctIndex": 0..3, "resource": "..." }`
- Score: `{ "student": "Alice", "score": 7, "total": 10, "percentage": 70, "ts": "YYYY-MM-DDTHH:MM:SSZ" }`

## Notes for Presentation (2 modules per slide)
- Slide 1: QuestionList, ScoreBST
- Slide 2: JSON Persistence, Loading Strategies
- Slide 3: Timed Input, Menus & Test Flow

## Limitations / Future Work
- Persist admin settings (per-question time) to JSON
- Replace `using namespace std` with explicit `std::`
- Pass filenames consistently (avoid hardcoding in student flow)
- Input validation for blank questions/options on Admin add
- Consider `unique_ptr` to simplify memory management

---

## Project Overview
This is a console-based C++ Online Exam Portal (Phase 1). It supports two roles:
- Admin: Maintain the question bank (add/view/delete), configure per-question time, export leaderboard.
- Student: Take a timed MCQ test where questions are presented in a shuffled order.

The system persists data using two JSON files:
- `questions.json`: A list of question objects.
- `scores.json`: A list of test attempts (for the leaderboard and export).

The console includes a live countdown per question and immediate feedback (correct/incorrect). A simple Binary Search Tree stores scores in memory for fast high-to-low leaderboard printing.

## Key Features
- Timed per-question input with live countdown and non-blocking input.
- Admin-sorted question list by numeric `id` for consistent management.
- Student-shuffled test order for fairness.
- Persistent storage of questions and scores.
- Leaderboard (descending by score) and CSV export.
- ANSI color output with Windows enabling for better UX.

## Architecture and Flow
- Data Structures:
  - `QuestionList` (Singly Linked List) for questions in memory.
  - `ScoreBST` (Binary Search Tree) for scores in memory.
- Persistence:
  - JSON read/write via nlohmann `json.hpp` single-header library.
- Views/Flows:
  - Admin (sorted list) vs Student (shuffled list) separation by loader functions.
- Timing/Input:
  - Windows: `_kbhit()` and `_getch()` for non-blocking; live countdown using `Sleep()` and `chrono`.
  - POSIX: `select()` on STDIN for non-blocking with 1s ticks.

### High-Level User Flows
- Admin Flow:
  1. Choose Admin from main menu.
  2. Add new question (auto-ID), View all (sorted), Delete by ID, Set per-question time, Export leaderboard.
  3. Return to main menu; the sorted list is reloaded to reflect changes.

- Student Flow:
  1. Choose Student from main menu, enter name.
  2. Questions load in a shuffled order; for each question: countdown shows, input is captured [1..4] or times out.
  3. Instant feedback is shown per question; after the test, score is shown.
  4. Score is appended to `scores.json`; `ScoreBST` is updated.

- Leaderboard Flow:
  1. Choose Leaderboard; scores are loaded from `scores.json` into a temporary BST.
  2. Reverse in-order traversal prints High → Low.

## Data Model Details
### Question Object
```json
{
  "id": "1",
  "question": "What is 2 + 2?",
  "options": ["3", "4", "5", "6"],
  "correctIndex": 1,
  "resource": "https://example.com/addition"
}
```
- `id`: String numeric identifier (auto-generated sequentially).
- `question`: The question text.
- `options`: Array of 4 strings.
- `correctIndex`: 0-based index (0..3) of the correct option.
- `resource`: Optional help URL or reference for review.

### Score Object
```json
{
  "student": "Alice",
  "score": 7,
  "total": 10,
  "percentage": 70,
  "ts": "2025-10-30T12:34:56Z"
}
```
- `student`: Name entered by the student.
- `score`: Correct answers count.
- `total`: Total questions answered.
- `percentage`: Rounded percentage.
- `ts`: UTC timestamp (ISO-8601, Zulu time).

## File Responsibilities
- `exam_full_phase1.cpp`:
  - Data structures: `Question`, `QuestionList`, `ScoreNode`, `ScoreBST`.
  - Utilities: color handling, `trim`, timed input, JSON helpers.
  - Admin menu: add/view/delete questions, set time, export CSV.
  - Student menu: prompt name, load shuffled list, conduct test.
  - Leaderboard: load scores JSON into BST and print descending.
- `questions.json`: Question bank the admin edits via the app.
- `scores.json`: Append-only score history for leaderboard/export.

## Timed Input Behavior
- Shows a live countdown updated every second.
- Accepts digits and backspace; Enter validates.
- Returns failure if:
  - Time runs out.
  - Input is empty or not a number.
  - Number is out of range [1..4].
- Windows uses `_kbhit()`/`_getch()` to avoid blocking; POSIX uses `select()`.

## Cross-Platform Notes
- Windows: ANSI colors are enabled by toggling console mode (modern terminals). On older consoles, color codes may not render.
- Linux/macOS: Uses `select()` for non-blocking input; ANSI works in most terminals.

## Admin Operations – Details
- Add Question:
  - Auto-generates next numeric `id` by scanning `questions.json`.
  - Prompts for question text, 4 options, optional resource, correct option.
  - Appends to `questions.json`.
- View Questions:
  - Displays from `QuestionList`, which was loaded sorted by numeric `id`.
- Delete Question:
  - Enter ID; the JSON array is rewritten without the matching object (if found).
- Set Per-Question Time:
  - Updates in-memory setting for the current run.
- Export Leaderboard CSV:
  - Reads `scores.json` and writes `leaderboard_export.csv` with header row.

## Student Test – Details
- Shuffled Load:
  - Each student session loads `questions.json` into a vector, shuffles with `mt19937`, and builds the linked list.
- Per Question:
  - Displays question and options; counts down; reads an answer or times out.
  - Immediate feedback (Correct/Incorrect).
  - Tracks wrong questions/resources for review after the test.
- Completion:
  - Prints score summary.
  - Appends attempt to `scores.json` with timestamp.

## Error Handling and Robustness
- JSON Read:
  - Any parse failure or non-array returns an empty array safely.
- Input Validation:
  - Menus recover from invalid input by clearing the input buffer.
  - Timed input validates range and numeric format.
- Memory Management:
  - `QuestionList::clear()` and `ScoreBST` destructor clean up allocations.

## Performance Notes
- Linked list and BST are simple and efficient for the current scale (classroom-size datasets).
- Sorting/shuffling operates on an in-memory vector derived from the JSON array.

## How to Add Questions Manually (Optional)
1. Open `questions.json` and add entries following the Question Object format.
2. Ensure `id` values are strings of increasing numbers.
3. Keep exactly 4 options and a valid `correctIndex` (0..3).

## Known Limitations and Suggested Improvements
- Hardcoded filename in student flow: pass `qFilename` into `studentMenu` to avoid using a string literal.
- Persist `perQuestionSeconds` to a small `settings.json` so the value survives restarts.
- Replace `using namespace std;` with explicit `std::` usage for clarity.
- Validate that question text and all options are non-empty in Admin add flow.
- Consider `unique_ptr` for nodes to simplify memory management.
- Enhance CSV export to escape/quote all fields if adding more text fields later.

## Troubleshooting
- Missing `json.hpp`:
  - Download nlohmann JSON single-header and place it next to the source file.
- Colors not showing on Windows:
  - Use Windows Terminal/PowerShell. Legacy `cmd.exe` may not support ANSI fully.
- Build errors with older compilers:
  - Ensure `-std=c++17` or higher and recent MinGW/GCC.

## FAQ
- Q: Can I show IDs to students?
  - A: The student view intentionally hides IDs to prevent bias; you can modify `conductTest` if required.
- Q: Can I have more than 4 options?
  - A: Phase 1 assumes exactly 4 options. Extending requires minor struct and JSON schema changes.
- Q: Are questions randomized each run?
  - A: Yes, the student list is shuffled each test session using `mt19937`.
- Q: Is partial credit or negative marking supported?
  - A: No, each question is either correct (1) or not (0) in Phase 1.
