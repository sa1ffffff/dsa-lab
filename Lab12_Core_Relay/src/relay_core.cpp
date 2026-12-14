#include "relay_core.hpp"

#include <algorithm>
#include <iostream>

const char* robotName[3] = {"Engineer", "Scout", "Runner"};

// up, right, down, left (the order the manual asks for)
int dr[4] = {-1, 0, 1, 0};
int dc[4] = {0, 1, 0, -1};

// ================= board helpers =================

int rowsOf(const Level& lv) { return lv.terrain.size(); }
int colsOf(const Level& lv) { return lv.terrain.empty() ? 0 : lv.terrain[0].size(); }

bool inside(const Level& lv, Cell c) {
    return c.row >= 0 && c.row < rowsOf(lv) && c.col >= 0 && c.col < colsOf(lv);
}

bool isWall(const Level& lv, Cell c) {
    return lv.terrain[c.row][c.col] == '#';
}

string cellName(Cell c) {
    string s = "";
    s += char('A' + c.col);
    s += to_string(c.row + 1);
    return s;
}

// ================= Task 1: BFS =================

bool findPath(const Level& lv, Cell start, Cell goal, vector<Cell>& path, bool blockGate) {
    path.clear();
    if (!inside(lv, start) || !inside(lv, goal)) return false;
    if (isWall(lv, goal)) return false;
    if (start == goal) return true;   // zero moves

    int R = rowsOf(lv), C = colsOf(lv);
    vector<vector<bool>> visited(R, vector<bool>(C, false));
    vector<vector<Cell>> parent(R, vector<Cell>(C, Cell{-1, -1}));

    queue<Cell> q;
    q.push(start);
    visited[start.row][start.col] = true;   // mark when enqueued

    while (!q.empty()) {
        Cell cur = q.front(); q.pop();
        if (cur == goal) break;
        for (int d = 0; d < 4; d++) {
            Cell nxt = {cur.row + dr[d], cur.col + dc[d]};
            if (!inside(lv, nxt) || isWall(lv, nxt)) continue;
            if (blockGate && nxt == lv.gate) continue;
            if (visited[nxt.row][nxt.col]) continue;
            visited[nxt.row][nxt.col] = true;
            parent[nxt.row][nxt.col] = cur;
            q.push(nxt);
        }
    }
    if (!visited[goal.row][goal.col]) return false;

    // walk back from goal, then reverse. start is left out
    Cell cur = goal;
    while (!(cur == start)) {
        path.push_back(cur);
        cur = parent[cur.row][cur.col];
    }
    reverse(path.begin(), path.end());
    return true;
}

vector<Cell> reachableFrom(const Level& lv, Cell start, bool blockGate) {
    int R = rowsOf(lv), C = colsOf(lv);
    vector<vector<bool>> visited(R, vector<bool>(C, false));
    vector<Cell> out;
    queue<Cell> q;
    q.push(start);
    visited[start.row][start.col] = true;
    while (!q.empty()) {
        Cell cur = q.front(); q.pop();
        out.push_back(cur);
        for (int d = 0; d < 4; d++) {
            Cell nxt = {cur.row + dr[d], cur.col + dc[d]};
            if (!inside(lv, nxt) || isWall(lv, nxt)) continue;
            if (blockGate && nxt == lv.gate) continue;
            if (visited[nxt.row][nxt.col]) continue;
            visited[nxt.row][nxt.col] = true;
            q.push(nxt);
        }
    }
    return out;
}

// ================= Task 2: editable plans =================

Cell startOf(const Level& lv, int robot) {
    if (robot == ENGINEER) return lv.engineer;
    if (robot == SCOUT) return lv.scout;
    return lv.runner;
}

vector<Command>& planOf(Plans& p, int robot) {
    if (robot == ENGINEER) return p.engineer;
    if (robot == SCOUT) return p.scout;
    return p.runner;
}

const vector<Command>& planOf(const Plans& p, int robot) {
    if (robot == ENGINEER) return p.engineer;
    if (robot == SCOUT) return p.scout;
    return p.runner;
}

// last planned position. a Wait does not change it
Cell plannedEnd(const Level& lv, const Plans& p, int robot) {
    Cell end = startOf(lv, robot);
    for (const Command& c : planOf(p, robot))
        if (c) end = *c;
    return end;
}

string appendRoute(const Level& lv, Plans& p, int robot, Cell goal) {
    if (!inside(lv, goal)) return "out of bounds";
    if (isWall(lv, goal)) return cellName(goal) + " is a wall";

    Cell from = plannedEnd(lv, p, robot);
    vector<Cell> path;
    // planning goes through the gate and ignores moving robots
    if (!findPath(lv, from, goal, path, false)) return cellName(goal) + " is unreachable";

    for (Cell c : path) planOf(p, robot).push_back(c);   // empty if goal == from
    return "";
}

void appendWait(Plans& p, int robot) {
    planOf(p, robot).push_back(nullopt);
}

string commandText(const Command& c) {
    if (c) return cellName(*c);
    return "Wait";
}

string planText(const Plans& p, int robot) {
    string s = "";
    for (const Command& c : planOf(p, robot)) {
        if (!s.empty()) s += " -> ";
        s += commandText(c);
    }
    if (s.empty()) s = "(empty)";
    return s;
}

// ================= Task 3: simulation =================

string resultText(ReplayResult r) {
    if (r == ReplayResult::Delivered) return "DELIVERED";
    if (r == ReplayResult::Failed) return "FAILED";
    return "running";
}

void logEvent(Sim& s, string e) {
    s.events.push_back(e);
    if (s.printEvents) cout << e << endl;
}

void startRun(Sim& s, const Level& lv, const Plans& p, bool print) {
    s.lv = lv;
    s.pos[ENGINEER] = lv.engineer;
    s.pos[SCOUT] = lv.scout;
    s.pos[RUNNER] = lv.runner;
    s.cart = lv.cartParking;
    s.cartFrozen = false;
    s.gateOpen = (lv.engineer == lv.plate);
    s.hasCore = false;
    s.tick = 0;
    s.result = ReplayResult::Running;
    s.events.clear();
    s.printEvents = print;
    for (int r = 0; r < 3; r++) {
        s.q[r] = queue<Command>();
        for (const Command& c : planOf(p, r)) s.q[r].push(c);   // copy plan into FIFO queue
        s.blocked[r] = false;
        s.blockedCell[r] = Cell{-1, -1};
        s.blockedWhy[r] = "";
    }
}

// "" if robot r can step into "to" right now
string whyBlocked(Sim& s, int r, Cell to) {
    Cell from = s.pos[r];
    if (!inside(s.lv, to)) return "out of bounds";
    if (isWall(s.lv, to)) return "wall";
    if (abs(from.row - to.row) + abs(from.col - to.col) != 1) return "not adjacent";
    if (to == s.lv.gate && !s.gateOpen) return "closed gate";
    for (int o = 0; o < 3; o++)
        if (o != r && s.pos[o] == to) return string("occupied by ") + robotName[o];
    if (s.cart == to) return "cart";
    return "";
}

ReplayResult stepTick(Sim& s) {
    if (s.result != ReplayResult::Running) return s.result;
    s.tick++;

    // Engineer, Scout, Runner in this order. each one sees earlier changes
    for (int r = 0; r < 3; r++) {
        s.blocked[r] = false;
        string head = "Tick " + to_string(s.tick) + " | " + robotName[r] + " at " + cellName(s.pos[r]) + " | ";

        if (s.q[r].empty()) {
            logEvent(s, head + "no commands, stays");
            continue;
        }
        Command cmd = s.q[r].front();
        if (!cmd) {
            s.q[r].pop();
            logEvent(s, head + "Wait");
            continue;
        }

        Cell to = *cmd;
        string why = whyBlocked(s, r, to);
        if (why != "") {
            // stay and keep the Move for a retry
            s.blocked[r] = true;
            s.blockedCell[r] = to;
            s.blockedWhy[r] = why;
            logEvent(s, head + cellName(to) + " blocked by " + why + " | Move retained");
            continue;
        }

        // legal move
        Cell from = s.pos[r];
        s.pos[r] = to;
        s.q[r].pop();
        string effect = "";

        if (r == ENGINEER) {
            bool wasOpen = s.gateOpen;
            s.gateOpen = (s.pos[ENGINEER] == s.lv.plate);
            if (!wasOpen && s.gateOpen) effect = " | opens gate";
            if (wasOpen && !s.gateOpen) effect = " | gate closes";
        }
        if (r == SCOUT && to == s.lv.switchTile && !s.cartFrozen) {
            s.cartFrozen = true;
            effect = " | switch freezes cart at " + cellName(s.cart);
        }
        if (r == RUNNER && to == s.lv.core && !s.hasCore) {
            s.hasCore = true;
            effect = " | collects core";
        }
        logEvent(s, "Tick " + to_string(s.tick) + " | " + robotName[r] + " " + cellName(from) + " -> " + cellName(to) + effect);

        if (r == RUNNER && s.hasCore && to == s.lv.exit) {
            s.result = ReplayResult::Delivered;
            logEvent(s, "Tick " + to_string(s.tick) + " | Runner delivers the core | WIN");
            return s.result;   // stop right away
        }
    }

    // the cart moves last
    if (s.cartFrozen) {
        logEvent(s, "Tick " + to_string(s.tick) + " | Cart frozen at " + cellName(s.cart));
    } else {
        Cell other = (s.cart == s.lv.cartParking) ? s.lv.exit : s.lv.cartParking;
        bool taken = false;
        for (int o = 0; o < 3; o++)
            if (s.pos[o] == other) taken = true;
        if (taken) {
            logEvent(s, "Tick " + to_string(s.tick) + " | Cart stays at " + cellName(s.cart) + " (" + cellName(other) + " occupied)");
        } else {
            logEvent(s, "Tick " + to_string(s.tick) + " | Cart " + cellName(s.cart) + " -> " + cellName(other));
            s.cart = other;
        }
    }

    string state = "Tick " + to_string(s.tick) + " | gate " + (s.gateOpen ? "open" : "closed") +
                   " | core " + (s.hasCore ? "carried" : "not collected");
    if (s.tick >= tickLimit) {
        s.result = ReplayResult::Failed;
        state += " | deadline passed | FAILED";
    }
    logEvent(s, state);
    return s.result;
}

// ================= Task 5: seeded maze with iterative DFS =================

vector<string> carveMaze(mt19937& rng, MazeStats& st) {
    int N = 7;
    vector<string> g(N, string(N, '#'));
    vector<vector<bool>> visited(N, vector<bool>(N, false));
    st.rooms = 0;
    st.passages = 0;
    st.floorTiles = 0;

    vector<Cell> stk;
    g[1][1] = '.';
    visited[1][1] = true;
    st.rooms = 1;
    stk.push_back(Cell{1, 1});

    while (!stk.empty()) {
        Cell cur = stk.back();
        // unvisited rooms two tiles away, border stays intact (rows/cols 1..5)
        vector<int> cand;
        for (int d = 0; d < 4; d++) {
            int nr = cur.row + 2 * dr[d], nc = cur.col + 2 * dc[d];
            if (nr < 1 || nr > N - 2 || nc < 1 || nc > N - 2) continue;
            if (visited[nr][nc]) continue;
            cand.push_back(d);
        }
        if (cand.empty()) {
            stk.pop_back();
            continue;
        }
        uniform_int_distribution<int> pick(0, cand.size() - 1);
        int d = cand[pick(rng)];
        int nr = cur.row + 2 * dr[d], nc = cur.col + 2 * dc[d];
        g[cur.row + dr[d]][cur.col + dc[d]] = '.';   // the wall in between
        g[nr][nc] = '.';
        visited[nr][nc] = true;
        st.passages++;
        st.rooms++;
        stk.push_back(Cell{nr, nc});
    }

    Level tmp;
    tmp.terrain = g;
    tmp.gate = Cell{-1, -1};
    st.floorTiles = reachableFrom(tmp, Cell{1, 1}, false).size();
    return g;
}

// ================= Task 6: objectives + winning replay =================

vector<Command> toCommands(const vector<Cell>& route) {
    vector<Command> v;
    for (Cell c : route) v.push_back(c);
    return v;
}

bool sameLevel(const Level& a, const Level& b) {
    return a.terrain == b.terrain && a.engineer == b.engineer && a.scout == b.scout &&
           a.runner == b.runner && a.plate == b.plate && a.gate == b.gate &&
           a.switchTile == b.switchTile && a.core == b.core && a.exit == b.exit &&
           a.cartParking == b.cartParking;
}

GenResult generateLevel(unsigned seed, bool forceReject) {
    GenResult res;
    res.ok = false;
    res.seed = seed;
    res.attempt = 0;
    res.deliveryTick = 0;
    res.stats = MazeStats{0, 0, 0};

    mt19937 rng(seed);   // one engine, reused by every attempt

    for (int attempt = 1; attempt <= 100; attempt++) {
        res.attempt = attempt;
        string tag = "Attempt " + to_string(attempt) + ": ";

        MazeStats st;
        vector<string> maze = carveMaze(rng, st);
        if (st.rooms != 9 || st.passages != 8 || st.floorTiles != 17) {
            res.log.push_back(tag + "maze counts wrong");
            continue;
        }

        // Runner starts in a random carved room
        vector<Cell> rooms;
        for (int r = 1; r < 7; r += 2)
            for (int c = 1; c < 7; c += 2) rooms.push_back(Cell{r, c});
        uniform_int_distribution<int> pickRoom(0, rooms.size() - 1);
        Cell runner = rooms[pickRoom(rng)];

        Level lv;
        lv.terrain = maze;
        lv.runner = runner;
        lv.gate = Cell{-1, -1};

        // farthest floor tile by BFS distance, ties: smallest row, then smallest col
        vector<vector<int>> dist(7, vector<int>(7, -1));
        queue<Cell> q;
        q.push(runner);
        dist[runner.row][runner.col] = 0;
        while (!q.empty()) {
            Cell cur = q.front(); q.pop();
            for (int d = 0; d < 4; d++) {
                Cell nxt = {cur.row + dr[d], cur.col + dc[d]};
                if (!inside(lv, nxt) || isWall(lv, nxt) || dist[nxt.row][nxt.col] != -1) continue;
                dist[nxt.row][nxt.col] = dist[cur.row][cur.col] + 1;
                q.push(nxt);
            }
        }
        Cell far = runner;
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < 7; c++)
                if (dist[r][c] > dist[far.row][far.col]) far = Cell{r, c};

        vector<Cell> route;
        findPath(lv, runner, far, route, false);
        route.insert(route.begin(), runner);   // include the start

        Cell parking = route.back();   // final dead end parks the cart
        route.pop_back();
        Cell exitCell = route.back();
        int L = route.size() - 1;      // moves from start to exit
        if (L < 4) {
            res.log.push_back(tag + "route only " + to_string(L) + " moves");
            continue;
        }
        lv.gate = route[L / 2];
        lv.core = route[L / 2 + 1];
        lv.exit = exitCell;
        lv.cartParking = parking;

        // with the gate blocked the core must be cut off
        vector<Cell> reach = reachableFrom(lv, runner, true);
        if (find(reach.begin(), reach.end(), lv.core) != reach.end()) {
            res.log.push_back(tag + "core reachable around the gate");
            continue;
        }

        vector<SupportPlacement> places = supportPlacements(reach, route);
        vector<Cell> runnerMoves(route.begin() + 1, route.end());

        // separate simulation for the replay trials
        Sim trial;
        ReplayHooks hooks;
        hooks.start = [&trial](const Level& l, const Plans& p) { startRun(trial, l, p, false); };
        hooks.step = [&trial]() { return stepTick(trial); };

        bool accepted = false;
        int tried = 0;
        for (const SupportPlacement& sp : places) {
            lv.engineer = sp.engineer;
            lv.plate = sp.plate;
            lv.scout = sp.scout;
            lv.switchTile = sp.switchTile;

            vector<Cell> engRoute, scoutRoute;
            if (!findPath(lv, sp.engineer, sp.plate, engRoute, true)) continue;
            if (!findPath(lv, sp.scout, sp.switchTile, scoutRoute, true)) continue;
            tried++;
            if (forceReject) continue;   // testing the give-up branch

            Plans direct;
            direct.engineer = toCommands(engRoute);   // empty queue after the plate = holds
            direct.scout = toCommands(scoutRoute);
            direct.runner = toCommands(runnerMoves);

            optional<WinningReplay> win = validateReplay(lv, direct, hooks);
            if (win) {
                res.ok = true;
                res.level = lv;
                res.plans = win->plans;
                res.deliveryTick = win->deliveryTick;
                res.stats = st;
                accepted = true;
                break;
            }
        }
        if (accepted) return res;
        res.log.push_back(tag + to_string(places.size()) + " placements, " + to_string(tried) +
                          " replayed, none delivered by tick 12");
    }
    return res;   // gave up after 100 attempts
}
