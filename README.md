# Power Grid Load-Shedding Scheduler & Consumer Billing
Array vs BST (treap) vs Max-Heap, written from scratch in C++17.

## Problem
Find the highest electricity consumers quickly, update bills and rotate load-shedding fairly between zones.

## Data structures
- Array: dynamic array, scanned for Top-K.
- BST: treap balanced by rotations.
- Max-Heap: binary heap with a position index.

## Run
    python data_scripts/generate.py
    g++ -std=c++17 -O2 src/main.cpp -o app
    ./app data/meters_200000.csv --bench     # writes benchmarks/results.csv
    ./app                                    # interactive menu (100k)
    pip install matplotlib reportlab
    python report/make_report.py "Full Name" RegNo Section RepoURL

On Windows use `app.exe` in place of `./app`.

## Benchmark summary (mixed workload)

| n | Structure | ms | MB |
|---|---|---|---|
| 10000 | Array | 437.07 | 0.56 |
| 10000 | BST | 15.98 | 0.68 |
| 10000 | MaxHeap | 12.62 | 0.63 |
| 25000 | Array | 249.81 | 1.13 |
| 25000 | BST | 10.20 | 1.49 |
| 25000 | MaxHeap | 16.23 | 1.25 |
| 50000 | Array | 337.83 | 2.25 |
| 50000 | BST | 15.99 | 2.88 |
| 50000 | MaxHeap | 6.27 | 2.50 |
| 100000 | Array | 797.38 | 4.50 |
| 100000 | BST | 16.63 | 5.67 |
| 100000 | MaxHeap | 8.84 | 5.00 |
| 200000 | Array | 1570.63 | 9.00 |
| 200000 | BST | 13.38 | 11.25 |
| 200000 | MaxHeap | 7.33 | 10.00 |
