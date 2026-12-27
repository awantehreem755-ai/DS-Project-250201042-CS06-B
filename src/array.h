#pragma once
#include "common.h"

// 1) Unsorted array: index == meter id
struct ArrayStore : Store {
    Vec<Meter> a;
    void insert(const Meter& m) override { a.push(m); }
    void update(int id, double extra) override { a[id].kwh += extra; }
    Meter get(int id) override { return a[id]; }
    int topK(int k, Meter* out) override {          // O(n*k)
        int c = 0;
        for (int i = 0; i < a.n; i++) {
            if (c == k && !greaterM(a[i], out[k - 1])) continue;
            int j = c < k ? c++ : k - 1;
            while (j > 0 && greaterM(a[i], out[j - 1])) { out[j] = out[j - 1]; j--; }
            out[j] = a[i];
        }
        return c;
    }
};

