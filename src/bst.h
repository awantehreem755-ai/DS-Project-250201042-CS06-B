#pragma once
#include "common.h"

// 2) BST balanced as a treap (random priority + rotations), keyed by (kwh, id)
struct BSTStore : Store {
    struct Node { Meter m; int pri; Node *l = nullptr, *r = nullptr; };
    Node* root = nullptr;
    Vec<Node*> where;                                // id -> node
    ~BSTStore() override { for (int i = 0; i < where.n; i++) delete where[i]; }
    static Node* rotR(Node* t) { Node* x = t->l; t->l = x->r; x->r = t; return x; }
    static Node* rotL(Node* t) { Node* x = t->r; t->r = x->l; x->l = t; return x; }
    static Node* add(Node* t, Node* x) {
        if (!t) return x;
        if (greaterM(x->m, t->m)) { t->r = add(t->r, x); if (t->r->pri > t->pri) t = rotL(t); }
        else                      { t->l = add(t->l, x); if (t->l->pri > t->pri) t = rotR(t); }
        return t;
    }
    static Node* join(Node* a, Node* b) {            // all of a < all of b
        if (!a) return b;
        if (!b) return a;
        if (a->pri > b->pri) { a->r = join(a->r, b); return a; }
        b->l = join(a, b->l); return b;
    }
    static Node* cut(Node* t, Node* x) {             // unlink x (it must exist)
        if (t == x) return join(t->l, t->r);
        if (greaterM(x->m, t->m)) t->r = cut(t->r, x); else t->l = cut(t->l, x);
        return t;
    }
    void insert(const Meter& m) override {
        Node* x = new Node{m, rand()};
        where.push(x); root = add(root, x);
    }
    void update(int id, double extra) override {     // remove, change key, reinsert
        Node* x = where[id];
        root = cut(root, x);
        x->m.kwh += extra; x->l = x->r = nullptr;
        root = add(root, x);
    }
    Meter get(int id) override { return where[id]->m; }
    static void reverseInorder(Node* t, int k, Meter* out, int& c) {
        if (!t || c >= k) return;
        reverseInorder(t->r, k, out, c);
        if (c < k) out[c++] = t->m;
        reverseInorder(t->l, k, out, c);
    }
    int topK(int k, Meter* out) override { int c = 0; reverseInorder(root, k, out, c); return c; }
};

