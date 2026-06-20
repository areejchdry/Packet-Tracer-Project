#include <iostream>
#include <string>
#include <iomanip>
#include <windows.h>
#include <fstream>
#include <conio.h> 

using namespace std;


const int INF = 999999;
const int MAX_ZONES = 6;
const int HASH_SIZE = 101;
const string FILENAME = "swift_manifest.txt";
const int AVG_MINUTES_PER_KM = 12;

// ==========================================
// MODULE 0: UI & VISUAL ENGINE
// ==========================================
void setUI(int text, int bg = 0) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (bg << 4) | text);
}

void resetUI() {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (0 << 4) | 7);
}

void drawLine(char start, char mid, char end, int width) {
    cout << "  " << start << string(width, mid) << end << endl;
}

// ==========================================
// MODULE 0.5: SECURITY SYSTEM
// ==========================================
bool authenticate() {
    string password = "";
    char ch;
    int attempts = 0;
    const string KEY = "admin123"; // Set your password here

    while (attempts < 3) {
        setUI(14); cout << "\n  [SECURITY]: RESTRICTED ACCESS";
        setUI(7); cout << "\n  ENTER SYSTEM KEY: ";
        password = "";

        // Masked Input Logic
        while ((ch = _getch()) != 13) { // 13 is Enter
            if (ch == 8) { // Backspace
                if (password.length() > 0) {
                    password.pop_back();
                    cout << "\b \b";
                }
            }
            else {
                password += ch;
                cout << "*";
            }
        }

        if (password == KEY) {
            setUI(10); cout << "\n\n  [SUCCESS]: Access Granted. Loading Swift-Ex Engine...\n";
            resetUI(); Sleep(1000);
            return true;
        }
        else {
            attempts++;
            setUI(12); cout << "\n\n  [DENIED]: Invalid Key. (" << 3 - attempts << " attempts remaining)\n";
            resetUI();
        }
    }
    setUI(12); cout << "  [CRITICAL]: System Lockdown. Please contact Admin.\n"; resetUI();
    return false;
}

// ==========================================
// MODULE 1: TRACKING & HISTORY (Linked List)
// ==========================================
class Event {
public:
    string status; Event* next;
    Event(string s) : status(s), next(nullptr) {}
};

class Parcel {
private:
    int id, priority, destZone, currentZone;
    double weight;
    string locationLabel;
    bool isDispatched;
    Event* historyHead, * historyTail;

public:
    Parcel* nextInHash;

    Parcel(int i, int p, double w, int z, int curZ = 0, string loc = "Warehouse_Hub")
        : id(i), priority(p), weight(w), destZone(z), currentZone(curZ),
        locationLabel(loc), isDispatched(false), historyHead(nullptr), historyTail(nullptr), nextInHash(nullptr) {
        addStatus("Initial Entry at Central Hub");
    }

    int getId() { return id; }
    int getPriority() { return priority; }
    int getDestZone() { return destZone; }
    int getCurrentZone() { return currentZone; }
    double getWeight() { return weight; }
    string getLocationLabel() { return locationLabel; }
    bool getDispatchStatus() { return isDispatched; }

    void setCurrentZone(int z) { currentZone = z; }
    void setDispatchStatus(bool status) { isDispatched = status; }
    void setLocationLabel(string loc) { locationLabel = loc; }

    void addStatus(string s) {
        Event* n = new Event(s);
        if (!historyHead) { historyHead = historyTail = n; }
        else { historyTail->next = n; historyTail = n; }
    }

    void displayFullStatus(string zN[]) {
        setUI(6); drawLine((char)201, (char)205, (char)187, 45);
        cout << "    TRACKING ID: #" << id << " | WEIGHT: " << weight << "kg" << endl;
        cout << "    CURRENT LOC: " << zN[currentZone] << " (P" << priority << ")" << endl;
        cout << "    DESTINATION: " << zN[destZone] << endl;
        drawLine((char)199, (char)196, (char)182, 45); resetUI();
        Event* t = historyHead;
        while (t) { cout << "    " << (char)175 << " " << t->status << endl; t = t->next; }
        setUI(6); drawLine((char)200, (char)205, (char)188, 45); resetUI();
    }
};

// ==========================================
// MODULE 2: ROUTING ENGINE (Dijkstra)
// ==========================================
struct Edge { int to, w; bool isBlocked; Edge* next; };

class RoutingEngine {
    Edge* adj[MAX_ZONES];
public:
    string zN[MAX_ZONES] = { "Hub", "North", "South", "East", "West", "Suburbs" };
    RoutingEngine() { for (int i = 0; i < MAX_ZONES; i++) adj[i] = nullptr; }

    void addRoad(int u, int v, int w) {
        adj[u] = new Edge{ v, w, false, adj[u] };
        adj[v] = new Edge{ u, w, false, adj[v] };
    }

    void toggleRoad(int u, int v, bool status) {
        bool found = false;
        for (Edge* e = adj[u]; e; e = e->next) if (e->to == v) { e->isBlocked = status; found = true; }
        for (Edge* e = adj[v]; e; e = e->next) if (e->to == u) { e->isBlocked = status; found = true; }
        setUI(status ? 12 : 10);
        if (found) cout << "  [SYSTEM]: Road " << zN[u] << "<->" << zN[v] << (status ? " BLOCKED." : " OPENED.") << endl;
        else cout << "  [!] Error: Path not found." << endl;
        resetUI();
    }

    int findPath(int s, int d, int pathArray[], int& pathSize) {
        int dist[MAX_ZONES], par[MAX_ZONES]; bool vis[MAX_ZONES] = { 0 };
        for (int i = 0; i < MAX_ZONES; i++) { dist[i] = INF; par[i] = -1; } dist[s] = 0;
        for (int i = 0; i < MAX_ZONES; i++) {
            int u = -1;
            for (int j = 0; j < MAX_ZONES; j++) if (!vis[j] && (u == -1 || dist[j] < dist[u])) u = j;
            if (u == -1 || dist[u] == INF) break; vis[u] = 1;
            for (Edge* e = adj[u]; e; e = e->next)
                if (!e->isBlocked && dist[u] + e->w < dist[e->to]) { dist[e->to] = dist[u] + e->w; par[e->to] = u; }
        }
        if (dist[d] == INF) { pathSize = 0; return INF; }
        int temp[MAX_ZONES], count = 0;
        for (int v = d; v != -1; v = par[v]) temp[count++] = v;
        pathSize = count;
        for (int i = 0; i < count; i++) pathArray[i] = temp[count - 1 - i];
        return dist[d];
    }

    void showNetworkGrid() {
        setUI(6); drawLine((char)201, (char)205, (char)187, 52);
        cout << "              LIVE LOGISTICS NETWORK GRID\n";
        drawLine((char)204, (char)205, (char)185, 52); resetUI();
        for (int i = 0; i < MAX_ZONES; i++) {
            setUI(11); cout << "  [" << i << "] " << zN[i] << endl; resetUI();
            for (Edge* e = adj[i]; e; e = e->next) {
                cout << "        " << (char)200 << (char)205 << (char)205 << " ";
                if (e->isBlocked) { setUI(12); cout << "X--BLOCKED--X "; }
                else { setUI(8); cout << "Path to: "; resetUI(); cout << zN[e->to] << " (" << e->w << "km)"; }
                cout << endl;
            }
        }
    }
};

// ==========================================
// MODULE 3: SORTING HUB (Priority Queue)
// ==========================================
class SortingHub {
    Parcel** heap;
    int sz, cap;
public:
    SortingHub() : sz(0), cap(200) { heap = new Parcel * [cap]; }
    void insert(Parcel* p) {
        heap[++sz] = p;
        int i = sz;
        while (i > 1 && heap[i]->getPriority() < heap[i / 2]->getPriority()) {
            swap(heap[i], heap[i / 2]); i /= 2;
        }
    }
    Parcel* extract() {
        while (sz > 0) {
            Parcel* top = heap[1];
            heap[1] = heap[sz--];
            int i = 1;
            while (i * 2 <= sz) {
                int c = i * 2;
                if (c + 1 <= sz && heap[c + 1]->getPriority() < heap[c]->getPriority()) c++;
                if (heap[i]->getPriority() > heap[c]->getPriority()) { swap(heap[i], heap[c]); i = c; }
                else break;
            }
            if (!top->getDispatchStatus()) return top;
        }
        return nullptr;
    }
};

// ==========================================
// MODULE 4: CORE SWIFT-EX ENGINE
// ==========================================
class SwiftExEngine {
    SortingHub hub;
    RoutingEngine map;
    Parcel* registry[HASH_SIZE];

public:
    SwiftExEngine() {
        for (int i = 0; i < HASH_SIZE; i++) registry[i] = nullptr;
        map.addRoad(0, 1, 10); map.addRoad(1, 2, 15); map.addRoad(0, 3, 12);
        map.addRoad(3, 5, 25); map.addRoad(2, 4, 10); map.addRoad(4, 5, 8);
        loadFromFile();
    }

    void loadFromFile() {
        ifstream fin(FILENAME);
        if (!fin) return;
        int id, p, z, curZ; double w; string loc;
        while (fin >> id >> p >> w >> z >> curZ >> loc) {
            Parcel* n = new Parcel(id, p, w, z, curZ, loc);
            if (loc.find("Delivered") != string::npos || loc == "VOIDED") n->setDispatchStatus(true);
            else hub.insert(n);
            n->nextInHash = registry[id % HASH_SIZE]; registry[id % HASH_SIZE] = n;
        }
        fin.close();
    }

    void saveToFile() {
        ofstream fout(FILENAME);
        for (int i = 0; i < HASH_SIZE; i++) {
            Parcel* cur = registry[i];
            while (cur) {
                fout << cur->getId() << " " << cur->getPriority() << " " << cur->getWeight()
                    << " " << cur->getDestZone() << " " << cur->getCurrentZone() << " " << cur->getLocationLabel() << endl;
                cur = cur->nextInHash;
            }
        }
        fout.close();
    }

    //void traceAndDispatch(Parcel* p, string method) {
    //    if (!p) { setUI(12); cout << "  [!] No valid parcel selected.\n"; resetUI(); return; }
    //    int path[MAX_ZONES], len = 0;
    //    int dist = map.findPath(p->getCurrentZone(), p->getDestZone(), path, len);

    //    if (dist == INF) {
    //        setUI(12); cout << "  [ALERT]: Road Blocked! Dispatch failed.\n"; resetUI();
    //        return;
    //    }

    //    setUI(11); cout << "\n  [DISPATCHING]: ID #" << p->getId() << " (" << method << ")" << endl; resetUI();
    //    for (int i = 1; i < len; i++) {
    //        p->setCurrentZone(path[i]);
    //        string status = "In-Transit: Reached " + map.zN[path[i]];
    //        p->addStatus(status);
    //        cout << "    " << (char)175 << " " << status << endl;
    //        Sleep(800); // Visual delay
    //    }
    //    p->setDispatchStatus(true);
    //    p->setLocationLabel("Delivered_At_" + map.zN[p->getDestZone()]);
    //    p->addStatus("Final Delivery Confirmed (" + method + ")");
    //    saveToFile();
    //    setUI(10); cout << "  [OK]: Delivery Complete.\n"; resetUI();
    //}
    void traceAndDispatch(Parcel* p, string method) {
        if (!p) { setUI(12); cout << "  [!] No valid parcel selected.\n"; resetUI(); return; }
        int path[MAX_ZONES], len = 0;
        int totalDist = map.findPath(p->getCurrentZone(), p->getDestZone(), path, len);

        if (totalDist == INF) {
            setUI(12); cout << "  [ALERT]: Road Blocked! Dispatch failed.\n"; resetUI();
            return;
        }

        setUI(11); cout << "\n  [DISPATCHING]: ID #" << p->getId() << " (" << method << ")" << endl;
        cout << "  [TOTAL DISTANCE]: " << totalDist << " km" << endl; resetUI();

        for (int i = 1; i < len; i++) {
            int fromZone = path[i - 1];
            int toZone = path[i];

            // Logic to find the weight of the specific road taken
            int stepDist = 0;
            // You can also simply calculate the difference in Dijkstra distances
            // but manually looking up the edge weight is more robust for logging
            p->setCurrentZone(toZone);

            string status = "In-Transit: Reached " + map.zN[toZone];
            p->addStatus(status);

            // Displaying the specific jump distance
            cout << "    " << (char)175 << " " << status;
            setUI(8); cout << " (via " << map.zN[fromZone] << " jump)"; resetUI();
            cout << endl;

            Sleep(800); // Visual delay
        }

        p->setDispatchStatus(true);
        p->setLocationLabel("Delivered_At_" + map.zN[p->getDestZone()]);
        p->addStatus("Final Delivery Confirmed (" + method + ")");
        saveToFile();

        setUI(10); cout << "  [OK]: Delivery Complete. Trip: " << totalDist << "km\n"; resetUI();
    }
    void auditMissing() {
        setUI(14); cout << "\n  --- PRIORITY INVERSION AUDIT ---\n"; resetUI();
        int maxSentPriority = -1;
        bool found = false;

        for (int i = 0; i < HASH_SIZE; i++) {
            Parcel* cur = registry[i];
            while (cur) {
                if (cur->getDispatchStatus() && cur->getPriority() > maxSentPriority)
                    maxSentPriority = cur->getPriority();
                cur = cur->nextInHash;
            }
        }

        for (int i = 0; i < HASH_SIZE; i++) {
            Parcel* cur = registry[i];
            while (cur) {
                if (!cur->getDispatchStatus() && maxSentPriority != -1 && cur->getPriority() < maxSentPriority) {
                    setUI(12); cout << "  [STALLED]: Parcel #" << cur->getId() << " (P" << cur->getPriority() << ") was skipped!\n";
                    resetUI(); cout << "  Action - [D]ispatch [R]emove [S]kip: ";
                    char act; cin >> act; act = toupper(act);
                    if (act == 'D') traceAndDispatch(cur, "Audit_Recovery");
                    else if (act == 'R') {
                        cur->setDispatchStatus(true); cur->setLocationLabel("VOIDED");
                        cur->addStatus("Removed via Audit");
                    }
                    found = true;
                }
                cur = cur->nextInHash;
            }
        }
        if (!found) { setUI(10); cout << "  [OK]: All priorities are synchronized.\n"; resetUI(); }
    }

    void run() {
        int choice, id;
        while (true) {
            setUI(6); drawLine((char)201, (char)205, (char)187, 52);
            cout << "      SWIFT-EX | PRO LOGISTICS & ROUTE ENGINE\n";
            drawLine((char)204, (char)205, (char)185, 52); resetUI();
            cout << "  1. [ADD] Shipment        2. [DISPATCH] Next Cargo\n";
            cout << "  3. [TRACK] Search ID     4. [AUDIT] Missing Items\n";
            cout << "  5. [GRID] Network Map    6. [BLOCK/OPEN] Road\n";
            cout << "  7. [FORCE] Manual ID     8. [ETA] Live Distance\n";
            cout << "  9. [EXIT] Save & Off\n";
            setUI(6); drawLine((char)200, (char)205, (char)188, 52);
            setUI(11); cout << "  Command >> "; resetUI();

            if (!(cin >> choice)) break;
            if (choice == 1) {
                int p, z; double w;
                cout << "  ID: "; cin >> id;
                cout << "  Priority (1-3): "; cin >> p;
                cout << "  Weight: "; cin >> w;
                cout << "  Dest Zone (0-5): "; cin >> z;
                Parcel* n = new Parcel(id, p, w, z); hub.insert(n);
                n->nextInHash = registry[id % HASH_SIZE]; registry[id % HASH_SIZE] = n;
                saveToFile();
            }
            else if (choice == 2) traceAndDispatch(hub.extract(), "Standard_Auto");
            else if (choice == 3) {
                cout << "  Tracking ID: "; cin >> id;
                Parcel* p = registry[id % HASH_SIZE];
                while (p && p->getId() != id) p = p->nextInHash;
                if (p) p->displayFullStatus(map.zN); else cout << "  Not found.\n";
            }
            else if (choice == 4) auditMissing();
            else if (choice == 5) map.showNetworkGrid();
            else if (choice == 6) {
                int u, v, op; cout << "  Zones (u v): "; cin >> u >> v;
                cout << "  [1] Block [2] Open: "; cin >> op;
                map.toggleRoad(u, v, op == 1);
            }
            else if (choice == 7) {
                cout << "  Manual ID: "; cin >> id;
                Parcel* p = registry[id % HASH_SIZE];
                while (p && p->getId() != id) p = p->nextInHash;
                if (p && !p->getDispatchStatus()) traceAndDispatch(p, "Manual_Override");
                else cout << "  Invalid or already sent.\n";
            }
            else if (choice == 8) {
                cout << "  Tracking ID: "; cin >> id;
                Parcel* p = registry[id % HASH_SIZE];
                while (p && p->getId() != id) p = p->nextInHash;
                if (p) {
                    int dp[MAX_ZONES], dl = 0;
                    int d = map.findPath(p->getCurrentZone(), p->getDestZone(), dp, dl);
                    if (d == INF) cout << "  Route currently blocked!\n";
                    else cout << "  Remaining: " << d << "km (" << d * AVG_MINUTES_PER_KM << " mins)\n";
                }
            }
            else if (choice == 9) break;
        }
    }
};

int main() {
    system("cls"); // Clean terminal for login
    if (authenticate()) {
        SwiftExEngine app;
        app.run();
    }
    else {
        setUI(12); cout << "\n  Access permanently denied for this session.\n"; resetUI();
        Sleep(2000);
    }
    return 0;
}