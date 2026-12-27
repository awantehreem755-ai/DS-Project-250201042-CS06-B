#pragma once
#include "common.h"

// 3) Binary max-heap with a position index for O(log n) updates
struct HeapStore : Store {
    Vec<Meter> h;
    Vec<int> pos;                                    // id -> heap index
    void swapAt(int i, int j) {
        std::swap(h[i], h[j]); pos[h[i].id] = i; pos[h[j].id] = j;
    }
    void up(int i) {
        while (i > 0 && greaterM(h[i], h[(i - 1) / 2])) { swapAt(i, (i - 1) / 2); i = (i - 1) / 2; }
    }
    void down(int i) {                               // heapify
        while (true) {
            int b = i, l = 2 * i + 1, r = l + 1;
            if (l < h.n && greaterM(h[l], h[b])) b = l;
            if (r < h.n && greaterM(h[r], h[b])) b = r;
            if (b == i) return;
            swapAt(i, b); i = b;
        }
    }
    void load(const Meter& m) override { pos.push(h.n); h.push(m); }
    void finishLoad() override { for (int i = h.n / 2 - 1; i >= 0; i--) down(i); }  // O(n)
    void insert(const Meter& m) override { load(m); up(h.n - 1); }
    void update(int id, double extra) override {
        int i = pos[id]; h[i].kwh += extra; up(i); down(pos[id]);
    }
    Meter get(int id) override { return h[pos[id]]; }
    // Walk down from the root, keeping a small list of candidates. O(k^2), heap unchanged.
    int topK(int k, Meter* out) override {
        Vec<int> cand;
        if (h.n) cand.push(0);
        int c = 0;
        while (c < k && cand.n) {
            int best = 0;
            for (int i = 1; i < cand.n; i++) if (greaterM(h[cand[i]], h[cand[best]])) best = i;
            int x = cand[best];
            cand[best] = cand[--cand.n];
            out[c++] = h[x];
            if (2 * x + 1 < h.n) cand.push(2 * x + 1);
            if (2 * x + 2 < h.n) cand.push(2 * x + 2);
        }
        return c;
    }
};
