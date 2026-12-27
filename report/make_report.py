"""Usage: python report/make_report.py "Full Name" RegNo Section GitHubURL"""
import csv, platform, sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from reportlab.lib import colors
from reportlab.lib.styles import getSampleStyleSheet
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, Image

name, reg, sec, url = sys.argv[1:5]
rows = list(csv.DictReader(open("benchmarks/results.csv")))
S = ["Array", "BST", "MaxHeap"]
ss = getSampleStyleSheet()
story = []
def H(t): story.append(Paragraph(t, ss["Heading2"]))
def P(t): story.append(Paragraph(t, ss["BodyText"]))
def T(data):
    story.append(Table(data, style=[("GRID", (0,0), (-1,-1), .5, colors.grey),
        ("BACKGROUND", (0,0), (-1,0), colors.lightblue), ("FONTSIZE", (0,0), (-1,-1), 8)]))
    story.append(Spacer(1, 8))

story.append(Paragraph("Power Grid Load-Shedding Scheduler and Consumer Billing", ss["Title"]))
P(f"{name} | {reg} | Section {sec} | Data Structures Semester Project")
P(f'GitHub: <a href="{url}" color="blue">{url}</a>')
H("1. Title and Problem Formulation")
P("Utilities such as WAPDA and K-Electric must find high-consumption users quickly, update bills as new "
  "readings arrive and rotate load-shedding fairly between zones. This project compares an Array, a Binary "
  "Search Tree and a Max-Heap on synthetic data (meter id, zone 0-9, kWh, timestamp; log-normal consumption).")
P("<b>Formal problem:</b> given n meter records, support inserting a record, adding units to a meter, "
  "returning the K highest consumers and choosing the next load-shedding target. Scale: 10,000 to 200,000 records.")
H("2. Theoretical Complexity (best / average / worst)")
T([["Operation", "Array", "BST (treap)", "Max-Heap"],
   ["Insert", "O(1) / O(1)* / O(n)", "O(1) / O(log n) / O(n)", "O(1) / O(1) / O(log n)*"],
   ["Update", "O(1) / O(1) / O(1)", "O(1) / O(log n) / O(n)", "O(1) / O(log n) / O(log n)"],
   ["Top-K", "O(n) / O(n) / O(nk)", "O(k) / O(log n + k) / O(n)", "O(k^2) / O(k^2) / O(k^2)"],
   ["Build", "O(n) all cases", "O(n log n) avg, O(n^2) worst", "O(n) all cases"],
   ["Space", "O(n) all cases", "O(n) all cases", "O(n) all cases"]])
P("* amortised; a single insert that resizes the dynamic array costs O(n). Array insert appends at the end. "
  "BST bounds follow the tree height: about log n on average, n if random priorities are very unlucky. "
  "A heap update moves one element up or down at most log n levels. Heap Top-K scans at most k+1 candidates k times.")
P("A plain BST can degrade to O(n) per operation on sorted input. The treap gives each node a random "
  "priority and rotates to keep the expected height logarithmic. Meter ids are dense, so an id-indexed "
  "array locates any record directly in all three structures.")
H("3. Architecture and Design")
P("All structures implement one interface: insert, load, update, get and topK. A CLI drives them. "
  "Load-shedding takes the 50 highest consumers and picks the one whose zone has been shed least, so one "
  "zone is not repeatedly penalised. Ties in kWh are broken by meter id, so all structures return identical "
  "results. The heap's top-K explores a candidate list from the root and leaves the heap unchanged.")
P("Edge cases: empty structure, K larger than n, duplicate kWh values, invalid meter id or zone. "
  "Limitation: the scheduler considers only the top 50 consumers, so some zones may rarely be selected.")
P("<b>Memory layout:</b> the Array and Heap keep Meter values in one contiguous dynamic array (the heap "
  "adds an id-to-position integer array). Children of heap index i are at 2i+1 and 2i+2. Each BST node is a "
  "separate allocation holding the record, a priority and two child pointers, plus an id-to-node pointer array. "
  "<b>Balancing:</b> treap rotations restore priority order after insertion; deletion joins the two subtrees.")
H("4. Experimental Setup and Benchmarks")
P(f"OS: {platform.system()} {platform.release()}. CPU: {platform.processor() or platform.machine()}. "
  "Compiler flags: g++ -std=c++17 -O2. Run the report on the same machine as the benchmarks.")
P("Times are in ms. Workloads: 10,000 updates; 1,000 top-10 queries; 10,000 mixed operations "
  "(about 50% update, 20% insert, 20% top-10, 10% schedule). Memory is peak heap bytes allocated by the "
  "structure, tracked through operator new (not whole-process RAM).")
keys = ["n", "structure", "build_ms", "update_ms", "topk_ms", "mixed_ms", "memory_mb"]
T([["n", "Structure", "Build", "Update", "Top-K", "Mixed", "MB"]] +
  [[r[k] if k in ("n", "structure") else f"{float(r[k]):.2f}" for k in keys] for r in rows])
for key, title in [("mixed_ms", "Mixed workload time (ms)"), ("topk_ms", "Top-K time (ms)"),
                   ("memory_mb", "Memory (MB)")]:
    plt.figure(figsize=(6, 2.8))
    for s in S:
        d = [r for r in rows if r["structure"] == s]
        plt.plot([int(r["n"]) for r in d], [float(r[key]) for r in d], marker="o", label=s)
    plt.title(title); plt.xlabel("records"); plt.legend()
    if key != "memory_mb": plt.yscale("log")
    plt.tight_layout(); plt.savefig(f"report/{key}.png", dpi=150); plt.close()
    story.append(Image(f"report/{key}.png", width=420, height=196))
H("5. Verdict")
big = max(int(r["n"]) for r in rows)
last = {r["structure"]: r for r in rows if int(r["n"]) == big}
rank = sorted(S, key=lambda s: float(last[s]["mixed_ms"]))
P(f"At n = {big:,}, the fastest on the mixed workload was <b>{rank[0]}</b> and the slowest was "
  f"<b>{rank[-1]}</b>. " + ", ".join(f"{s}: {float(last[s]['mixed_ms']):.2f} ms" for s in rank) + ".")
P("The Array is cheapest to build, update and store, but every top-K query scans all records, so it grows "
  "linearly. The heap builds quickly with heapify and updates cheaply, which suits priority scheduling. "
  "The BST answers ordered top-K queries fastest, but pays for pointers, memory allocations, rotations and "
  "poor cache locality. If the job were almost all updates with rare queries, the Array would be enough.")
sizes = sorted({int(r["n"]) for r in rows})
for key, label in [("mixed_ms", "Mixed workload"), ("topk_ms", "Top-K")]:
    win = [min((r for r in rows if int(r["n"]) == n), key=lambda r: float(r[key]))["structure"] for n in sizes]
    changes = [f"{win[i-1]} to {win[i]} between {sizes[i-1]:,} and {sizes[i]:,}"
               for i in range(1, len(sizes)) if win[i] != win[i-1]]
    P(f"<b>{label} crossover:</b> " + ("fastest changes from " + "; ".join(changes) if changes else
      f"none measured; {win[0]} was fastest at every size from {sizes[0]:,} to {sizes[-1]:,}") + ".")
H("6. Conclusion and AI Disclosure")
P("For this mix of frequent updates and priority queries, the measurements above should guide the choice; "
  "an ordered tree is preferable when top-K queries dominate or a full ranking is needed.")
P("AI disclosure: Claude (Anthropic) was used to generate the initial source code, data generator, report "
  "script and report draft. I ran the benchmarks on my own machine and reviewed the code.")
SimpleDocTemplate(f"report/{reg}_report.pdf", leftMargin=50, rightMargin=50).build(story)
md = "\n## Benchmark summary (mixed workload)\n\n| n | Structure | ms | MB |\n|---|---|---|---|\n"
md += "".join(f"| {r['n']} | {r['structure']} | {float(r['mixed_ms']):.2f} | {float(r['memory_mb']):.2f} |\n" for r in rows)
old = open("README.md").read().split("\n## Benchmark summary")[0].rstrip()
open("README.md", "w").write(old + "\n" + md)
print("Created report/%s_report.pdf" % reg)
