/*============================================================================
  CityOps - Smart City Task, Dispatch and Notification Platform  (ONE FILE)
  GUI: everything. Console: the same menus, without Undo/Redo and the extra views.
   //cd /d C:\Users\zaris\OneDrive\Desktop\CityOps dir
  With GUI (Windows): g++ -std=c++11 -O2 CityOps.cpp -o CityOps -lraylib -lopengl32 -lgdi32 -lwinmm
  Run: .\CityOps.exe
  Console only: put // before #define USE_GUI, then g++ -std=c++11 -O2 CityOps.cpp -o CityOps
  Data structures: heap, BST, stacks, circular deque, doubly linked list,
  adjacency-list graphs, general tree, merge sort.
============================================================================*/
#define USE_GUI
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <ctime>
#ifdef USE_GUI
#include "raylib.h"
#endif
using namespace std;

/*------------------------------ CONSTANTS --------------------------------*/
const int N = 16;            // places on the city map (4 x 4 grid)
const int MAXT = 1000;       // max requests (ids 1..MAXT-1)
const int MAXC = 200;        // max citizens
const int NCREW = 12;        // field crews
const int INF = 1000000000;
const int NQ = 12;           // notifications kept (circular)
const char* PLACE[N] = {"Hospital","Market","Stadium","University","Fire Station","City Hall","Bus Depot","Park",
                        "Water Plant","Old Town","Mall","Railway Stn","Power House","Industrial","Riverside","Airport"};
const char* DEPT[5] = {"Water","Electricity","Roads","Sanitation","Emergency"}; const char* PRIO[6] = {"-","Low","Medium","High","Urgent","Critical"};
const char* STAT[4] = {"Pending","Assigned","Done","Cancelled"}; const char* ZONE[4] = {"North-West","North-East","South-West","South-East"};
int zoneOf(int n) { return (n / 8) * 2 + (n % 4) / 2; }
string S(int x) { char b[24]; sprintf(b, "%d", x); return b; }
string lower(string s) { for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower(s[i]); return s; }

/*========================= GENERIC DATA STRUCTURES =======================*/
template<class T> using LessFn = bool(*)(const T&, const T&);
// ---- Binary heap (priority queue). better(a,b)==true => a is served first
template<class T, int CAP> struct Heap {
    T a[CAP]; int n; LessFn<T> better;
    Heap(LessFn<T> f) : n(0), better(f) {}
    bool empty() const { return n == 0; }
    void up(int i) { while (i > 0) { int p = (i - 1) / 2; if (!better(a[i], a[p])) break; swap(a[i], a[p]); i = p; } }
    void down(int i) {
        for (;;) {
            int l = 2 * i + 1, r = l + 1, b = i;
            if (l < n && better(a[l], a[b])) b = l;
            if (r < n && better(a[r], a[b])) b = r;
            if (b == i) break; swap(a[i], a[b]); i = b;
        }
    }
    bool push(const T& x) { if (n >= CAP) return false; a[n] = x; up(n++); return true; }
    T pop() { T t = a[0]; a[0] = a[--n]; if (n) down(0); return t; }
    void fix(int i) { up(i); down(i); }
    void removeAt(int i) { a[i] = a[--n]; if (i < n) fix(i); }
};
// ---- Binary search tree (key -> value)
template<class K, class V> struct BST {
    struct Nd { K k; V v; Nd* l; Nd* r; }; Nd* root;
    BST() : root(0) {}
    Nd* ins(Nd* n, const K& k, const V& v) {
        if (!n) { n = new Nd; n->k = k; n->v = v; n->l = n->r = 0; return n; }
        if (k < n->k) n->l = ins(n->l, k, v); else if (n->k < k) n->r = ins(n->r, k, v); else n->v = v;
        return n;
    }
    void insert(const K& k, const V& v) { root = ins(root, k, v); }
    bool find(const K& k, V& out) {
        for (Nd* n = root; n; n = k < n->k ? n->l : n->r) if (!(k < n->k) && !(n->k < k)) { out = n->v; return true; }
        return false;
    }
    void walk(Nd* n, void(*f)(const K&, const V&)) { if (!n) return; walk(n->l, f); f(n->k, n->v); walk(n->r, f); }   // in-order
    void clr(Nd* n) { if (!n) return; clr(n->l); clr(n->r); delete n; }
    void reset() { clr(root); root = 0; }
};
// ---- Command record + stack (used twice: undo stack and redo stack)
enum { C_ADD, C_CANCEL, C_EDIT, C_ASSIGN, C_COMPLETE, C_BLOCK, C_UNBLOCK }; struct Cmd { int type, a, b, c; };
struct CmdStack {
    Cmd a[300]; int top;
    CmdStack() : top(0) {}
    void push(const Cmd& c) { if (top == 300) { for (int i = 1; i < 300; i++) a[i - 1] = a[i]; top--; } a[top++] = c; }
    Cmd pop() { return a[--top]; }
    bool empty() const { return top == 0; }
    void clear() { top = 0; }
};
// ---- Merge sort (st counts comparisons)
template<class T> void mergeRec(T* a, T* tmp, int lo, int hi, LessFn<T> lt, long long& st) {
    if (hi - lo < 2) return;
    int mid = (lo + hi) / 2, i = lo, j = mid, k = lo; mergeRec(a, tmp, lo, mid, lt, st); mergeRec(a, tmp, mid, hi, lt, st);
    while (i < mid && j < hi) { st++; tmp[k++] = lt(a[j], a[i]) ? a[j++] : a[i++]; }
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (k = lo; k < hi; k++) a[k] = tmp[k];
}
template<class T> void mergeSort(T* a, int n, LessFn<T> lt, long long& st) {
    T* tmp = new T[n > 0 ? n : 1]; mergeRec(a, tmp, 0, n, lt, st); delete[] tmp;
}

/*============================== DATA MODEL ===============================*/
struct Citizen { int id; string name; int node; };
struct Task { int id, citizen, dept, node, prio, deadline, status, crew, eta; string desc; };   // status: 0 pending 1 assigned 2 done 3 cancelled
struct TNode { Task t; TNode* prev; TNode* next; };          // doubly linked list node
struct Crew { string name; int dept, node, task; };              // task 0 = free
struct Edge { int to, w; bool blocked; Edge* nx; };          // adjacency-list edge
struct Notif { int id; bool urgent, read; string to, msg; };
struct Deque {                                               // circular deque of notifications
    Notif a[NQ]; int h, n;
    Deque() : h(0), n(0) {}
    void pushBack(const Notif& x) { if (n == NQ) { h = (h + 1) % NQ; n--; } a[(h + n) % NQ] = x; n++; }
    void popBack() { if (n) n--; }
    Notif& at(int i) { return a[(h + i) % NQ]; }
};
struct TreeNode { string name; int kind, idx, load; TreeNode* child; TreeNode* sib; };   // first-child / next-sibling
// ---- global state
int nextId = 1, nextCit = 1, nid = -1; string lastMsg; Citizen cit[MAXC]; int nCit = 0;
BST<string, int> citTree;                                    // lower-case name -> citizen id
TNode *head = 0, *tail = 0;
BST<int, Task*> taskTree;                                    // request id -> Task*
bool taskBetter(Task* const& a, Task* const& b) {
    if (a->prio != b->prio) return a->prio > b->prio;
    if (a->deadline != b->deadline) return a->deadline < b->deadline;
    return a->id < b->id;
}
Heap<Task*, MAXT> theap(taskBetter);                         // max-heap of pending tasks
Crew crew[NCREW];
Edge *road[N], *bus[N];                                      // road and bus graphs
Edge* dep[MAXT];                                             // rules graph: edge a -> b means a before b
Deque nq; CmdStack undoS, redoS;
int gd[N], gp[N];                                            // last Dijkstra result (dist, parent)
int route[N + 1], routeN = 0;                                // last dispatch route (drawn by the GUI)
TreeNode* tree = 0;
void say(const string& s) { lastMsg = s; cout << s << "\n"; }
void notify(const string& to, const string& msg, bool urgent) {
    Notif x; x.id = ++nid; x.urgent = urgent; x.read = false; x.to = to; x.msg = msg; nq.pushBack(x);
}
bool notifBetter(Notif* const& a, Notif* const& b) {         // urgent, then unread, then newest
    if (a->urgent != b->urgent) return a->urgent;
    if (a->read != b->read) return !a->read;
    return a->id > b->id;
}
int collectNotifs(Notif** list, bool urgentFirst) {          // heap order or newest-first deque order
    int n = 0;
    if (urgentFirst) { Heap<Notif*, 16> h(notifBetter); for (int i = 0; i < nq.n; i++) h.push(&nq.at(i)); while (!h.empty()) list[n++] = h.pop(); }
    else for (int i = nq.n - 1; i >= 0; i--) list[n++] = &nq.at(i);
    return n;
}
void counts(int* c) {                                        // c[0] pending, c[1] assigned, c[2] done, c[3] free crews
    c[0] = c[1] = c[2] = c[3] = 0;
    for (TNode* p = head; p; p = p->next) if (p->t.status < 3) c[p->t.status]++;
    for (int i = 0; i < NCREW; i++) if (!crew[i].task) c[3]++;
}

/*============================ ROAD + BUS GRAPHS ==========================*/
Edge* findEdge(Edge* e, int v) { while (e && e->to != v) e = e->nx; return e; }
void setEdge(Edge*& list, int v, int w) {                    // add the edge, or update it
    Edge* e = findEdge(list, v);
    if (!e) e = list = new Edge{v, w, false, list};
    e->w = w; e->blocked = false;
}
void freeList(Edge*& e) { while (e) { Edge* nx = e->nx; delete e; e = nx; } }
void addRoad(int u, int v, int w) { setEdge(road[u], v, w); setEdge(road[v], u, w); }
void blockRoad(int u, int v, bool b) { findEdge(road[u], v)->blocked = findEdge(road[v], u)->blocked = b; }
int roadCost(int u, int v) { return 2 + ((u * 7 + v * 3) % 6); }
void buildCity() {
    for (int u = 0; u < N; u++) { if (u % 4 < 3) addRoad(u, u + 1, roadCost(u, u + 1)); if (u < 12) addRoad(u, u + 4, roadCost(u, u + 4)); }
    int ex[6][2] = {{0,5},{5,10},{10,15},{3,6},{6,9},{9,12}};
    for (int i = 0; i < 6; i++) addRoad(ex[i][0], ex[i][1], roadCost(ex[i][0], ex[i][1]));
}
const int NL = 4;                                            // bus lines
const char* LNAME[NL] = {"Line 1 (Hospital-Airport, north/east)","Line 2 (Hospital-Airport, west/south)","Line 3 (Fire Stn-Park)","Line 4 (Market-Industrial)"};
int lineLen[NL] = {7, 7, 4, 4}; int lineStops[NL][7] = {{0,1,2,3,7,11,15},{0,4,8,12,13,14,15},{4,5,6,7},{1,5,9,13}}; int lineTime[NL] = {4, 5, 3, 4};
void buildBus() {
    for (int l = 0; l < NL; l++) for (int i = 0; i + 1 < lineLen[l]; i++) { int a = lineStops[l][i], b = lineStops[l][i + 1]; setEdge(bus[a], b, lineTime[l]); setEdge(bus[b], a, lineTime[l]); }
}
struct DN { int d, v; };
bool dLess(const DN& a, const DN& b) { return a.d < b.d; }
// Dijkstra with a min-heap on the bus or road graph (blocked roads are skipped)
void dijkstra(int src, int* dist, int* par, bool useBus = false) {
    for (int i = 0; i < N; i++) { dist[i] = INF; par[i] = -1; }
    Heap<DN, 512> h(dLess); dist[src] = 0; h.push(DN{0, src});
    while (!h.empty()) {
        DN x = h.pop(); int u = x.v;
        if (x.d > dist[u]) continue;
        auto relax = [&](int v, int w) { if (dist[u] + w < dist[v]) { dist[v] = dist[u] + w; par[v] = u; h.push(DN{dist[v], v}); } };
        for (Edge* e = useBus ? bus[u] : road[u]; e; e = e->nx) if (!e->blocked) relax(e->to, e->w);
    }
}
void printPath(int* par, int v) { if (par[v] != -1) { printPath(par, par[v]); cout << " -> "; } cout << PLACE[v]; }

/*====================== TASKS, UNDO/REDO, DISPATCH =======================*/
int citIdx(int id) { for (int i = 0; i < nCit; i++) if (cit[i].id == id) return i; return -1; }
string citName(int id) { int i = citIdx(id); return i >= 0 ? cit[i].name : "(unknown caller)"; }
Task* findTask(int id) { Task* t = 0; taskTree.find(id, t); return t; }
Task* openTask(int id) {                                     // a request that is still pending or assigned
    Task* t = findTask(id);
    if (!t || t->status >= 2) { say("Request not found or already finished."); return 0; }
    return t;
}
int heapIdx(Task* t) { for (int i = 0; i < theap.n; i++) if (theap.a[i] == t) return i; return -1; }
void heapRemove(Task* t) { int i = heapIdx(t); if (i >= 0) theap.removeAt(i); }
void setCrew(int c, int task) { crew[c].task = task; }
Task* appendTask(const Task& src) {
    TNode* nd = new TNode; nd->t = src; nd->prev = tail; nd->next = 0;
    if (tail) tail->next = nd; else head = nd;
    tail = nd; taskTree.insert(src.id, &nd->t); return &nd->t;
}
bool depsDone(int id) {                                      // all prerequisites finished?
    for (int a = 1; a < nextId; a++) if (findEdge(dep[a], id)) { Task* p = findTask(a); if (p && p->status < 2) return false; }
    return true;
}
int nearestCrew(int dept, int node, int& eta) {              // Dijkstra from the incident
    dijkstra(node, gd, gp); int best = -1; eta = INF;
    for (int i = 0; i < NCREW; i++)
        if (crew[i].dept == dept && !crew[i].task && gd[crew[i].node] < eta) { eta = gd[crew[i].node]; best = i; }
    return best;
}
string crewRoute(int cr) {                                   // crew -> incident (also remembered for the GUI map)
    string r; routeN = 0;
    for (int v = crew[cr].node; v != -1; v = gp[v]) { r += PLACE[v]; route[routeN++] = v; if (gp[v] != -1) r += " -> "; }
    return r;
}
// Executes (fwd=true) or reverses (fwd=false) one command record
void applyCmd(const Cmd& c, bool fwd) {
    Task* t = (c.type <= C_COMPLETE) ? findTask(c.a) : 0;
    switch (c.type) {
    case C_ADD: if (fwd) { t->status = 0; theap.push(t); } else { heapRemove(t); t->status = 3; } break;
    case C_CANCEL:
        if (fwd) { if (t->status == 0) heapRemove(t); else if (t->status == 1) setCrew(t->crew, 0); t->status = 3; }
        else { t->status = c.b; if (c.b == 0) theap.push(t); else setCrew(c.c, t->id); }
        break;
    case C_EDIT: t->prio = fwd ? c.c : c.b; if (t->status == 0) theap.fix(heapIdx(t)); break;
    case C_ASSIGN:
        if (fwd) { heapRemove(t); t->status = 1; t->crew = c.b; t->eta = c.c; setCrew(c.b, t->id); }
        else { t->status = 0; t->crew = -1; setCrew(c.b, 0); theap.push(t); }
        break;
    case C_COMPLETE: t->status = fwd ? 2 : 1; setCrew(c.b, fwd ? 0 : t->id); crew[c.b].node = fwd ? t->node : c.c; break;
    case C_BLOCK: case C_UNBLOCK: blockRoad(c.a, c.b, fwd == (c.type == C_BLOCK)); break;
    }
}
void run(const Cmd& c) { applyCmd(c, true); undoS.push(c); redoS.clear(); }   // do it + record it
string describe(const Cmd& c) {
    switch (c.type) {
    case C_ADD: return "new request #" + S(c.a);
    case C_CANCEL: return "cancel request #" + S(c.a);
    case C_EDIT: return "priority of #" + S(c.a) + " -> " + PRIO[c.c];
    case C_ASSIGN: return "assign #" + S(c.a) + " to " + crew[c.b].name;
    case C_COMPLETE: return "complete #" + S(c.a);
    case C_BLOCK: return string("block road ") + PLACE[c.a] + "-" + PLACE[c.b];
    default: return string("reopen road ") + PLACE[c.a] + "-" + PLACE[c.b];
    }
}
void moveCmd(bool redo) {                                    // undo: undo stack -> redo stack, redo: the reverse
    CmdStack& from = redo ? redoS : undoS; CmdStack& to = redo ? undoS : redoS;
    if (from.empty()) { say(redo ? "Nothing to redo." : "Nothing to undo."); return; }
    Cmd c = from.pop(); applyCmd(c, redo); to.push(c);
    say((redo ? "Redone: " : "Undone: ") + describe(c)); notify("Admin", (redo ? "Redo: " : "Undo: ") + describe(c), false);
}
Task* addTask(int cid, const string& desc, int dept, int node, int prio, int deadline) {
    if (nextId >= MAXT) { say("Request limit reached."); return 0; }
    Task s = {nextId++, cid, dept, node, prio, deadline, 0, -1, 0, desc}; Task* t = appendTask(s); run(Cmd{C_ADD, t->id, 0, 0});
    bool urgent = (prio >= 5 || dept == 4);
    notify(string("Dept:") + DEPT[dept], string(urgent ? "EMERGENCY " : "") + "New task #" + S(t->id) + " at " + PLACE[node], urgent);
    say("Request #" + S(t->id) + " created: " + desc + " [" + PRIO[prio] + ", " + DEPT[dept] + " @ " + PLACE[node] + "]"); return t;
}
bool cancelTask(int id) {
    Task* t = openTask(id); if (!t) return false; run(Cmd{C_CANCEL, id, t->status, t->crew});
    notify("Citizen:" + citName(t->citizen), "Your request #" + S(id) + " was cancelled", false);
    say("Request #" + S(id) + " cancelled."); return true;
}
bool editPriority(int id, int p) {
    Task* t = openTask(id); if (!t) return false; run(Cmd{C_EDIT, id, t->prio, p}); say("Priority of #" + S(id) + " is now " + PRIO[p]); return true;
}
bool completeTask(int id) {
    Task* t = findTask(id);
    if (!t || t->status != 1) { say("Only an ASSIGNED task can be completed."); return false; }
    int cr = t->crew; run(Cmd{C_COMPLETE, id, cr, crew[cr].node});
    notify("Citizen:" + citName(t->citizen), "Your request #" + S(id) + " is COMPLETED", false);
    notify(string("Dept:") + DEPT[t->dept], crew[cr].name + " finished task #" + S(id), false);
    say("Task #" + S(id) + " completed by " + crew[cr].name + "."); return true;
}
bool toggleRoad(int u, int v) {
    Edge* e = findEdge(road[u], v);
    if (!e) { say("There is no direct road between those places."); return false; }
    bool wasBlocked = e->blocked; Cmd c = {wasBlocked ? C_UNBLOCK : C_BLOCK, u, v, 0}; run(c); notify("All", describe(c), !wasBlocked);
    say(describe(c) + " - routes will be recomputed."); return true;
}
// Send the nearest free crew of the right department (needs prerequisites done + a reachable crew)
bool tryAssign(Task* t) {
    if (!depsDone(t->id)) return false;
    int eta, cr = nearestCrew(t->dept, t->node, eta);
    if (cr < 0) return false;
    run(Cmd{C_ASSIGN, t->id, cr, eta}); string r = crewRoute(cr);
    notify(string("Dept:") + DEPT[t->dept], crew[cr].name + " dispatched to task #" + S(t->id), t->prio >= 5);
    notify("Citizen:" + citName(t->citizen), "Request #" + S(t->id) + " assigned, ETA " + S(eta) + " min", false);
    say("Task #" + S(t->id) + " -> " + crew[cr].name + " (ETA " + S(eta) + " min)\n  Route: " + r); return true;
}
bool assignNext() {                                          // serve the most urgent task that CAN be served
    Task* skip[MAXT]; int ns = 0; bool ok = false;
    while (!theap.empty()) { Task* t = theap.pop(); if (tryAssign(t)) { ok = true; break; } skip[ns++] = t; }
    for (int i = 0; i < ns; i++) theap.push(skip[i]);
    if (!ok) say("No pending task can be dispatched (no free crew, route blocked, or waiting on a prerequisite).");
    return ok;
}
void reportEmergency(int cid, int node, const string& what) {
    Task* t = addTask(cid, "EMERGENCY: " + what, 4, node, 5, 3);
    if (t && !tryAssign(t)) say("Emergency #" + S(t->id) + " queued: no free emergency crew can reach the place right now.");
}

/*========================== CITIZENS, RULES, TREE ========================*/
void rebuildCitTree() { citTree.reset(); for (int i = 0; i < nCit; i++) citTree.insert(lower(cit[i].name), cit[i].id); }
int addCitizen(const string& name, int node) {               // returns the new id (0 if full)
    if (nCit >= MAXC) { say("Citizen list full."); return 0; }
    int old; if (citTree.find(lower(name), old)) { say("That name is already registered."); return 0; }
    cit[nCit].id = nextCit++; cit[nCit].name = name; cit[nCit].node = node; citTree.insert(lower(name), cit[nCit].id); nCit++; return nextCit - 1;
}
// rules = directed graph, DFS topological sort
void dfsTopo(int u, bool* seen, int* ord, int& cnt) {
    seen[u] = true;
    for (Edge* e = dep[u]; e; e = e->nx) if (!seen[e->to]) dfsTopo(e->to, seen, ord, cnt);
    ord[cnt++] = u;
}
bool reach(int u, int v, bool* seen) {                       // is there a path u -> v ?
    if (u == v) return true;
    seen[u] = true;
    for (Edge* e = dep[u]; e; e = e->nx) if (!seen[e->to] && reach(e->to, v, seen)) return true;
    return false;
}
bool addDep(int a, int b) {
    bool seen[MAXT] = {};
    if (a == b || !findTask(a) || !findTask(b)) { say("Invalid task ids."); return false; }
    if (reach(b, a, seen)) { say("REJECTED: that would create a cycle (#" + S(b) + " already leads to #" + S(a) + ")."); return false; }
    setEdge(dep[a], b, 0); say("Rule added: task #" + S(a) + " must finish before task #" + S(b)); return true;
}
void removeDep(int a, int b) {
    for (Edge** p = &dep[a]; *p; p = &(*p)->nx)
        if ((*p)->to == b) { Edge* old = *p; *p = old->nx; delete old; say("Rule removed."); return; }
    say("There is no such rule.");
}
// department hierarchy (general tree)
TreeNode* mk(const string& n, int k, int i) { TreeNode* t = new TreeNode; t->name = n; t->kind = k; t->idx = i; t->load = 0; t->child = t->sib = 0; return t; }
void addKid(TreeNode* p, TreeNode* c) { if (!p->child) p->child = c; else { TreeNode* q = p->child; while (q->sib) q = q->sib; q->sib = c; } }
void buildTree() {
    tree = mk("City Administration", 0, 0);
    for (int d = 0; d < 5; d++) {
        TreeNode* dn = mk(string(DEPT[d]) + " Department", 1, d); addKid(tree, dn);
        for (int i = 0; i < NCREW; i++) if (crew[i].dept == d) addKid(dn, mk("Team " + crew[i].name, 2, i));
    }
}
int calcLoad(TreeNode* n) {                                  // children first, then the parent adds them up
    int s = 0; for (TreeNode* c = n->child; c; c = c->sib) s += calcLoad(c); n->load = (n->kind == 0) ? s : 0;
    for (TNode* p = head; p; p = p->next) {
        if (n->kind == 1 && p->t.dept == n->idx && p->t.status != 3) n->load++;
        if (n->kind == 2 && p->t.crew == n->idx && (p->t.status == 1 || p->t.status == 2)) n->load++;
    }
    return n->load;
}
void preOrder(TreeNode* n, int d) { cout << string(d * 3, ' ') << (d ? "+- " : "") << n->name << "  [tasks: " << n->load << "]\n"; for (TreeNode* c = n->child; c; c = c->sib) preOrder(c, d + 1); }
// report sort keys
struct KV { int key, val; };
bool kvBetter(const KV& a, const KV& b) { return a.val > b.val; }
bool byPrio(Task* const& a, Task* const& b) { if (a->prio != b->prio) return a->prio > b->prio; return a->id < b->id; }
bool byDate(Task* const& a, Task* const& b) { if (a->deadline != b->deadline) return a->deadline < b->deadline; return a->id < b->id; }
bool byZone(Task* const& a, Task* const& b) { int x = zoneOf(a->node), y = zoneOf(b->node); if (x != y) return x < y; return byPrio(a, b); }

/*============================= SAVE / LOAD ===============================*/
void resetAll() {
    while (head) { TNode* n = head->next; delete head; head = n; }
    tail = 0; taskTree.reset(); theap.n = 0; nCit = 0; citTree.reset();
    for (int i = 0; i < N; i++) freeList(road[i]);
    for (int i = 0; i < MAXT; i++) freeList(dep[i]);
    nq = Deque(); nid = -1; undoS.clear(); redoS.clear(); routeN = 0;
}
void writeReport();                                          // readable copy, defined below
bool saveAll(const char* fn) {
    ofstream f(fn); if (!f) return false; f << nextId << " " << nextCit << "\n" << nCit << "\n";
    for (int i = 0; i < nCit; i++) f << cit[i].id << " " << cit[i].node << "\n" << cit[i].name << "\n";
    int nt = 0; for (TNode* p = head; p; p = p->next) nt++; f << nt << "\n";
    for (TNode* p = head; p; p = p->next) {
        Task& t = p->t;
        f << t.id << " " << t.citizen << " " << t.dept << " " << t.node << " " << t.prio << " " << t.deadline << " " << t.status << " " << t.crew << " " << t.eta << "\n" << t.desc << "\n";
    }
    for (int i = 0; i < NCREW; i++) f << crew[i].node << " " << (crew[i].task != 0) << " " << crew[i].task << "\n";
    int ne = 0; for (int u = 0; u < N; u++) for (Edge* e = road[u]; e; e = e->nx) if (u < e->to) ne++; f << ne << "\n";
    for (int u = 0; u < N; u++) for (Edge* e = road[u]; e; e = e->nx) if (u < e->to) f << u << " " << e->to << " " << e->w << " " << e->blocked << "\n";
    int nd = 0; for (int a = 1; a < nextId; a++) for (Edge* e = dep[a]; e; e = e->nx) nd++; f << nd << "\n";
    for (int a = 1; a < nextId; a++) for (Edge* e = dep[a]; e; e = e->nx) f << a << " " << e->to << "\n";
    f << nq.n << "\n";
    for (int i = 0; i < nq.n; i++) { Notif& x = nq.at(i); f << x.id << " " << x.urgent << " " << x.read << "\n" << x.to << "\n" << x.msg << "\n"; }
    f << nid << "\n"; writeReport();
    return true;
}
bool loadAll(const char* fn) {
    ifstream f(fn); if (!f) return false; resetAll(); int n; f >> nextId >> nextCit >> n; f.ignore(1000, '\n');
    for (int i = 0; i < n && i < MAXC; i++) { f >> cit[i].id >> cit[i].node; f.ignore(1000, '\n'); getline(f, cit[i].name); nCit++; }
    rebuildCitTree(); f >> n;
    for (int i = 0; i < n; i++) {
        Task t; f >> t.id >> t.citizen >> t.dept >> t.node >> t.prio >> t.deadline >> t.status >> t.crew >> t.eta;
        f.ignore(1000, '\n'); getline(f, t.desc); Task* p = appendTask(t); if (p->status == 0) theap.push(p);
    }
    for (int i = 0; i < NCREW; i++) { int b; f >> crew[i].node >> b >> crew[i].task; }
    f >> n;
    for (int i = 0; i < n; i++) { int u, v, w, b; f >> u >> v >> w >> b; addRoad(u, v, w); blockRoad(u, v, b != 0); }
    f >> n;
    for (int i = 0; i < n; i++) { int a, b; f >> a >> b; setEdge(dep[a], b, 0); }
    if (f >> n) for (int i = 0; i < n; i++) {                // notifications
        Notif x; f >> x.id >> x.urgent >> x.read; f.ignore(1000, '\n'); getline(f, x.to); getline(f, x.msg);
        nq.pushBack(x); if (x.id > nid) nid = x.id;
    }
    int last; if (f >> last) nid = last;
    return true;
}

const char* AUTO = "cityops_save.txt";                        // saved automatically

/*============================ INITIAL DATA ===============================*/
void initCrews() {
    const char* nm[NCREW] = {"Water-1","Water-2","Elec-1","Elec-2","Road-1","Road-2","Sanit-1","Sanit-2","Ambulance-1","Ambulance-2","Fire-Truck-1","Fire-Truck-2"};
    int dp[NCREW] = {0,0,1,1,2,2,3,3,4,4,4,4}; int nd[NCREW] = {8,14,12,7,9,2,13,1,0,11,4,15};
    for (int i = 0; i < NCREW; i++) { crew[i].name = nm[i]; crew[i].dept = dp[i]; crew[i].node = nd[i]; crew[i].task = 0; }
}
void seedDemo() {
    const char* nm[6] = {"Ayesha Khan","Bilal Ahmed","Sara Malik","Usman Tariq","Hina Raza","Zain Ali"}; int home[6] = {1,6,9,13,3,10};
    for (int i = 0; i < 6; i++) addCitizen(nm[i], home[i]);
    struct { const char* d; int dept, node, prio, days; } dm[6] = {{"Burst water main", 0, 1, 4, 12}, {"Street light out", 1, 6, 1, 20},
        {"Pothole on main road", 2, 9, 2, 15}, {"Garbage not collected", 3, 13, 1, 25}, {"Transformer sparking", 1, 3, 4, 8}, {"Road flooded", 2, 10, 3, 10}};
    for (int i = 0; i < 6; i++) addTask(i + 1, dm[i].d, dm[i].dept, dm[i].node, dm[i].prio, dm[i].days);
    addDep(1, 3);                                            // fix the pipe before repairing the road above it
    undoS.clear(); redoS.clear(); say("Demo data loaded.");
}

/*========================= INPUT PARSING HELPERS =========================*/
// all return -1 when the text is not valid
int NUM(const string& s, int lo, int hi) {
    char* e; long v = strtol(s.c_str(), &e, 10);
    while (*e == ' ' || *e == '\r') e++;
    return (e != s.c_str() && *e == 0 && v >= lo && v <= hi) ? (int)v : -1;
}
int pickName(const string& s, const char* const* names, int n) {   // number OR (start of) a name
    int v = NUM(s, 0, n - 1); if (v >= 0) return v; string k = lower(s); if (k.empty()) return -1;
    for (int i = 0; i < n; i++) if (lower(names[i]).compare(0, k.size(), k) == 0) return i;
    return -1;
}
int PL(const string& s) { return pickName(s, PLACE, N); }
int DP(const string& s) { return pickName(s, DEPT, 5); }
int PR(const string& s) { int v = pickName(s, PRIO, 6); return v > 0 ? v : -1; }
int ID(const string& s) { return NUM(s, 1, MAXT - 1); }          // request / task id
int need(const string& s) { return s.empty() ? -1 : 0; }         // text box must not be empty
bool anyBad(int a, int b = 0, int c = 0, int d = 0, int e = 0, int f = 0) {
    if (a < 0 || b < 0 || c < 0 || d < 0 || e < 0 || f < 0) { say("Invalid input - please check the values."); return true; }
    return false;
}

/*============================ PRINT FUNCTIONS ============================*/
void printTask(const Task* t) {
    cout << "#" << t->id << " [" << PRIO[t->prio] << "] " << DEPT[t->dept] << " @ " << PLACE[t->node] << " (" << ZONE[zoneOf(t->node)] << ") "
         << STAT[t->status] << ", deadline " << t->deadline << " days, " << citName(t->citizen) << " - " << t->desc;
    if (t->status == 1) cout << "  [crew " << crew[t->crew].name << "]";
    cout << "\n";
}
void printCitKV(const string&, const int& id) { int i = citIdx(id); if (i >= 0) cout << "  " << cit[i].id << ". " << cit[i].name << "  (home: " << PLACE[cit[i].node] << ")\n"; }
void listTasks() {                                           // doubly linked list, oldest -> newest
    if (!head) cout << "  (no requests)\n";
    for (TNode* p = head; p; p = p->next) { cout << "  "; printTask(&p->t); }
}
void showQueue() {
    Heap<Task*, MAXT> tmp = theap;
    if (tmp.empty()) cout << "  (queue empty)\n";
    for (int k = 1; !tmp.empty() && k <= 10; k++) { cout << "  " << k << ". "; printTask(tmp.pop()); }
}
void showCrews() {
    for (int i = 0; i < NCREW; i++)
        cout << "  " << left << setw(14) << crew[i].name << right << " at " << left << setw(13) << PLACE[crew[i].node] << right
             << (crew[i].task ? "BUSY on task #" + S(crew[i].task) : string("free")) << "\n";
}
void showNotifs(bool urgentFirst) {
    Notif* list[16]; int n = collectNotifs(list, urgentFirst);
    if (!n) cout << "  (no notifications)\n";
    for (int i = 0; i < n; i++)
        cout << "  (" << list[i]->id << ")" << (list[i]->urgent ? " [URGENT]" : "         ") << (list[i]->read ? "      " : " [NEW]")
             << "  " << list[i]->to << ": " << list[i]->msg << "\n";
}
void showRoads() {
    for (int u = 0; u < N; u++) {
        cout << "  " << left << setw(13) << PLACE[u] << right << ":";
        for (Edge* e = road[u]; e; e = e->nx) cout << "  " << PLACE[e->to] << "(" << e->w << (e->blocked ? " BLOCKED" : "") << ")";
        cout << "\n";
    }
}
void showBus() {
    for (int l = 0; l < NL; l++) {
        cout << "  " << LNAME[l] << " (" << lineTime[l] << " min/hop): ";
        for (int i = 0; i < lineLen[l]; i++) cout << PLACE[lineStops[l][i]] << (i + 1 < lineLen[l] ? " - " : "\n");
    }
}
void postOrder(TreeNode* n) { for (TreeNode* c = n->child; c; c = c->sib) postOrder(c); cout << n->name << " (" << n->load << ")  "; }
void showOrder() {                                           // the rules, then a valid work order
    bool used[MAXT] = {}, seen[MAXT] = {}; int ord[MAXT], cnt = 0;
    for (int a = 1; a < nextId; a++) for (Edge* e = dep[a]; e; e = e->nx) { cout << "  Rule: #" << a << " before #" << e->to << "\n"; used[a] = used[e->to] = true; }
    for (int u = 1; u < nextId; u++) if (used[u] && !seen[u]) dfsTopo(u, seen, ord, cnt);
    if (!cnt) { cout << "  No rules defined.\n"; return; }
    cout << "  Do the work in this order:\n";
    for (int i = cnt - 1; i >= 0; i--) { Task* t = findTask(ord[i]); cout << "   " << (cnt - i) << ". "; if (t) printTask(t); }
}
void sortReport(int key) {                                   // merge sort of all open requests
    Task* arr[MAXT]; int n = 0; long long st = 0;
    for (TNode* p = head; p; p = p->next) if (p->t.status != 3) arr[n++] = &p->t;
    mergeSort(arr, n, key == 1 ? byPrio : (key == 2 ? byDate : byZone), st);
    for (int i = 0; i < n; i++) { cout << "  "; printTask(arr[i]); }
    cout << "  [Merge sort O(n log n): " << st << " comparisons for " << n << " requests]\n";
}
void topZones(int k) {
    Heap<KV, 16> h(kvBetter); int cnt[4] = {0, 0, 0, 0};
    for (TNode* p = head; p; p = p->next) if (p->t.status != 3) cnt[zoneOf(p->t.node)]++;
    for (int z = 0; z < 4; z++) h.push(KV{z, cnt[z]});
    for (int i = 0; i < k && !h.empty(); i++) { KV x = h.pop(); cout << "  " << (i + 1) << ". " << ZONE[x.key] << ": " << x.val << " requests\n"; }
}
void trip(string* a, bool bus = false) {                     // shortest path on roads or buses (both adjacency lists)
    int u = PL(a[0]), v = PL(a[1]); if (anyBad(u, v)) return; int d[N], p[N]; dijkstra(u, d, p, bus);
    if (d[v] >= INF) { say(bus ? "No bus connection." : "No route: the destination is cut off."); return; }
    cout << "  Fastest (" << d[v] << " min): "; printPath(p, v); cout << "\n";
    if (bus) cout << "  (changing lines is free in this model)\n";
}

void writeReport() {                                         // for reading only, never loaded
    ofstream f("cityops_report.txt"); if (!f) return;
    streambuf* old = cout.rdbuf(f.rdbuf());                  // reuse the print functions, output goes to the file
    cout << "CITIZENS\n"; for (int i = 0; i < nCit; i++) printCitKV("", cit[i].id);
    cout << "\nREQUESTS\n"; listTasks();
    cout << "\nCREWS\n"; showCrews();
    cout << "\nRULES\n"; showOrder();
    cout << "\nROADS (minutes)\n"; showRoads();
    cout << "\nNOTIFICATIONS (newest first)\n"; showNotifs(false);
    cout.rdbuf(old);
}

/*====================== MODULES = TABLES OF ACTIONS ======================*/
// One Act = a button in the GUI AND a numbered line in the console menu.
// label = name, in[] = text boxes to fill (max 6), fn = what it does (gets the typed texts).
struct Act { const char* label; const char* in[6]; void (*fn)(string*); bool guiOnly; };    // guiOnly: not in console
struct Module { const char* name; const char* tab; Act* acts; int n; };
#define CNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
Act ACT_CIT[] = {
 {"Register citizen", {"Name", "Home place"}, [](string* a) {
     int p = PL(a[1]); if (anyBad(p, need(a[0]))) return;
     int id = addCitizen(a[0], p); if (id) say("Registered citizen #" + S(id) + ": " + a[0]); }},
 {"Search by name (BST)", {"Name (any case)"}, [](string* a) { int id; if (citTree.find(lower(a[0]), id)) printCitKV("", id); else say("Not found."); }},
 {"List citizens (array)", {}, [](string*) { for (int i = 0; i < nCit; i++) printCitKV("", cit[i].id); }, true},
 {"Update citizen", {"Citizen id", "New name", "New home place"}, [](string* a) {
     int i = citIdx(NUM(a[0], 1, 100000)), p = PL(a[2]), other; if (anyBad(i, p, need(a[1]))) return;
     if (citTree.find(lower(a[1]), other) && other != cit[i].id) { say("That name is already registered."); return; }
     cit[i].name = a[1]; cit[i].node = p; rebuildCitTree(); say("Citizen updated."); }},
 {"Delete citizen", {"Citizen id"}, [](string* a) {
     int i = citIdx(NUM(a[0], 1, 100000)); if (anyBad(i)) return;
     for (; i + 1 < nCit; i++) cit[i] = cit[i + 1];
     nCit--; rebuildCitTree(); say("Citizen deleted."); }},
 {"List citizens A-Z (BST)", {}, [](string*) { if (!citTree.root) cout << "  (none)\n"; citTree.walk(citTree.root, printCitKV); }},
};
Act ACT_REQ[] = {
 {"Submit new request", {"Citizen id (0 = anonymous)", "Description", "Department (0-4 or name)", "Place of problem", "Priority (1 Low .. 5 Critical)", "Deadline (days)"}, [](string* a) {
     int c = NUM(a[0], 0, 100000), d = DP(a[2]), p = PL(a[3]), r = PR(a[4]), dl = NUM(a[5], 1, 1000);
     if (!anyBad(c, d, p, r, dl, need(a[1]))) addTask(c, a[1], d, p, r, dl); }},
 {"Search request by ID (BST)", {"Request id"}, [](string* a) { Task* t = findTask(ID(a[0])); if (t) printTask(t); else say("Not found."); }},
 {"List all requests", {}, [](string*) { listTasks(); }},
 {"Change priority", {"Request id", "New priority (1-5)"}, [](string* a) { int id = ID(a[0]), p = PR(a[1]); if (!anyBad(id, p)) editPriority(id, p); }},
 {"Cancel request", {"Request id"}, [](string* a) { int id = ID(a[0]); if (!anyBad(id)) cancelTask(id); }},
};
Act ACT_TASK[] = {
 {"Priority queue (top 10)", {}, [](string*) { showQueue(); }},
 {"Dispatch next task", {}, [](string*) { assignNext(); }},
 {"Complete a task", {"Task id"}, [](string* a) { int id = ID(a[0]); if (!anyBad(id)) completeTask(id); }},
 {"Report EMERGENCY", {"Caller citizen id (0 = anonymous)", "Emergency place", "What happened"}, [](string* a) {
     int c = NUM(a[0], 0, 100000), p = PL(a[1]); if (!anyBad(c, p, need(a[2]))) reportEmergency(c, p, a[2]); }},
 {"Show crews", {}, [](string*) { showCrews(); }},
};
Act ACT_NOTE[] = {
 {"Show notifications (urgent first)", {}, [](string*) { showNotifs(true); }},
 {"Mark all as read", {}, [](string*) { for (int i = 0; i < nq.n; i++) nq.at(i).read = true; say("All marked as read."); }},
 {"Dismiss newest", {}, [](string*) { nq.popBack(); say("Newest notification dismissed."); }},
 {"Broadcast city alert", {"Alert text"}, [](string* a) { if (anyBad(need(a[0]))) return; notify("All", a[0], true); say("Alert broadcast."); }},
};
Act ACT_UNDO[] = {
 {"Undo last action", {}, [](string*) { moveCmd(false); }, true},
 {"Redo", {}, [](string*) { moveCmd(true); }, true},
 {"Undo several", {"How many"}, [](string* a) { int n = NUM(a[0], 1, 100); if (anyBad(n)) return; while (n-- && !undoS.empty()) moveCmd(false); }, true},
};
Act ACT_ROAD[] = {
 {"Roads (adjacency list)", {}, [](string*) { showRoads(); }},
 {"Nearest free crew", {"Department (0-4 or name)", "Incident place"}, [](string* a) {
     int d = DP(a[0]), p = PL(a[1]), eta; if (anyBad(d, p)) return;
     int cr = nearestCrew(d, p, eta); if (cr < 0) say("No free crew can reach that place.");
     else { cout << "Nearest: " << crew[cr].name << " (" << eta << " min). Route: "; for (int v = crew[cr].node; v != -1; v = gp[v]) cout << PLACE[v] << (gp[v] != -1 ? " -> " : "\n"); } }, true},
 {"Add a new road", {"From place", "To place", "Minutes"}, [](string* a) {
     int u = PL(a[0]), v = PL(a[1]), m = NUM(a[2], 1, 100); if (anyBad(u, v, m, u == v ? -1 : 0)) return;
     addRoad(u, v, m); say("Road added."); }},
 {"Block / reopen road", {"Road end A (place)", "Road end B (place)"}, [](string* a) { int u = PL(a[0]), v = PL(a[1]); if (!anyBad(u, v)) toggleRoad(u, v); }},
 {"Shortest route (Dijkstra)", {"From place", "To place"}, [](string* a) { trip(a); }},
};
Act ACT_DEP[] = {
 {"Add rule: A before B", {"Task A (first)", "Task B (after A)"}, [](string* a) { int x = ID(a[0]), y = ID(a[1]); if (!anyBad(x, y)) addDep(x, y); }},
 {"Remove a rule", {"Task A", "Task B"}, [](string* a) { int x = ID(a[0]), y = ID(a[1]); if (!anyBad(x, y)) removeDep(x, y); }},
 {"Rules and execution order", {}, [](string*) { showOrder(); }},
};
Act ACT_BUS[] = {
 {"Show bus lines", {}, [](string*) { showBus(); }},
 {"Plan a trip (Dijkstra)", {"From place", "To place"}, [](string* a) { trip(a, true); }},
};
Act ACT_TREE[] = {
 {"Hierarchy (pre-order)", {}, [](string*) { calcLoad(tree); preOrder(tree, 0); }},
 {"Post-order traversal", {}, [](string*) { calcLoad(tree); postOrder(tree); cout << "\n"; }, true},
};
Act ACT_REP[] = {
 {"Sort requests (merge sort)", {"Key (1 Priority, 2 Deadline, 3 Zone)"}, [](string* a) { int k = NUM(a[0], 1, 3); if (!anyBad(k)) sortReport(k); }},
 {"Top-K busiest zones (heap)", {"K (1-4)"}, [](string* a) { int k = NUM(a[0], 1, 4); if (!anyBad(k)) topZones(k); }},
};
Act ACT_FILE[] = {
 {"Save to cityops_save.txt", {}, [](string*) { say(saveAll("cityops_save.txt") ? "Saved." : "Could not write the file."); }},
 {"Load from cityops_save.txt", {}, [](string*) { say(loadAll("cityops_save.txt") ? "Loaded. (Undo history starts fresh.)" : "No save file found."); }},
};
Module MODS[] = {
 {"Citizen Registry",        "Citizens",  ACT_CIT,  CNT(ACT_CIT)},
 {"Request Registry",        "Requests",  ACT_REQ,  CNT(ACT_REQ)},
 {"Task Manager & Dispatch", "Dispatch",  ACT_TASK, CNT(ACT_TASK)},
 {"Notification Center",     "Alerts",    ACT_NOTE, CNT(ACT_NOTE)},
 {"Undo / Redo Manager",     "Undo/Redo", ACT_UNDO, CNT(ACT_UNDO)},
 {"Road Network & Routing",  "Roads",     ACT_ROAD, CNT(ACT_ROAD)},
 {"Task Dependency Planner", "Rules",     ACT_DEP,  CNT(ACT_DEP)},
 {"Public Transport Planner","Transport", ACT_BUS,  CNT(ACT_BUS)},
 {"Department Hierarchy",    "Hierarchy", ACT_TREE, CNT(ACT_TREE)},
 {"Reports & Rankings",      "Reports",   ACT_REP,  CNT(ACT_REP)},
 {"Save / Load",             "Save/Load", ACT_FILE, CNT(ACT_FILE)},
};
const int NMOD = CNT(MODS);

/*============================== RAYLIB GUI ===============================*/
#ifdef USE_GUI
// Drawn on a "virtual" 1240x700 screen scaled to the window. Long text is WRAPPED onto the next line (wrap), never cut.
Font gf, mf; bool customFont = false, haveMono = false; Font* cf = &gf;      // normal font, monospace font, current
float U = 1.0f; bool gClick = false;
const Color DC[5] = {Color{52,120,246,255}, Color{240,190,30,255}, Color{230,130,40,255}, Color{60,170,90,255}, Color{220,50,50,255}};
const Color cBG = {14,19,32,255}, cPanel = {24,33,54,255}, cLine = {52,68,104,255}, cBtn = {48,78,140,255}, cOn = {60,130,230,255};
const Color cText = {236,240,248,255}, cDim = {160,172,196,255}, cAcc = {110,180,255,255};
const Color cGood = {80,200,120,255}, cWarn = {250,215,80,255}, cBad = {255,105,105,255};
const Color cDark = {40,55,90,255}, cGreen = {40,140,80,255};
ostringstream cap;                        // everything the program prints while the GUI runs is captured here
#define DO(x) do { cap.str(""); x; } while (0)
int tab = 0, sel = -1, oscroll = 0, focusId = -1;
int selTask = 0, selNode = -1, selPlace = -1, selCit = 0, selDept = 0, selPrio = 2, bscroll = 0;
bool roadMode = false, newestFirst = true, urgentFirst = false;
string inp[6];
float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
float sp(float sz) { return (cf == &mf ? haveMono : customFont) ? 0.5f : sz / 10.0f; }
float tw(const string& s, float sz) { return MeasureTextEx(*cf, s.c_str(), sz, sp(sz)).x; }
void txt(const string& s, float x, float y, float sz, Color c) { DrawTextEx(*cf, s.c_str(), Vector2{x, y}, sz, sp(sz), c); }
void txtCenter(const string& s, float cx, float y, float sz, Color c) { txt(s, cx - tw(s, sz) / 2, y, sz, c); }
bool hit(float x, float y, float w, float h) { Vector2 m = GetMousePosition(); m.x /= U; m.y /= U; return m.x >= x && m.x < x + w && m.y >= y && m.y < y + h; }
// Word-wrap: splits s into lines no wider than maxW (very long words are broken too). Keeps leading spaces, indents
// continuation lines, returns the number of lines (<= maxN).
int wrap(const string& s, float maxW, float sz, string* out, int maxN) {
    size_t i = 0; while (i < s.size() && s[i] == ' ') i++;
    string cur = s.substr(0, i); bool has = false; int n = 0;
    while (i < s.size() && n < maxN) {
        size_t j = s.find(' ', i); if (j == string::npos) j = s.size();
        string w = s.substr(i, j - i); i = j + 1;
        if (w.empty()) continue;
        string t = has ? cur + " " + w : cur + w;
        if (tw(t, sz) <= maxW) { cur = t; has = true; continue; }
        if (has) { out[n++] = cur; cur = "  "; has = false; }
        while (n < maxN && w.size() > 1 && tw(cur + w, sz) > maxW) {
            size_t k = w.size(); while (k > 1 && tw(cur + w.substr(0, k), sz) > maxW) k--;
            out[n++] = cur + w.substr(0, k); w = w.substr(k); cur = "  ";
        }
        cur += w; has = true;
    }
    if (has && n < maxN) out[n++] = cur;
    if (n == 0) out[n++] = "";
    return n;
}
int wrapText(const string& s, float x, float y, float maxW, float sz, Color c, float step = 16, int maxN = 2) {   // draw wrapped, return lines
    string l[5]; int n = wrap(s, maxW, sz, l, maxN);
    for (int i = 0; i < n; i++) txt(l[i], x, y + i * step, sz, c);
    return n;
}
Color lighten(Color c, int d) {
    int r = c.r + d, g = c.g + d, b = c.b + d;
    return Color{(unsigned char)(r > 255 ? 255 : r), (unsigned char)(g > 255 ? 255 : g), (unsigned char)(b > 255 ? 255 : b), 255};
}
bool btn(const string& label, float x, float y, float w, float h, Color base, bool glow = false) {
    bool hv = hit(x, y, w, h);
    DrawRectangleRounded(Rectangle{x, y, w, h}, 0.25f, 6, hv ? lighten(base, 35) : base);
    if (glow) DrawRectangleLinesEx(Rectangle{x, y, w, h}, 2, WHITE);
    float sz = h * 0.56f; if (sz > 20) sz = 20;
    float tl = tw(label, sz); if (tl > w - 10) { sz = sz * (w - 10) / tl; tl = tw(label, sz); }    // shrink text to fit the button
    txt(label, x + (w - tl) / 2, y + (h - sz) / 2 - 1, sz, WHITE);
    return hv && gClick;
}
void panel(float x, float y, float w, float h, const string& title) {
    DrawRectangleRounded(Rectangle{x, y, w, h}, 0.02f, 8, cPanel);
    DrawRectangleLinesEx(Rectangle{x, y, w, h}, 1, cLine);
    txt(title, x + 12, y + 8, 19, cAcc);
}
Color prioColor(int p) { return p >= 4 ? cBad : (p == 3 ? Color{255,170,70,255} : (p == 2 ? cText : cDim)); }
Color statColor(int s) { return s == 0 ? cWarn : (s == 1 ? cAcc : (s == 2 ? cGood : cDim)); }
int curCit() { return nCit ? (selCit < nCit ? selCit : 0) : -1; }       // index of the chosen caller (-1 = anonymous)
int curCitId() { return curCit() >= 0 ? cit[curCit()].id : 0; }
// text box: click to focus, type, Backspace, Ctrl+V paste
void field(int id, string& s, float x, float y, float w, float h) {
    if (gClick && hit(x, y, w, h)) focusId = id;
    bool f = (focusId == id);
    DrawRectangleRounded(Rectangle{x, y, w, h}, 0.2f, 6, Color{30,42,70,255});
    DrawRectangleLinesEx(Rectangle{x, y, w, h}, f ? 2 : 1, f ? cAcc : cLine);
    if (f) {
        int ch; while ((ch = GetCharPressed()) > 0) if (ch >= 32 && ch < 127 && s.size() < 80) s += (char)ch;
        if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_V))
            for (const char* c = GetClipboardText(); c && *c; c++) if (*c >= 32 && *c < 127 && s.size() < 80) s += *c;
        static float hold = 0;                              // holding Backspace repeats
        hold = IsKeyDown(KEY_BACKSPACE) ? hold + GetFrameTime() : 0;
        if ((IsKeyPressed(KEY_BACKSPACE) || hold > 0.5f) && !s.empty()) { s.erase(s.size() - 1); if (hold > 0.5f) hold = 0.45f; }
    }
    string v = s; while (v.size() > 1 && tw(v, 19) > w - 22) v.erase(0, 1);      // while typing, show the END of the text
    txt(v, x + 10, y + (h - 19) / 2 - 1, 19, cText);
    if (f && ((int)(GetTime() * 2) % 2 == 0)) DrawRectangle((int)(x + 12 + tw(v, 19)), (int)(y + 7), 2, (int)(h - 14), cText);
}
// scrolling monospace text area: every long line is WRAPPED, nothing is hidden
void outPanel(float x, float y, float w, float h, const string& text) {
    panel(x, y, w, h, "OUTPUT");
    static string L[3000]; int n = 0; cf = &mf;
    istringstream in(text); string ln;
    while (n < 2990 && getline(in, ln)) n += wrap(ln, w - 28, 17, L + n, 3000 - n);
    float lh = 23; int vis = (int)((h - 46) / lh); if (vis < 1) vis = 1;
    if (hit(x, y, w, h)) oscroll -= (int)GetMouseWheelMove() * 3;
    if (oscroll > n - vis) oscroll = n - vis;
    if (oscroll < 0) oscroll = 0;
    for (int i = 0; i < vis && oscroll + i < n; i++) txt(L[oscroll + i], x + 14, y + 38 + i * lh, 17, cText);
    cf = &gf;
    if (text.empty()) txt(sel < 0 ? "Choose an action above." : "(no output)", x + 14, y + 38, 17, cDim);
    if (n > vis) txt("lines " + S(oscroll + 1) + "-" + S(oscroll + vis < n ? oscroll + vis : n) + " of " + S(n) + "  (mouse wheel to scroll)", x + w - 330, y + 10, 15, cDim);
}
void clearInputs() { cap.str(""); oscroll = 0; for (int i = 0; i < 6; i++) inp[i] = ""; }
void switchTab(int t) { tab = t; sel = -1; focusId = -1; selNode = -1; clearInputs(); }

/*---------------------- module page (all sub-modules) --------------------*/
void modulePage(float Wv, float Hv) {
    const Module& m = MODS[tab - 1];
    float M = 10, x = M, y = 94, w = Wv - 2 * M, h = Hv - y - M;
    panel(x, y, w, h, m.name);
    float bx = x + 12, by = y + 40, bh = 36;
    for (int i = 0; i < m.n; i++) {                                  // sub-module buttons
        float bw = tw(m.acts[i].label, 19) + 32;
        if (bx + bw > x + w - 12) { bx = x + 12; by += bh + 8; }
        if (btn(m.acts[i].label, bx, by, bw, bh, i == sel ? cOn : cBtn, i == sel)) {
            sel = i; focusId = 0; clearInputs();
            if (!m.acts[i].in[0]) m.acts[i].fn(inp);                 // no input needed -> run now
        }
        bx += bw + 8;
    }
    by += bh + 14;
    const Act* a = sel >= 0 ? &m.acts[sel] : 0;
    int ni = 0; while (a && ni < 6 && a->in[ni]) ni++;
    if (ni) {                                                        // input boxes + Run
        float fw = (w - 24 - 20) / 3;
        if (IsKeyPressed(KEY_TAB)) focusId = (focusId + 1) % ni;
        for (int k = 0; k < ni; k++) {
            float fx = x + 12 + (k % 3) * (fw + 10), fy = by + (k / 3) * 68;
            wrapText(a->in[k], fx, fy, fw, 15, cDim, 16, 1);
            field(k, inp[k], fx, fy + 22, fw, 36);
        }
        by += ((ni + 2) / 3) * 68 + 2;
        if (btn("Run  (Enter)", x + 12, by, 170, 38, cGreen) | IsKeyPressed(KEY_ENTER)) { cap.str(""); oscroll = 0; a->fn(inp); }
        string help = "Places: ";                                    // help text wraps onto as many lines as it needs
        for (int i = 0; i < N; i++) help += S(i) + " " + PLACE[i] + (i + 1 < N ? ", " : "");
        help += "  |  Dept: 0 Water, 1 Electricity, 2 Roads, 3 Sanitation, 4 Emergency  |  Priority: 1 Low .. 5 Critical  (names work too)";
        cf = &mf; int nh = wrapText(help, x + 200, by - 4, w - 212, 14, cDim, 16, 5);
        cf = &gf; by += (nh * 16 > 42 ? nh * 16 : 42) + 10;
    }
    outPanel(x + 8, by, w - 16, y + h - by - 8, cap.str());
}

/*------------------------------- dashboard -------------------------------*/
void cityMap(float lx, float top, float lw, float H) {
    panel(lx, top, lw, H, "CITY MAP");
    wrapText(roadMode ? "Road mode: click two places to block / reopen their road" : "Click a place to set the location of a new request", lx + 125, top + 6, lw - 140, 15, roadMode ? cWarn : cDim);
    float px = lx + 58, pw = lw - 116, py = top + 72, ph = H - 72 - 100, r = 16;
    float nx[N], ny[N];
    for (int n = 0; n < N; n++) { nx[n] = px + pw * (n % 4) / 3.0f; ny[n] = py + ph * (n / 4) / 3.0f; }
    for (int u = 0; u < N; u++) for (Edge* e = road[u]; e; e = e->nx) if (u < e->to)
        DrawLineEx(Vector2{nx[u], ny[u]}, Vector2{nx[e->to], ny[e->to]}, e->blocked ? 3.0f : 2.0f, e->blocked ? cBad : Color{85,105,150,255});
    for (int i = 0; i + 1 < routeN; i++)                                              // last dispatch route
        DrawLineEx(Vector2{nx[route[i]], ny[route[i]]}, Vector2{nx[route[i + 1]], ny[route[i + 1]]}, 4.0f, Color{120,255,120,255});
    for (int u = 0; u < N; u++) for (Edge* e = road[u]; e; e = e->nx) if (u < e->to) {  // minutes on roads
        int v = e->to; string wt = S(e->w); float tx = (nx[u] + nx[v]) / 2, ty = (ny[u] + ny[v]) / 2, t = tw(wt, 14);
        DrawRectangle((int)(tx - t / 2 - 2), (int)(ty - 8), (int)(t + 4), 16, cPanel);
        txt(wt, tx - t / 2, ty - 8, 14, e->blocked ? cBad : cDim);
    }
    for (int n = 0; n < N; n++) {
        float x = nx[n], y = ny[n];
        if (gClick && hit(x - r - 4, y - r - 4, 2 * r + 8, 2 * r + 8)) {
            if (!roadMode) selPlace = (selPlace == n) ? -1 : n;
            else if (selNode == -1) selNode = n; else if (selNode == n) selNode = -1;
            else { DO(toggleRoad(selNode, n)); selNode = -1; }
        }
        Color ring = (selNode == n) ? Color{255,150,60,255} : ((selPlace == n && !roadMode) ? cWarn : Color{80,100,145,255});
        DrawCircleV(Vector2{x, y}, r, ring);
        DrawCircleV(Vector2{x, y}, r - 3.5f, Color{32,44,72,255});
        txtCenter(PLACE[n], x, y - r - 22, 16, cText);
        int cnt = 0; for (TNode* p = head; p; p = p->next) if (p->t.node == n && p->t.status < 2) cnt++;
        if (cnt) { DrawCircleV(Vector2{x + r, y - r}, 10, cBad); txtCenter(S(cnt), x + r, y - r - 8, 15, WHITE); }
        for (int i = 0, k = 0; i < NCREW; i++) if (crew[i].node == n) {
            float qx = x - r + k++ * 15, qy = y + r + 4;
            DrawRectangle((int)qx, (int)qy, 12, 12, crew[i].task ? Color{85,85,85,255} : DC[crew[i].dept]);
            if (crew[i].task) DrawRectangleLinesEx(Rectangle{qx, qy, 12, 12}, 1, WHITE);
        }
    }
    wrapText("Coloured square = free crew (grey = busy).  Red badge = open requests.  Green line = last dispatch route.", lx + 14, top + H - 78, lw - 28, 15, cDim, 16, 3);
    float ly = top + H - 28, x = lx + 14;
    for (int d = 0; d < 5; d++) { DrawRectangle((int)x, (int)ly + 3, 12, 12, DC[d]); txt(DEPT[d], x + 17, ly, 15, cDim); x += 17 + tw(DEPT[d], 15) + 16; }
}
void requestBoard(float rx, float top, float rw, float boardH) {
    panel(rx, top, rw, boardH, "REQUEST BOARD");
    if (btn(newestFirst ? "Newest first" : "Oldest first", rx + rw - 150, top + 6, 138, 28, cBtn)) { newestFirst = !newestFirst; bscroll = 0; }
    Task* rows[MAXT]; int nr = 0;
    for (TNode* p = newestFirst ? tail : head; p; p = newestFirst ? p->prev : p->next) if (p->t.status != 3) rows[nr++] = &p->t;
    float rowH = 26, listY = top + 62; int vis = (int)((boardH - 62 - 24) / rowH); if (vis < 1) vis = 1;
    txt("ID", rx + 30, top + 40, 15, cDim); txt("Priority", rx + rw * 0.12f, top + 40, 15, cDim); txt("Dept", rx + rw * 0.29f, top + 40, 15, cDim);
    txt("Location", rx + rw * 0.50f, top + 40, 15, cDim); txt("Status", rx + rw - 100, top + 40, 15, cDim);
    if (hit(rx, top, rw, boardH)) bscroll -= (int)GetMouseWheelMove();
    if (bscroll > nr - vis) bscroll = nr - vis;
    if (bscroll < 0) bscroll = 0;
    for (int i = 0; i < vis && bscroll + i < nr; i++) {
        Task& t = *rows[bscroll + i]; float y = listY + i * rowH; Color dim = t.status == 2 ? cDim : cText;
        bool over = hit(rx + 4, y, rw - 8, rowH - 2);
        if (gClick && over) selTask = (selTask == t.id) ? 0 : t.id;
        if (selTask == t.id || over) DrawRectangleRounded(Rectangle{rx + 6, y, rw - 12, rowH - 3}, 0.2f, 4, selTask == t.id ? Color{50,72,125,255} : Color{36,48,80,255});
        DrawRectangle((int)rx + 12, (int)y + 3, 6, (int)rowH - 9, DC[t.dept]);
        txt("#" + S(t.id), rx + 30, y + 2, 18, dim);
        txt(PRIO[t.prio], rx + rw * 0.12f, y + 2, 18, t.status == 2 ? cDim : prioColor(t.prio));
        txt(DEPT[t.dept], rx + rw * 0.29f, y + 2, 18, dim);
        txt(PLACE[t.node], rx + rw * 0.50f, y + 2, 18, dim);
        txt(STAT[t.status], rx + rw - 100, y + 2, 18, statColor(t.status));
    }
    if (nr == 0) txt("No requests yet.", rx + 20, listY + 4, 18, cDim);
    if (nr > vis) txt("Showing " + S(bscroll + 1) + "-" + S(bscroll + vis < nr ? bscroll + vis : nr) + " of " + S(nr) + "  (mouse wheel)", rx + 14, top + boardH - 22, 14, cDim);
}
void notifPanel(float rx, float ny, float rw, float nh) {
    panel(rx, ny, rw, nh, "NOTIFICATIONS");
    float bw = 104, bx = rx + rw - 12 - (3 * bw + 12);
    if (btn(urgentFirst ? "Urgent: ON" : "Urgent: OFF", bx, ny + 6, bw, 28, urgentFirst ? Color{170,60,60,255} : cBtn)) urgentFirst = !urgentFirst;
    if (btn("Read all", bx + bw + 6, ny + 6, bw, 28, cBtn)) for (int i = 0; i < nq.n; i++) nq.at(i).read = true;
    if (btn("Dismiss", bx + 2 * bw + 12, ny + 6, bw, 28, cBtn)) nq.popBack();
    Notif* list[16]; int nl = collectNotifs(list, urgentFirst);
    float top = ny + 42, room = nh - 46, rh[16], used = 0; string ln[16][2]; int k[16];
    for (int i = 0; i < nl; i++) {                                   // a long message simply uses 2 lines
        k[i] = wrap(list[i]->to + ": " + list[i]->msg, rw - 66, 16, ln[i], 2); rh[i] = k[i] * 17 + 5;
    }
    int last = nl; while (last > 0 && used + rh[last - 1] <= room) used += rh[--last];   // last = max scroll
    static int ns = 0; static bool drag = false;
    if (hit(rx, ny, rw, nh)) ns -= (int)GetMouseWheelMove();
    if (last > 0) {                                                  // scroll bar (wheel or drag)
        float th = clampf(room * (nl - last) / nl, 20, room), bar = rx + rw - 16;
        if (gClick && hit(bar - 4, top, 16, room)) drag = true;
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) drag = false;
        if (drag) ns = (int)((GetMousePosition().y / U - top - th / 2) / (room - th + 1) * last + 0.5f);
    }
    ns = ns > last ? last : ns; ns = ns < 0 ? 0 : ns;
    if (last > 0) {
        float th = clampf(room * (nl - last) / nl, 20, room);
        DrawRectangleRounded(Rectangle{rx + rw - 16, top, 8, room}, 1, 4, cDark);
        DrawRectangleRounded(Rectangle{rx + rw - 16, top + (room - th) * ns / last, 8, th}, 1, 4, cAcc);
    }
    float y = top;
    for (int i = ns; i < nl && y + rh[i] <= top + room; i++) {
        Notif* x = list[i];
        if (gClick && hit(rx + 4, y, rw - 28, rh[i])) x->read = true;    // click = mark as read
        DrawCircleV(Vector2{rx + 20, y + 10}, 4, x->urgent ? cBad : (x->read ? Color{90,98,118,255} : cAcc));
        for (int j = 0; j < k[i]; j++) txt(ln[i][j], rx + 34, y + 1 + j * 17, 16, x->urgent ? cBad : (x->read ? cDim : cText));
        y += rh[i];
    }
    if (nl == 0) txt("No notifications.", rx + 20, ny + 43, 17, cDim);
}
void controls(float rx, float cy, float rw, float ch) {
    panel(rx, cy, rw, ch, "CONTROLS");
    txt("select a request in the board first", rx + 120, cy + 11, 15, cDim);
    float cx = rx + 12, cw = rw - 24, g = 8, bh = 30, bw = (cw - 3 * g) / 4;
    float y0 = cy + 34, y1 = y0 + bh + 6, y2 = y1 + bh + 8, y3 = y2 + bh + 6;
    Task* sl = selTask ? findTask(selTask) : 0;
    if (btn("Dispatch", cx, y0, bw, bh, cBtn)) DO(assignNext());
    if (btn("Complete", cx + (bw + g), y0, bw, bh, cBtn)) { if (sl) DO(completeTask(selTask)); else say("Select a request first."); }
    if (btn("Cancel", cx + 2 * (bw + g), y0, bw, bh, cBtn)) { if (sl) DO(cancelTask(selTask)); else say("Select a request first."); }
    if (btn("Priority +", cx + 3 * (bw + g), y0, bw, bh, cBtn)) { if (sl) DO(editPriority(selTask, sl->prio < 5 ? sl->prio + 1 : 5)); else say("Select a request first."); }
    if (btn("Undo", cx, y1, bw, bh, cBtn)) DO(moveCmd(false));
    if (btn("Redo", cx + (bw + g), y1, bw, bh, cBtn)) DO(moveCmd(true));
    if (btn("Emergency", cx + 2 * (bw + g), y1, bw, bh, Color{170,50,50,255})) DO(reportEmergency(curCitId(), selPlace >= 0 ? selPlace : rand() % N, "Accident reported"));
    if (btn(roadMode ? "Road mode: ON" : "Road mode: OFF", cx + 3 * (bw + g), y1, bw, bh, roadMode ? Color{200,110,30,255} : cBtn, roadMode)) { roadMode = !roadMode; selNode = -1; }
    txt("New request", cx, y2 + 6, 16, cAcc);                                          // new request row
    float chipX = cx + 104, chipW = (cw - 104 - 4 * 6) / 5;
    for (int d = 0; d < 5; d++) if (btn(DEPT[d], chipX + d * (chipW + 6), y2, chipW, bh, selDept == d ? DC[d] : cDark, selDept == d)) selDept = d;
    float x = cx;
    if (btn("-", x, y3, 32, bh, cBtn) && selPrio > 1) selPrio--;
    x += 38; DrawRectangleRounded(Rectangle{x, y3, 90, bh}, 0.25f, 6, Color{34,46,76,255});
    txtCenter(PRIO[selPrio], x + 45, y3 + 6, 18, prioColor(selPrio)); x += 96;
    if (btn("+", x, y3, 32, bh, cBtn) && selPrio < 5) selPrio++;
    x += 40;
    if (btn(nCit ? cit[curCit()].name : string("Anonymous"), x, y3, 150, bh, cDark) && nCit) selCit = (selCit + 1) % nCit;   // caller picker
    x += 158;
    float subX = cx + cw - 90; string al[2];
    int na = wrap(selPlace >= 0 ? string("@ ") + PLACE[selPlace] : string("@ (click a place)"), subX - x - 8, 16, al, 2);
    for (int i = 0; i < na; i++) txt(al[i], x, y3 + (na == 1 ? 6 : 0) + i * 15, 16, selPlace >= 0 ? cWarn : cDim);
    if (btn("Submit", subX, y3, 90, bh, cGreen)) {
        const char* ex[5] = {"Water leak", "Power cut", "Broken road", "Overflowing bins", "Accident reported"};
        if (selPlace < 0) say("Click a place on the map first.");
        else DO(addTask(curCitId(), ex[selDept], selDept, selPlace, selPrio, 20 - 3 * selPrio));
    }
    int nm = wrapText(lastMsg.substr(0, lastMsg.find('\n')), cx, y3 + bh + 5, cw, 15, cWarn);     // last message
    string info = "Undo: " + S(undoS.top) + "   Redo: " + S(redoS.top);
    if (sl) info += "   |   Selected #" + S(sl->id) + ": " + sl->desc + " (" + citName(sl->citizen) + ")";
    wrapText(info, cx, y3 + bh + 8 + nm * 16, cw, 14, cDim, 15);
}
void dashboard(float Wv, float Hv) {
    float M = 10, top = 94, H = Hv - top - M;
    float lx = M, lw = (float)(int)(Wv * 0.46f), rx = lx + lw + M, rw = Wv - rx - M;
    float boardH = H * 0.33f, notifH = H * 0.21f, ctrlH = H - boardH - notifH - 2 * M;
    float notifY = top + boardH + M, ctrlY = notifY + notifH + M;
    cityMap(lx, top, lw, H);
    requestBoard(rx, top, rw, boardH);
    notifPanel(rx, notifY, rw, notifH);
    controls(rx, ctrlY, rw, ctrlH);
}

/*--------------------------------- window --------------------------------*/
bool loadFont(Font& out, const char* const* paths, int n) {          // first font file that exists and loads
    for (int i = 0; i < n; i++) if (FileExists(paths[i])) {
        Font f = LoadFontEx(paths[i], 48, 0, 0);
        if (f.texture.id != 0) { out = f; SetTextureFilter(out.texture, TEXTURE_FILTER_BILINEAR); return true; }
    }
    return false;
}
void runGUI() {
    streambuf* oldBuf = cout.rdbuf(cap.rdbuf());                                      // capture all output
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(1240, 700, "CityOps - Smart City Dashboard");
    SetWindowMinSize(900, 520);
    SetTargetFPS(60);
    const char* fp[] = {"C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf", "/Library/Fonts/Arial.ttf",
                        "/System/Library/Fonts/Supplemental/Arial.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"};
    const char* mp[] = {"C:/Windows/Fonts/consola.ttf", "C:/Windows/Fonts/cour.ttf", "/System/Library/Fonts/Supplemental/Courier New.ttf",
                        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"};
    gf = mf = GetFontDefault();                                                       // nicer fonts if the system has them
    customFont = loadFont(gf, fp, 5);
    haveMono = loadFont(mf, mp, 4);
    cf = &gf; switchTab(0);
    while (!WindowShouldClose()) {
        int Wd = GetScreenWidth(), Ht = GetScreenHeight();
        U = clampf(Wd / 1240.0f < Ht / 700.0f ? Wd / 1240.0f : Ht / 700.0f, 0.6f, 4.0f);
        float Wv = Wd / U, Hv = Ht / U, M = 10;
        gClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        BeginDrawing();
        ClearBackground(cBG);
        Camera2D cam; cam.offset = Vector2{0, 0}; cam.target = Vector2{0, 0}; cam.rotation = 0; cam.zoom = U;
        BeginMode2D(cam);
        int c[4]; counts(c);
        txt("CityOps", M + 4, 6, 36, cText);
        txt("Smart City Dashboard", M + 175, 20, 19, cDim);
        string sl[4] = {"Pending " + S(c[0]), "Assigned " + S(c[1]), "Done " + S(c[2]), "Free crews " + S(c[3])};
        Color sc[4] = {cWarn, cAcc, cGood, cText};
        float x = Wv - M - 4;
        for (int i = 3; i >= 0; i--) { x -= tw(sl[i], 20); txt(sl[i], x, 16, 20, sc[i]); x -= 24; }
        float tabW = (Wv - 2 * M - NMOD * 4) / (NMOD + 1);                            // tab bar: Dashboard + every module
        for (int i = 0; i <= NMOD; i++)
            if (btn(i == 0 ? "Dashboard" : MODS[i - 1].tab, M + i * (tabW + 4), 52, tabW, 34, i == tab ? cOn : cBtn, i == tab) && i != tab) switchTab(i);
        if (tab == 0) dashboard(Wv, Hv); else modulePage(Wv, Hv);
        EndMode2D();
        if (gClick || IsKeyPressed(KEY_ENTER)) saveAll(AUTO);
        EndDrawing();
    }
    if (customFont) UnloadFont(gf);
    if (haveMono) UnloadFont(mf);
    CloseWindow();
    cout.rdbuf(oldBuf);
}
#endif

/*============================ CONSOLE MENUS ==============================*/
string readLine(const string& p) { string s; cout << p; if (!getline(cin, s)) { cout << "\n"; exit(0); } return s; }
int pick(const char* title, const char* const* items, int n) {   // show a menu, return a valid choice
    cout << "\n--- " << title << " ---\n";
    for (int i = 0; i < n; i++) cout << setw(2) << (i + 1) << ". " << items[i] << "\n";
    cout << " 0. Back\n";
    for (;;) {
        int v = NUM(readLine("Choose: "), 0, n); if (v >= 0) return v;
        cout << "  Please enter a number from 0 to " << n << ".\n";
    }
}
void listPlaces() {
    for (int i = 0; i < N; i++) cout << right << setw(2) << i << " " << left << setw(13) << PLACE[i] << ((i % 4 == 3) ? "\n" : "");
    cout << right << "(type the number or the name)\n";
}
void runMenu(const Module& m) {                              // console menu: skips GUI-only actions
    const char* names[12]; const Act* acts[12]; int n = 0;
    for (int i = 0; i < m.n; i++) if (!m.acts[i].guiOnly) { acts[n] = &m.acts[i]; names[n++] = m.acts[i].label; }
    for (;;) {
        int c = pick(m.name, names, n); if (!c) return;
        const Act& a = *acts[c - 1]; string v[6]; bool shown = false;
        for (int i = 0; i < 6 && a.in[i]; i++) {
            string l = lower(a.in[i]);
            if (!shown && l.find("place") != string::npos) { listPlaces(); shown = true; }
            if (l.find("department") == 0) cout << "Departments: 0 Water, 1 Electricity, 2 Roads, 3 Sanitation, 4 Emergency\n";
            v[i] = readLine(string(a.in[i]) + ": ");
        }
        a.fn(v); saveAll(AUTO);
    }
}
int main() {
    srand((unsigned)time(0));
    buildCity(); buildBus(); initCrews(); buildTree();
    if (!loadAll(AUTO)) { seedDemo(); saveAll(AUTO); }          // demo on first run only
    const char* names[NMOD + 1]; const Module* mods[NMOD]; int n = 0;
    for (int i = 0; i < NMOD; i++)
        for (int k = 0; k < MODS[i].n; k++) if (!MODS[i].acts[k].guiOnly) { mods[n] = &MODS[i]; names[n++] = MODS[i].name; break; }
    names[n] = "GUI Dashboard (Raylib, all features)";
    for (;;) {
        int c[4], unread = 0; counts(c);
        for (int i = 0; i < nq.n; i++) if (!nq.at(i).read) unread++;
        cout << "\n==================== CityOps ====================\n"
             << " Pending " << c[0] << " | Assigned " << c[1] << " | Free crews " << c[3] << " | Unread " << unread << "\n";
        int ch = pick("MAIN MENU", names, n + 1);
        if (ch == 0) { cout << "Goodbye!\n"; return 0; }
        if (ch <= n) runMenu(*mods[ch - 1]);
        else {
#ifdef USE_GUI
            runGUI();
#else
            cout << "GUI was not compiled in. Remove the // before '#define USE_GUI' at the top of this file and link raylib.\n";
#endif
        }
    }
}