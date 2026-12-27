#pragma once
#include <cstdlib>
#include <utility>

struct Meter { int id; int zone; double kwh; long long ts; };

// Higher consumption wins; equal values are broken by id, so all structures agree.
inline bool greaterM(const Meter& a, const Meter& b) {
    return a.kwh != b.kwh ? a.kwh > b.kwh : a.id > b.id;
}

// Our own dynamic array (no std::vector in the data structures).
template <class T> struct Vec {
    T* d = nullptr; int n = 0, cap = 0;
    Vec() = default;
    Vec(const Vec&) = delete;
    Vec& operator=(const Vec&) = delete;
    ~Vec() { delete[] d; }
    void push(const T& v) {
        if (n == cap) {
            cap = cap ? cap * 2 : 16;
            T* t = new T[cap];
            for (int i = 0; i < n; i++) t[i] = d[i];
            delete[] d; d = t;
        }
        d[n++] = v;
    }
    T& operator[](int i) { return d[i]; }
};

// Common interface. Meter ids are dense: 0,1,2,... in insertion order.
struct Store {
    virtual ~Store() {}
    virtual void insert(const Meter& m) = 0;
    virtual void load(const Meter& m) { insert(m); }
    virtual void finishLoad() {}
    virtual void update(int id, double extra) = 0;   // billing: add units
    virtual Meter get(int id) = 0;
    virtual int topK(int k, Meter* out) = 0;         // returns count written
};

