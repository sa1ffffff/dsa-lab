// Console checks for Tasks 1, 4, 5 and 6.
// Uses the same simulation code as the raylib window.

#include "relay_core.hpp"

#include <iostream>

void line() { cout << "------------------------------------------------------------" << endl; }

void printPlans(const Plans& p) {
    for (int r = 0; r < 3; r++) cout << "  " << robotName[r] << ": " << planText(p, r) << endl;
}

void printBoard(const Level& lv) {
    cout << "    ";
    for (int c = 0; c < colsOf(lv); c++) cout << char('A' + c) << ' ';
    cout << endl;
    for (int r = 0; r < rowsOf(lv); r++) {
        cout << "  " << r + 1 << ' ';
        for (int c = 0; c < colsOf(lv); c++) {
            Cell x = {r, c};
            char ch = lv.terrain[r][c];
            if (x == lv.engineer) ch = 'E';
            else if (x == lv.scout) ch = 'S';
            else if (x == lv.runner) ch = 'R';
            else if (x == lv.plate) ch = 'p';
            else if (x == lv.switchTile) ch = 's';
            else if (x == lv.gate) ch = 'G';
            else if (x == lv.core) ch = 'C';
            else if (x == lv.exit) ch = 'X';
            else if (x == lv.cartParking) ch = 'K';
            cout << ch << ' ';
        }
        cout << endl;
    }
}

// runs a plan to the end and returns the final sim
Sim runPlan(const Level& lv, const Plans& p, bool print) {
    Sim s;
    startRun(s, lv, p, print);
    while (stepTick(s) == ReplayResult::Running) {}
    cout << "Result: " << resultText(s.result) << " on tick " << s.tick << endl;
    return s;
}

int firstBlockedTick(const Sim& s, string& text) {
    for (const string& e : s.events)
        if (e.find("blocked") != string::npos) {
            text = e;
            return stoi(e.substr(5));
        }
    return -1;
}

int main() {
    Level lv = trainingLevel();

    // ---------------- Task 1 ----------------
    line();
    cout << "TASK 1 - BFS route A3 -> E3 (gate starts closed)" << endl;
    vector<Cell> path;
    findPath(lv, Cell{2, 0}, Cell{2, 4}, path);
    cout << "Route:";
    for (Cell c : path) cout << ' ' << cellName(c);
    cout << endl;

    Plans test;
    string why = appendRoute(lv, test, RUNNER, Cell{1, 2});
    cout << "Runner -> C2: " << (why == "" ? "ok" : "rejected (" + why + ")") << ", plan = " << planText(test, RUNNER) << endl;
    why = appendRoute(lv, test, RUNNER, Cell{7, 9});
    cout << "Runner -> out of board: rejected (" << why << "), plan = " << planText(test, RUNNER) << endl;
    why = appendRoute(lv, test, RUNNER, Cell{2, 0});
    cout << "Runner -> A3 (its own endpoint): " << (why == "" ? "ok" : why) << ", moves added = " << planOf(test, RUNNER).size() << endl;

    // ---------------- Task 4: successful plan ----------------
    line();
    cout << "TASK 4 - successful plan (entered with appendRoute / appendWait)" << endl;
    Plans good;
    appendRoute(lv, good, ENGINEER, Cell{1, 1});
    appendWait(good, ENGINEER);
    appendWait(good, ENGINEER);
    appendRoute(lv, good, ENGINEER, Cell{1, 0});
    appendRoute(lv, good, SCOUT, Cell{3, 1});
    appendRoute(lv, good, RUNNER, Cell{2, 4});
    printPlans(good);
    Plans ref = trainingPlan();
    bool same = true;
    for (int r = 0; r < 3; r++)
        if (planText(good, r) != planText(ref, r)) same = false;
    cout << "Matches trainingPlan(): " << (same ? "yes" : "no") << endl << endl;
    Sim okRun = runPlan(lv, good, true);

    // ---------------- Repair: remove both waits ----------------
    line();
    cout << "REPAIR - Engineer plan without the two waits" << endl;
    Plans broken = good;
    broken.engineer = {Cell{1, 1}, Cell{1, 0}};
    printPlans(broken);
    cout << "Prediction: tick 2, Engineer steps back to A2 and the gate closes before the Runner moves," << endl;
    cout << "            so C3 is blocked and Move C3 stays at the front of the Runner's queue." << endl << endl;
    Sim bad;
    startRun(bad, lv, broken, true);
    while (stepTick(bad) == ReplayResult::Running) {
        if (bad.tick == 2) {
            cout << "  >> after tick 2 Runner queue front: " << commandText(bad.q[RUNNER].front()) << endl;
        }
    }
    cout << "Result: " << resultText(bad.result) << " on tick " << bad.tick << endl;
    string firstText;
    cout << "First blocked tick: " << firstBlockedTick(bad, firstText) << "  (" << firstText << ")" << endl;

    line();
    cout << "REPAIR - fewest Engineer waits" << endl;
    int best = -1;
    for (int w = 0; w <= 3 && best == -1; w++) {
        Plans p = good;
        p.engineer.clear();
        p.engineer.push_back(Cell{1, 1});
        for (int i = 0; i < w; i++) p.engineer.push_back(nullopt);
        p.engineer.push_back(Cell{1, 0});
        Sim s;
        startRun(s, lv, p, false);
        while (stepTick(s) == ReplayResult::Running) {}
        cout << "  " << w << " wait(s): " << planText(p, ENGINEER) << "  ->  " << resultText(s.result) << " (tick " << s.tick << ")" << endl;
        if (s.result == ReplayResult::Delivered) best = w;
    }
    cout << "Minimum waits = " << best << endl << endl;
    Plans fixedPlan = good;
    fixedPlan.engineer = {Cell{1, 1}, nullopt, Cell{1, 0}};
    printPlans(fixedPlan);
    runPlan(lv, fixedPlan, true);

    // ---------------- Additional checks ----------------
    line();
    cout << "ADDITIONAL CHECKS (each starts from the successful plan)" << endl << endl;

    cout << "[1] Clear the Scout plan. Expected: cart blocks E3 on tick 4, Runner wins on tick 5" << endl;
    Plans p1 = good;
    p1.scout.clear();
    Sim s1 = runPlan(lv, p1, true);
    cout << "Observed: " << resultText(s1.result) << " on tick " << s1.tick << endl << endl;

    cout << "[2] Delay the Scout by one tick. Expected: cart frozen on E3, no delivery by tick 12" << endl;
    Plans p2 = good;
    p2.scout.insert(p2.scout.begin(), nullopt);
    Sim s2;
    startRun(s2, lv, p2, false);
    while (stepTick(s2) == ReplayResult::Running) {}
    for (const string& e : s2.events)
        if (e.find("Tick 1 |") == 0 || e.find("Tick 2 |") == 0 || e.find("Tick 4 | Runner") == 0 || e.find("Tick 12 | gate") == 0)
            cout << e << endl;
    cout << "Observed: " << resultText(s2.result) << " on tick " << s2.tick << ", cart at " << cellName(s2.cart) << endl << endl;

    cout << "[3] Append waypoint C2 to the Runner. Expected: rejected, plan unchanged" << endl;
    Plans p3 = good;
    string before = planText(p3, RUNNER);
    why = appendRoute(lv, p3, RUNNER, Cell{1, 2});
    cout << "appendRoute -> " << why << endl;
    cout << "Before: " << before << endl << "After:  " << planText(p3, RUNNER) << endl;
    cout << "Observed: " << (before == planText(p3, RUNNER) ? "plan intact" : "plan changed") << endl << endl;

    cout << "[4] Reset and repeat. Expected: identical events and outcome" << endl;
    Sim r1, r2;
    startRun(r1, lv, good, false);
    while (stepTick(r1) == ReplayResult::Running) {}
    startRun(r2, lv, good, false);   // reset = fresh state, same plans
    while (stepTick(r2) == ReplayResult::Running) {}
    cout << "Run 1: " << r1.events.size() << " events, " << resultText(r1.result) << " tick " << r1.tick << endl;
    cout << "Run 2: " << r2.events.size() << " events, " << resultText(r2.result) << " tick " << r2.tick << endl;
    cout << "Observed: " << (r1.events == r2.events ? "identical" : "different") << endl;

    // ---------------- Task 5 / 6 ----------------
    line();
    cout << "TASK 5/6 - procedural level" << endl;
    cout << "Enter seed: ";
    unsigned seed;
    cin >> seed;
    cout << seed << endl;

    mt19937 rng(seed);
    MazeStats st;
    vector<string> maze = carveMaze(rng, st);
    cout << "First maze from this seed:" << endl;
    for (string& row : maze) cout << "  " << row << endl;
    cout << "Visited rooms = " << st.rooms << ", carved passages = " << st.passages << ", floor tiles reachable by BFS = " << st.floorTiles << endl << endl;

    GenResult g = generateLevel(seed);
    for (const string& e : g.log) cout << "  " << e << endl;
    if (!g.ok) {
        cout << "Generation failed after " << g.attempt << " attempts, fixed map stays available" << endl;
        return 0;
    }
    cout << "Seed " << g.seed << " accepted on attempt " << g.attempt << endl;
    cout << "Maze counts: rooms " << g.stats.rooms << ", passages " << g.stats.passages << ", floor " << g.stats.floorTiles << endl;
    printBoard(g.level);
    cout << "  (E/S/R robots, p plate, s switch, G gate, C core, X exit, K cart parking)" << endl;
    vector<Cell> reach = reachableFrom(g.level, g.level.runner, true);
    bool coreCut = find(reach.begin(), reach.end(), g.level.core) == reach.end();
    cout << "Core unreachable with gate blocked: " << (coreCut ? "yes" : "no") << endl;
    cout << "Winning replay plan:" << endl;
    printPlans(g.plans);
    cout << endl;
    runPlan(g.level, g.plans, true);

    line();
    cout << "Same seed twice:" << endl;
    GenResult g2 = generateLevel(seed);
    cout << "Run 1: attempt " << g.attempt << ", run 2: attempt " << g2.attempt
         << " -> layouts " << (sameLevel(g.level, g2.level) ? "identical" : "different") << endl;

    cout << "Forced rejection:" << endl;
    GenResult gf = generateLevel(seed, true);
    cout << "ok = " << (gf.ok ? "true" : "false") << " after " << gf.attempt << " attempts" << endl;
    cout << "Message: Could not generate a winning board in 100 attempts. Fixed map still available." << endl;
    return 0;
}
