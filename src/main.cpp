#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <new>
#include <string>
#include "structures.h"
using namespace std;

// ---- heap memory tracker ----
static size_t curB = 0, peakB = 0;
void* operator new(size_t n) {
    size_t* p = (size_t*)malloc(n + 16);
    if (!p) throw bad_alloc();
    *p = n; curB += n; if (curB > peakB) peakB = curB;
    return (char*)p + 16;
}
void* operator new[](size_t n) { return operator new(n); }
void operator delete(void* q) noexcept {
    if (!q) return;
    size_t* p = (size_t*)((char*)q - 16); curB -= *p; free(p);
}
void operator delete[](void* q) noexcept { operator delete(q); }
void operator delete(void* q, size_t) noexcept { operator delete(q); }
void operator delete[](void* q, size_t) noexcept { operator delete(q); }

const char* NAMES[3] = {"Array", "BST", "MaxHeap"};
Store* make(int t) {
    if (t == 0) return new ArrayStore;
    if (t == 1) return new BSTStore;
    return new HeapStore;
}
double ms(chrono::steady_clock::time_point s) {
    return chrono::duration<double, milli>(chrono::steady_clock::now() - s).count();
}

bool readCsv(const string& path, Vec<Meter>& v) {
    ifstream f(path);
    if (!f) return false;
    string line; getline(f, line);                   // header
    v.n = 0;
    while (getline(f, line)) {
        Meter m;
        if (sscanf(line.c_str(), "%d,%d,%lf,%lld", &m.id, &m.zone, &m.kwh, &m.ts) == 4 && m.id == v.n)
            v.push(m);
    }
    return v.n > 0;
}

// Fair load-shedding: among the 50 highest consumers, choose the one whose
// zone has been shed the fewest times (ties: the bigger consumer).
Meter schedule(Store& s, int* shed) {
    Meter t[50];
    int c = s.topK(50, t), best = 0;
    for (int i = 1; i < c; i++) if (shed[t[i].zone] < shed[t[best].zone]) best = i;
    shed[t[best].zone]++;
    return t[best];
}

// 50% billing update, 20% insert, 20% top-10, 10% schedule. Same seed for all.
double workload(Store& s, int n, int ops) {
    srand(42 + 1);
    int shed[10] = {0};
    double check = 0; Meter t[10];
    unsigned x = 12345;
    auto rnd = [&]() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; };
    for (int i = 0; i < ops; i++) {
        unsigned r = rnd() % 10;
        if (r < 5) { int id = rnd() % n; s.update(id, (rnd() % 500) / 10.0); }
        else if (r < 7) { Meter m{n, (int)(rnd() % 10), (rnd() % 20000) / 10.0, 1798000000LL + i}; s.insert(m); n++; }
        else if (r < 9) { int c = s.topK(10, t); for (int j = 0; j < c; j++) check += t[j].id; }
        else check += schedule(s, shed).id;
    }
    return check;
}

void bench(Vec<Meter>& data) {
    ofstream out("benchmarks/results.csv");
    out << "n,structure,build_ms,update_ms,topk_ms,mixed_ms,memory_mb\n";
    int sizes[] = {10000, 25000, 50000, 100000, data.n};
    int last = 0;
    for (int n : sizes) {
        if (n > data.n || n <= last) continue;
        last = n;
        double first = 0;
        for (int t = 0; t < 3; t++) {
            size_t base = curB; peakB = curB;
            srand(7);
            auto s0 = chrono::steady_clock::now();
            Store* s = make(t);
            for (int i = 0; i < n; i++) s->load(data[i]);
            s->finishLoad();
            double build = ms(s0);

            s0 = chrono::steady_clock::now();
            for (int i = 0; i < 10000; i++) s->update((int)((i * 7919LL) % n), 1.5);
            double upd = ms(s0);

            Meter top[10]; double sink = 0;
            s0 = chrono::steady_clock::now();
            for (int i = 0; i < 1000; i++) { s->topK(10, top); sink += top[0].id; }
            double tk = ms(s0);

            s0 = chrono::steady_clock::now();
            double check = workload(*s, n, 10000);
            double mix = ms(s0);
            double mb = (peakB - base) / 1048576.0;
            delete s;

            if (t == 0) first = check;
            out << n << ',' << NAMES[t] << ',' << build << ',' << upd << ',' << tk << ',' << mix << ',' << mb << '\n';
            printf("n=%-7d %-8s build %8.2f | 10k upd %8.2f | 1k top10 %8.2f | mixed %9.2f ms | %6.2f MB | %s\n",
                   n, NAMES[t], build, upd, tk, mix, mb,
                   (check == first && sink > 0) ? "results match" : "MISMATCH");
            fflush(stdout);
        }
    }
    cout << "Saved benchmarks/results.csv\n";
}

void show(const Meter& m) {
    printf("  meter %d | zone %d | %.1f kWh | bill Rs %.0f (demo rate 50/unit)\n", m.id, m.zone, m.kwh, m.kwh * 50);
}

int main(int argc, char** argv) {
    string path = argc > 1 ? argv[1] : "data/meters_100000.csv";
    Vec<Meter> data;
    if (!readCsv(path, data)) { cout << "Cannot load " << path << " (run data_scripts/generate.py)\n"; return 1; }
    if (argc > 2 && string(argv[2]) == "--bench") { bench(data); return 0; }

    Store* s[3]; int shed[3][10] = {{0}};
    for (int t = 0; t < 3; t++) { s[t] = make(t); for (int i = 0; i < data.n; i++) s[t]->load(data[i]); s[t]->finishLoad(); }
    int count = data.n, cur = 2;
    cout << "Loaded " << count << " meters\n";
    while (true) {
        cout << "\n[" << NAMES[cur] << "] 1.Top-K 2.Find 3.Add units 4.New meter 5.Load-shed 6.Switch 7.Benchmark 0.Exit > ";
        int c; if (!(cin >> c) || c == 0) break;
        if (c == 1) {
            int k; cout << "K (1-100): "; if (!(cin >> k)) break;
            if (k < 1 || k > 100) continue;
            Meter t[100]; auto s0 = chrono::steady_clock::now();
            int got = s[cur]->topK(k, t); double el = ms(s0);
            for (int i = 0; i < got; i++) show(t[i]);
            cout << "Query time: " << el << " ms\n";
        } else if (c == 2 || c == 3) {
            int id; cout << "Meter id: "; if (!(cin >> id)) break;
            if (id < 0 || id >= count) { cout << "No such meter\n"; continue; }
            if (c == 3) {
                double u; cout << "Units to add: "; if (!(cin >> u)) break;
                for (auto p : s) p->update(id, u);
            }
            show(s[cur]->get(id));
        } else if (c == 4) {
            int z; double u; cout << "Zone (0-9) and units: "; if (!(cin >> z >> u)) break;
            if (z < 0 || z > 9) { cout << "Bad zone\n"; continue; }
            Meter m{count++, z, u, 1798000000LL};
            for (auto p : s) p->insert(m);
            show(m);
        } else if (c == 5) {
            Meter m = schedule(*s[cur], shed[cur]);
            cout << "Shed next: zone " << m.zone << "\n"; show(m);
        } else if (c == 6) cur = (cur + 1) % 3;
        else if (c == 7) bench(data);
    }
    for (auto p : s) delete p;
}
