#pragma once

// Core Relay simulation. No raylib in here, so the console tests and the
// window both call exactly the same code.

#include "relay_support.hpp"

#include <queue>
#include <random>
#include <string>
#include <vector>

using namespace std;
using namespace relay;

enum Robot { ENGINEER = 0, SCOUT = 1, RUNNER = 2 };
extern const char* robotName[3];

typedef Plans::Command Command;   // Move = cell, Wait = nullopt

// ---------- board helpers ----------
int rowsOf(const Level& lv);
int colsOf(const Level& lv);
bool inside(const Level& lv, Cell c);
bool isWall(const Level& lv, Cell c);
string cellName(Cell c);              // {2,0} -> "A3"

// ---------- Task 1: BFS ----------
// route from start to goal (start not included). false if unreachable.
bool findPath(const Level& lv, Cell start, Cell goal, vector<Cell>& path, bool blockGate = false);
// every floor tile reachable from start
vector<Cell> reachableFrom(const Level& lv, Cell start, bool blockGate);

// ---------- Task 2: editable plans ----------
Cell startOf(const Level& lv, int robot);
vector<Command>& planOf(Plans& p, int robot);
const vector<Command>& planOf(const Plans& p, int robot);
Cell plannedEnd(const Level& lv, const Plans& p, int robot);
// appends a BFS route to goal. returns "" if ok, otherwise why it was rejected
string appendRoute(const Level& lv, Plans& p, int robot, Cell goal);
void appendWait(Plans& p, int robot);
string planText(const Plans& p, int robot);
string commandText(const Command& c);

// ---------- Task 3: one simulation tick ----------
struct Sim {
    Level lv;
    Cell pos[3];
    Cell cart;
    bool cartFrozen;
    bool gateOpen;
    bool hasCore;
    int tick;
    ReplayResult result;
    queue<Command> q[3];

    // what happened to each robot on the last tick
    bool blocked[3];
    Cell blockedCell[3];
    string blockedWhy[3];

    vector<string> events;   // full run history
    bool printEvents;        // echo events to cout
};

void startRun(Sim& s, const Level& lv, const Plans& p, bool print = false);
ReplayResult stepTick(Sim& s);
string resultText(ReplayResult r);

// ---------- Task 5 / 6: generation ----------
struct MazeStats {
    int rooms;        // visited rooms
    int passages;     // walls carved between rooms
    int floorTiles;   // floor tiles reachable by BFS from (1,1)
};

vector<string> carveMaze(mt19937& rng, MazeStats& st);

struct GenResult {
    bool ok;
    unsigned seed;
    int attempt;          // accepted attempt number (or attempts used)
    Level level;
    Plans plans;          // winning replay plan
    int deliveryTick;
    MazeStats stats;
    vector<string> log;   // why each attempt was rejected
};

GenResult generateLevel(unsigned seed, bool forceReject = false);
bool sameLevel(const Level& a, const Level& b);
