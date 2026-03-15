/*
 * ██████╗██████╗ ██╗   ██╗    ███████╗ ██████╗██╗  ██╗███████╗██████╗
 *██╔════╝██╔══██╗██║   ██║    ██╔════╝██╔════╝██║  ██║██╔════╝██╔══██╗
 *██║     ██████╔╝██║   ██║    ███████╗██║     ███████║█████╗  ██║  ██║
 *██║     ██╔═══╝ ██║   ██║    ╚════██║██║     ██╔══██║██╔══╝  ██║  ██║
 *╚██████╗██║     ╚██████╔╝    ███████║╚██████╗██║  ██║███████╗██████╔╝
 * ╚═════╝╚═╝      ╚═════╝     ╚══════╝ ╚═════╝╚═╝  ╚═╝╚══════╝╚═════╝
 *        CPU Scheduling Algorithms Simulator  |  v1.0
 */

#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <iomanip>
#include <string>
#include <sstream>
#include <climits>
#include <numeric>
#include <cstring>

using namespace std;

// ── ANSI Colors ──────────────────────────────────────────────────────────────
#define RST     "\033[0m"
#define BOLD    "\033[1m"
#define DIM     "\033[2m"
#define FG_BLK  "\033[30m"
#define FG_RED  "\033[91m"
#define FG_GRN  "\033[92m"
#define FG_YLW  "\033[93m"
#define FG_BLU  "\033[94m"
#define FG_MAG  "\033[95m"
#define FG_CYN  "\033[96m"
#define FG_WHT  "\033[97m"
#define BG_BLK  "\033[40m"
#define BG_GRN  "\033[42m"
#define BG_YLW  "\033[43m"
#define BG_BLU  "\033[44m"
#define BG_RED  "\033[41m"
#define BG_MAG  "\033[45m"
#define BG_CYN  "\033[46m"
#define CLEAR   "\033[2J\033[H"

// ── Box Drawing ───────────────────────────────────────────────────────────────
#define TL "╔" 
#define TR "╗"
#define BL "╚"
#define BR "╝"
#define HH "═"
#define VV "║"
#define LM "╠"
#define RM "╣"
#define TM "╦"
#define BM "╩"

// ── Process ───────────────────────────────────────────────────────────────────
struct Process {
    int pid;
    int arrival;
    int burst;
    int priority;       // lower = higher priority
    int remaining;      // for preemptive
    int start = -1;
    int finish = 0;
    int waiting = 0;
    int turnaround = 0;
    int responseTime = -1;
};

// ── Gantt Block ───────────────────────────────────────────────────────────────
struct GanttBlock {
    int pid;   // -1 = idle
    int start;
    int end;
};

// ── Helpers ───────────────────────────────────────────────────────────────────
string repeat(const string& s, int n) {
    string r; for (int i = 0; i < n; i++) r += s; return r;
}

void centerPrint(const string& text, int width, const string& color = "") {
    int pad = (width - (int)text.size()) / 2;
    cout << string(max(0,pad), ' ') << color << text << RST;
}

string pidColor(int pid) {
    static const char* colors[] = {
        FG_GRN, FG_YLW, FG_BLU, FG_MAG, FG_CYN, FG_RED,
        "\033[92m", "\033[93m", "\033[94m", "\033[95m"
    };
    if (pid < 0) return DIM;
    return colors[pid % 10];
}

string bgPidColor(int pid) {
    static const char* colors[] = {
        BG_GRN, BG_YLW, BG_BLU, BG_MAG, BG_CYN, BG_RED,
        "\033[102m", "\033[103m", "\033[104m", "\033[105m"
    };
    if (pid < 0) return "\033[100m";
    return colors[pid % 10];
}

void printHeader() {
    cout << CLEAR;
    cout << FG_CYN << BOLD;
    cout << "  ╔══════════════════════════════════════════════════════════╗\n";
    cout << "  ║   ██████╗██████╗ ██╗   ██╗    ███████╗ ██████╗██╗  ██╗  ║\n";
    cout << "  ║  ██╔════╝██╔══██╗██║   ██║    ██╔════╝██╔════╝██║  ██║  ║\n";
    cout << "  ║  ██║     ██████╔╝██║   ██║    ███████╗██║     ███████║  ║\n";
    cout << "  ║  ██║     ██╔═══╝ ██║   ██║    ╚════██║██║     ██╔══██║  ║\n";
    cout << "  ║  ╚██████╗██║     ╚██████╔╝    ███████║╚██████╗██║  ██║  ║\n";
    cout << "  ║   ╚═════╝╚═╝      ╚═════╝     ╚══════╝ ╚═════╝╚═╝  ╚═╝  ║\n";
    cout << "  ║         CPU Scheduling Algorithms Simulator              ║\n";
    cout << "  ╚══════════════════════════════════════════════════════════╝\n";
    cout << RST << "\n";
}

void printDivider(int width = 62) {
    cout << FG_CYN << DIM << "  " << repeat("─", width) << RST << "\n";
}

void printSectionTitle(const string& title) {
    cout << "\n  " << BOLD << FG_CYN << "┌─ " << FG_YLW << title << FG_CYN << " " << repeat("─", max(0, 55 - (int)title.size())) << "┐" << RST << "\n";
}

// ── Input Processes ───────────────────────────────────────────────────────────
vector<Process> inputProcesses(bool needPriority = false) {
    int n;
    cout << "\n  " << BOLD << FG_CYN << "  Number of processes: " << RST << FG_WHT;
    cin >> n;
    cout << RST;
    n = max(1, min(n, 10));

    vector<Process> procs(n);
    printSectionTitle("PROCESS INPUT");
    cout << "  " << FG_CYN << VV << RST << "\n";
    if (needPriority)
        cout << "  " << FG_CYN << VV << RST << "  " << BOLD << FG_YLW
             << setw(5) << "PID" << setw(12) << "Arrival" << setw(10) << "Burst" << setw(12) << "Priority"
             << RST << "\n";
    else
        cout << "  " << FG_CYN << VV << RST << "  " << BOLD << FG_YLW
             << setw(5) << "PID" << setw(12) << "Arrival" << setw(10) << "Burst"
             << RST << "\n";
    cout << "  " << FG_CYN << VV << RST << "\n";

    for (int i = 0; i < n; i++) {
        procs[i].pid = i + 1;
        cout << "  " << FG_CYN << VV << RST << "  " << pidColor(i) << BOLD << "  P" << procs[i].pid << RST << "  ";
        cout << FG_WHT << "Arrival: " << RST;
        cin >> procs[i].arrival;
        cout << "        " << FG_WHT << "Burst:   " << RST;
        cin >> procs[i].burst;
        procs[i].burst = max(1, procs[i].burst);
        procs[i].remaining = procs[i].burst;
        if (needPriority) {
            cout << "        " << FG_WHT << "Priority (lower=higher): " << RST;
            cin >> procs[i].priority;
        } else {
            procs[i].priority = i;
        }
    }
    return procs;
}

// ── Gantt Chart ───────────────────────────────────────────────────────────────
void printGanttChart(const vector<GanttBlock>& gantt) {
    if (gantt.empty()) return;
    printSectionTitle("GANTT CHART");

    // Limit display width
    int totalTime = gantt.back().end;
    int maxDisplay = 55;

    // Top border
    cout << "  " << FG_CYN << VV << RST << "  ";
    for (auto& g : gantt) {
        int dur = g.end - g.start;
        int w = max(3, min(dur * 2, 8));
        cout << bgPidColor(g.pid) << FG_BLK << BOLD;
        string label = g.pid < 0 ? "IDLE" : "P" + to_string(g.pid);
        int pad = (w - (int)label.size()) / 2;
        cout << string(max(0,pad), ' ') << label << string(max(0, w-(int)label.size()-pad), ' ');
        cout << RST;
    }
    cout << "\n";

    // Time markers
    cout << "  " << FG_CYN << VV << RST << "  ";
    int pos = 0;
    for (auto& g : gantt) {
        int dur = g.end - g.start;
        int w = max(3, min(dur * 2, 8));
        string t = to_string(g.start);
        cout << FG_CYN << DIM << t << RST;
        cout << string(max(0, w - (int)t.size()), ' ');
        pos += w;
    }
    // last time
    cout << FG_CYN << DIM << to_string(gantt.back().end) << RST << "\n";
    cout << "  " << FG_CYN << VV << RST << "\n";
    (void)totalTime; (void)maxDisplay;
}

// ── Results Table ─────────────────────────────────────────────────────────────
void printResults(vector<Process>& procs) {
    printSectionTitle("RESULTS TABLE");

    cout << "  " << FG_CYN << VV << RST << "  "
         << BOLD << FG_YLW
         << setw(5)  << "PID"
         << setw(9)  << "Arrival"
         << setw(7)  << "Burst"
         << setw(8)  << "Finish"
         << setw(8)  << "TAT"
         << setw(9)  << "Wait"
         << setw(10) << "Response"
         << RST << "\n";
    printDivider();

    double sumTAT = 0, sumWait = 0, sumResp = 0;
    for (auto& p : procs) {
        cout << "  " << FG_CYN << VV << RST << "  "
             << pidColor(p.pid-1) << BOLD << setw(4) << ("P" + to_string(p.pid)) << RST
             << FG_WHT
             << setw(9)  << p.arrival
             << setw(7)  << p.burst
             << setw(8)  << p.finish
             << FG_GRN   << setw(8)  << p.turnaround
             << FG_YLW   << setw(9)  << p.waiting
             << FG_MAG   << setw(10) << (p.responseTime >= 0 ? p.responseTime : 0)
             << RST << "\n";
        sumTAT  += p.turnaround;
        sumWait += p.waiting;
        sumResp += max(0, p.responseTime);
    }

    printDivider();
    int n = procs.size();
    cout << "  " << FG_CYN << VV << RST << "  "
         << BOLD << FG_CYN
         << "  Avg TAT:  " << FG_GRN << fixed << setprecision(2) << sumTAT/n
         << FG_CYN << "   Avg Wait: " << FG_YLW << sumWait/n
         << FG_CYN << "   Avg Response: " << FG_MAG << sumResp/n
         << RST << "\n\n";

    // CPU Utilization
    // (calculate from gantt via start/end of processes)
    int totalBurst = 0;
    for (auto& p : procs) totalBurst += p.burst;
    int totalTime = 0;
    for (auto& p : procs) totalTime = max(totalTime, p.finish);
    double util = totalTime > 0 ? 100.0 * totalBurst / totalTime : 100.0;
    cout << "  " << FG_CYN << VV << RST << "  "
         << BOLD << FG_CYN << "  CPU Utilization: " << FG_WHT;

    // Bar
    int barW = 30;
    int fill = (int)(util / 100.0 * barW);
    cout << "[";
    for (int i = 0; i < barW; i++) {
        if (i < fill) cout << BG_GRN << FG_BLK << "█" << RST;
        else cout << DIM << "░" << RST;
    }
    cout << "] " << BOLD << FG_GRN << fixed << setprecision(1) << util << "%" << RST << "\n\n";
}

// ── Compute stats ─────────────────────────────────────────────────────────────
void computeStats(vector<Process>& procs) {
    for (auto& p : procs) {
        p.turnaround = p.finish - p.arrival;
        p.waiting    = p.turnaround - p.burst;
    }
}

// ═══════════════════════════════════════════════════════════════════════════════
// ALGORITHMS
// ═══════════════════════════════════════════════════════════════════════════════

// ── 1. FCFS ────────────────────────────────────────────────────────────────────
vector<GanttBlock> fcfs(vector<Process>& procs) {
    vector<GanttBlock> gantt;
    sort(procs.begin(), procs.end(), [](const Process& a, const Process& b){
        return a.arrival < b.arrival || (a.arrival == b.arrival && a.pid < b.pid);
    });
    int time = 0;
    for (auto& p : procs) {
        if (time < p.arrival) {
            gantt.push_back({-1, time, p.arrival});
            time = p.arrival;
        }
        p.start = time;
        p.responseTime = time - p.arrival;
        time += p.burst;
        p.finish = time;
        gantt.push_back({p.pid, p.start, p.finish});
    }
    computeStats(procs);
    return gantt;
}

// ── 2. SJF Non-Preemptive ──────────────────────────────────────────────────────
vector<GanttBlock> sjf(vector<Process>& procs) {
    vector<GanttBlock> gantt;
    int n = procs.size(), done = 0, time = 0;
    vector<bool> completed(n, false);

    while (done < n) {
        // Find shortest available job
        int idx = -1;
        for (int i = 0; i < n; i++) {
            if (!completed[i] && procs[i].arrival <= time) {
                if (idx == -1 || procs[i].burst < procs[idx].burst ||
                    (procs[i].burst == procs[idx].burst && procs[i].arrival < procs[idx].arrival))
                    idx = i;
            }
        }
        if (idx == -1) {
            // find next arrival
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!completed[i]) next = min(next, procs[i].arrival);
            gantt.push_back({-1, time, next});
            time = next;
            continue;
        }
        auto& p = procs[idx];
        p.start = time;
        p.responseTime = time - p.arrival;
        time += p.burst;
        p.finish = time;
        gantt.push_back({p.pid, p.start, p.finish});
        completed[idx] = true;
        done++;
    }
    computeStats(procs);
    return gantt;
}

// ── 3. SRTF (Preemptive SJF) ───────────────────────────────────────────────────
vector<GanttBlock> srtf(vector<Process>& procs) {
    vector<GanttBlock> gantt;
    int n = procs.size(), done = 0, time = 0;
    for (auto& p : procs) p.remaining = p.burst;

    int prev = -1;
    int blockStart = 0;

    // Find end time
    int totalTime = 0;
    for (auto& p : procs) totalTime = max(totalTime, p.arrival + p.burst);
    totalTime += 1;

    while (done < n) {
        // pick process with shortest remaining time that has arrived
        int idx = -1;
        for (int i = 0; i < n; i++) {
            if (procs[i].remaining > 0 && procs[i].arrival <= time) {
                if (idx == -1 || procs[i].remaining < procs[idx].remaining ||
                    (procs[i].remaining == procs[idx].remaining && procs[i].arrival < procs[idx].arrival))
                    idx = i;
            }
        }
        if (idx == -1) {
            if (prev != -1) {
                gantt.push_back({procs[prev].pid, blockStart, time});
                prev = -1;
            }
            // idle
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (procs[i].remaining > 0) next = min(next, procs[i].arrival);
            if (next == INT_MAX) break;
            gantt.push_back({-1, time, next});
            blockStart = next;
            time = next;
            continue;
        }
        if (procs[idx].responseTime == -1)
            procs[idx].responseTime = time - procs[idx].arrival;

        if (idx != prev) {
            if (prev != -1)
                gantt.push_back({procs[prev].pid, blockStart, time});
            else if (prev == -2)
                {} // idle already pushed
            blockStart = time;
            prev = idx;
        }
        procs[idx].remaining--;
        time++;
        if (procs[idx].remaining == 0) {
            procs[idx].finish = time;
            done++;
            gantt.push_back({procs[idx].pid, blockStart, time});
            prev = -1;
            blockStart = time;
        }
    }
    computeStats(procs);
    return gantt;
}

// ── 4. Round Robin ─────────────────────────────────────────────────────────────
vector<GanttBlock> roundRobin(vector<Process>& procs, int quantum) {
    vector<GanttBlock> gantt;
    int n = procs.size(), done = 0, time = 0;
    for (auto& p : procs) p.remaining = p.burst;

    // Sort by arrival
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int a, int b){ return procs[a].arrival < procs[b].arrival; });

    queue<int> rq;
    vector<bool> inQueue(n, false);
    int nextArrIdx = 0;

    // enqueue first wave
    while (nextArrIdx < n && procs[order[nextArrIdx]].arrival <= time) {
        rq.push(order[nextArrIdx]);
        inQueue[order[nextArrIdx]] = true;
        nextArrIdx++;
    }

    while (done < n) {
        if (rq.empty()) {
            // idle
            int nextT = INT_MAX;
            for (int i = 0; i < n; i++)
                if (procs[i].remaining > 0) nextT = min(nextT, procs[i].arrival);
            gantt.push_back({-1, time, nextT});
            time = nextT;
            while (nextArrIdx < n && procs[order[nextArrIdx]].arrival <= time) {
                rq.push(order[nextArrIdx]);
                inQueue[order[nextArrIdx]] = true;
                nextArrIdx++;
            }
            continue;
        }

        int idx = rq.front(); rq.pop();
        inQueue[idx] = false;
        auto& p = procs[idx];

        if (p.responseTime == -1)
            p.responseTime = time - p.arrival;

        int execTime = min(quantum, p.remaining);
        gantt.push_back({p.pid, time, time + execTime});
        time += execTime;
        p.remaining -= execTime;

        // Enqueue newly arrived processes
        while (nextArrIdx < n && procs[order[nextArrIdx]].arrival <= time) {
            rq.push(order[nextArrIdx]);
            inQueue[order[nextArrIdx]] = true;
            nextArrIdx++;
        }

        if (p.remaining == 0) {
            p.finish = time;
            done++;
        } else {
            rq.push(idx);
        }
    }
    computeStats(procs);
    return gantt;
}

// ── 5. Priority Non-Preemptive ─────────────────────────────────────────────────
vector<GanttBlock> priorityNP(vector<Process>& procs) {
    vector<GanttBlock> gantt;
    int n = procs.size(), done = 0, time = 0;
    vector<bool> completed(n, false);

    while (done < n) {
        int idx = -1;
        for (int i = 0; i < n; i++) {
            if (!completed[i] && procs[i].arrival <= time) {
                if (idx == -1 || procs[i].priority < procs[idx].priority ||
                    (procs[i].priority == procs[idx].priority && procs[i].arrival < procs[idx].arrival))
                    idx = i;
            }
        }
        if (idx == -1) {
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!completed[i]) next = min(next, procs[i].arrival);
            gantt.push_back({-1, time, next});
            time = next;
            continue;
        }
        auto& p = procs[idx];
        p.start = time;
        p.responseTime = time - p.arrival;
        time += p.burst;
        p.finish = time;
        gantt.push_back({p.pid, p.start, p.finish});
        completed[idx] = true;
        done++;
    }
    computeStats(procs);
    return gantt;
}

// ── 6. Priority Preemptive ─────────────────────────────────────────────────────
vector<GanttBlock> priorityP(vector<Process>& procs) {
    vector<GanttBlock> gantt;
    int n = procs.size(), done = 0, time = 0;
    for (auto& p : procs) p.remaining = p.burst;

    int prev = -1, blockStart = 0;

    while (done < n) {
        int idx = -1;
        for (int i = 0; i < n; i++) {
            if (procs[i].remaining > 0 && procs[i].arrival <= time) {
                if (idx == -1 || procs[i].priority < procs[idx].priority ||
                    (procs[i].priority == procs[idx].priority && procs[i].arrival < procs[idx].arrival))
                    idx = i;
            }
        }
        if (idx == -1) {
            if (prev != -1) { gantt.push_back({procs[prev].pid, blockStart, time}); prev = -1; }
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (procs[i].remaining > 0) next = min(next, procs[i].arrival);
            if (next == INT_MAX) break;
            gantt.push_back({-1, time, next});
            blockStart = next; time = next;
            continue;
        }
        if (procs[idx].responseTime == -1)
            procs[idx].responseTime = time - procs[idx].arrival;
        if (idx != prev) {
            if (prev != -1) gantt.push_back({procs[prev].pid, blockStart, time});
            blockStart = time; prev = idx;
        }
        procs[idx].remaining--;
        time++;
        if (procs[idx].remaining == 0) {
            procs[idx].finish = time;
            done++;
            gantt.push_back({procs[idx].pid, blockStart, time});
            prev = -1; blockStart = time;
        }
    }
    computeStats(procs);
    return gantt;
}

// ── 7. HRRN ────────────────────────────────────────────────────────────────────
vector<GanttBlock> hrrn(vector<Process>& procs) {
    vector<GanttBlock> gantt;
    int n = procs.size(), done = 0, time = 0;
    vector<bool> completed(n, false);

    while (done < n) {
        int idx = -1;
        double bestRatio = -1;
        for (int i = 0; i < n; i++) {
            if (!completed[i] && procs[i].arrival <= time) {
                double wait = time - procs[i].arrival;
                double ratio = (wait + procs[i].burst) / (double)procs[i].burst;
                if (ratio > bestRatio) { bestRatio = ratio; idx = i; }
            }
        }
        if (idx == -1) {
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!completed[i]) next = min(next, procs[i].arrival);
            gantt.push_back({-1, time, next});
            time = next;
            continue;
        }
        auto& p = procs[idx];
        p.start = time;
        p.responseTime = time - p.arrival;
        time += p.burst;
        p.finish = time;
        gantt.push_back({p.pid, p.start, p.finish});
        completed[idx] = true;
        done++;
    }
    computeStats(procs);
    return gantt;
}

// ── 8. LRTF (Preemptive LJF) ───────────────────────────────────────────────────
vector<GanttBlock> lrtf(vector<Process>& procs) {
    vector<GanttBlock> gantt;
    int n = procs.size(), done = 0, time = 0;
    for (auto& p : procs) p.remaining = p.burst;
    int prev = -1, blockStart = 0;

    while (done < n) {
        int idx = -1;
        for (int i = 0; i < n; i++) {
            if (procs[i].remaining > 0 && procs[i].arrival <= time) {
                if (idx == -1 || procs[i].remaining > procs[idx].remaining)
                    idx = i;
            }
        }
        if (idx == -1) {
            if (prev != -1) { gantt.push_back({procs[prev].pid, blockStart, time}); prev = -1; }
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (procs[i].remaining > 0) next = min(next, procs[i].arrival);
            if (next == INT_MAX) break;
            gantt.push_back({-1, time, next});
            blockStart = next; time = next;
            continue;
        }
        if (procs[idx].responseTime == -1)
            procs[idx].responseTime = time - procs[idx].arrival;
        if (idx != prev) {
            if (prev != -1) gantt.push_back({procs[prev].pid, blockStart, time});
            blockStart = time; prev = idx;
        }
        procs[idx].remaining--;
        time++;
        if (procs[idx].remaining == 0) {
            procs[idx].finish = time;
            done++;
            gantt.push_back({procs[idx].pid, blockStart, time});
            prev = -1; blockStart = time;
        }
    }
    computeStats(procs);
    return gantt;
}

// ── Menu ───────────────────────────────────────────────────────────────────────
void printMenu() {
    printHeader();
    cout << FG_CYN << "  ╔══════════════════════════════════╗\n";
    cout << "  ║" << BOLD << FG_YLW << "     SELECT ALGORITHM           " << FG_CYN << "║\n";
    cout << "  ╠══════════════════════════════════╣\n";

    auto item = [](const string& num, const string& name, const string& tag) {
        cout << "  " << FG_CYN << "║ " << BOLD << FG_GRN << " [" << num << "] "
             << FG_WHT << name << " "
             << DIM << FG_CYN << tag
             << string(max(0, 27 - (int)name.size() - (int)tag.size()), ' ')
             << RST << FG_CYN << "║\n";
    };

    item("1", "FCFS",              "(Non-Preemptive)");
    item("2", "SJF",               "(Non-Preemptive)");
    item("3", "SRTF",              "(Preemptive SJF) ");
    item("4", "Round Robin",       "(Preemptive)     ");
    item("5", "Priority",          "(Non-Preemptive)");
    item("6", "Priority",          "(Preemptive)     ");
    item("7", "HRRN",              "(Non-Preemptive)");
    item("8", "LRTF",              "(Preemptive LJF) ");
    item("9", "Compare All",       "                 ");
    cout << "  ╠══════════════════════════════════╣\n";
    item("0", "Exit",              "                 ");
    cout << "  ╚══════════════════════════════════╝\n";
    cout << RST;
    cout << "\n  " << BOLD << FG_CYN << "  Choose: " << RST << FG_WHT;
}

void runAlgo(int choice) {
    bool needPriority = (choice == 5 || choice == 6);
    vector<Process> procs = inputProcesses(needPriority);

    int quantum = 2;
    if (choice == 4) {
        cout << "\n  " << BOLD << FG_CYN << "  Time Quantum: " << RST << FG_WHT;
        cin >> quantum;
        cout << RST;
        quantum = max(1, quantum);
    }

    vector<GanttBlock> gantt;
    string algoName;

    auto deepCopy = [&]() { return procs; };

    switch(choice) {
        case 1: gantt = fcfs(procs);           algoName = "First Come First Serve (FCFS)"; break;
        case 2: gantt = sjf(procs);            algoName = "Shortest Job First (SJF)"; break;
        case 3: gantt = srtf(procs);           algoName = "Shortest Remaining Time First (SRTF)"; break;
        case 4: gantt = roundRobin(procs, quantum); algoName = "Round Robin (Q=" + to_string(quantum) + ")"; break;
        case 5: gantt = priorityNP(procs);     algoName = "Priority Scheduling (Non-Preemptive)"; break;
        case 6: gantt = priorityP(procs);      algoName = "Priority Scheduling (Preemptive)"; break;
        case 7: gantt = hrrn(procs);           algoName = "Highest Response Ratio Next (HRRN)"; break;
        case 8: gantt = lrtf(procs);           algoName = "Longest Remaining Time First (LRTF)"; break;
    }

    cout << CLEAR;
    printHeader();
    cout << "\n  " << BOLD << BG_BLU << FG_WHT << "  ▶ " << algoName << "  " << RST << "\n";

    printGanttChart(gantt);
    printResults(procs);
}

void compareAll() {
    cout << "\n  " << BOLD << FG_CYN << "  Comparison Mode - Enter processes (no priority)\n" << RST;
    vector<Process> original = inputProcesses(false);
    int quantum = 2;
    cout << "\n  " << BOLD << FG_CYN << "  Time Quantum for RR: " << RST << FG_WHT;
    cin >> quantum;
    cout << RST;

    cout << CLEAR;
    printHeader();
    cout << "\n  " << BOLD << BG_BLU << FG_WHT << "  ▶ COMPARISON: All Algorithms  " << RST << "\n\n";

    struct AlgoResult { string name; double avgTAT, avgWait, avgResp; double util; };
    vector<AlgoResult> results;

    auto runAndCollect = [&](int choice, const string& name) {
        vector<Process> procs = original;
        for (auto& p : procs) { p.remaining = p.burst; p.start = -1; p.finish = 0; p.waiting = 0; p.turnaround = 0; p.responseTime = -1; }
        vector<GanttBlock> gantt;
        switch(choice) {
            case 1: gantt = fcfs(procs); break;
            case 2: gantt = sjf(procs); break;
            case 3: gantt = srtf(procs); break;
            case 4: gantt = roundRobin(procs, quantum); break;
            case 7: gantt = hrrn(procs); break;
        }
        double sumTAT=0, sumWait=0, sumResp=0;
        int totalBurst=0, totalTime=0;
        for (auto& p : procs) { sumTAT += p.turnaround; sumWait += p.waiting; sumResp += max(0,p.responseTime); totalBurst += p.burst; totalTime = max(totalTime, p.finish); }
        int n = procs.size();
        double util = totalTime>0 ? 100.0*totalBurst/totalTime : 100.0;
        results.push_back({name, sumTAT/n, sumWait/n, sumResp/n, util});
    };

    runAndCollect(1, "FCFS      ");
    runAndCollect(2, "SJF       ");
    runAndCollect(3, "SRTF      ");
    runAndCollect(4, "Round Robin");
    runAndCollect(7, "HRRN      ");

    // Print comparison table
    printSectionTitle("COMPARISON TABLE");
    cout << "  " << FG_CYN << VV << RST << "  "
         << BOLD << FG_YLW
         << setw(13) << "Algorithm"
         << setw(10) << "Avg TAT"
         << setw(11) << "Avg Wait"
         << setw(13) << "Avg Resp"
         << setw(10) << "CPU Util"
         << RST << "\n";
    printDivider();

    // Find best in each column
    double minTAT=1e9, minWait=1e9, minResp=1e9, maxUtil=0;
    for (auto& r : results) { minTAT=min(minTAT,r.avgTAT); minWait=min(minWait,r.avgWait); minResp=min(minResp,r.avgResp); maxUtil=max(maxUtil,r.util); }

    for (auto& r : results) {
        cout << "  " << FG_CYN << VV << RST << "  "
             << BOLD << FG_CYN << setw(12) << r.name << RST
             << (r.avgTAT==minTAT  ? BOLD+string(FG_GRN) : string(FG_WHT)) << setw(10) << fixed << setprecision(2) << r.avgTAT  << RST
             << (r.avgWait==minWait ? BOLD+string(FG_GRN) : string(FG_WHT)) << setw(11) << r.avgWait << RST
             << (r.avgResp==minResp ? BOLD+string(FG_GRN) : string(FG_WHT)) << setw(13) << r.avgResp << RST
             << (r.util==maxUtil    ? BOLD+string(FG_GRN) : string(FG_WHT)) << setw(9)  << r.util << "%" << RST << "\n";
    }
    printDivider();
    cout << "  " << DIM << FG_GRN << "  ★ Green = Best in category\n" << RST;
}

// ── Main ───────────────────────────────────────────────────────────────────────
int main() {
    while (true) {
        printMenu();
        int choice; cin >> choice;
        cout << RST;
        if (choice == 0) {
            cout << CLEAR;
            cout << "\n\n  " << BOLD << FG_CYN << "  Goodbye! ✓\n\n" << RST;
            break;
        }
        if (choice == 9) {
            compareAll();
        } else if (choice >= 1 && choice <= 8) {
            runAlgo(choice);
        } else {
            cout << FG_RED << "  Invalid option.\n" << RST;
        }
        cout << "\n  " << DIM << FG_CYN << "  Press ENTER to return to menu..." << RST;
        cin.ignore(); cin.get();
    }
    return 0;
}
