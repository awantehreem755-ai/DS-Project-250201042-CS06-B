"""Writes synthetic meter data: meter_id,zone,consumption_kwh,timestamp"""
import os, random

os.makedirs("data", exist_ok=True)
os.makedirs("data_scripts", exist_ok=True)

def write(path, n):
    random.seed(2026)
    with open(path, "w") as f:
        f.write("meter_id,zone,consumption_kwh,timestamp\n")
        for i in range(n):
            kwh = min(random.lognormvariate(5.3, 0.6), 5000)
            f.write(f"{i},{random.randrange(10)},{kwh:.1f},{1798000000 + i}\n")

for n in (10000, 25000, 50000, 100000, 200000):
    write(f"data/meters_{n}.csv", n)
write("data_scripts/sample_100.csv", 100)
print("Done: files are in data/")
