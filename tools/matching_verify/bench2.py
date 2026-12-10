# Robust benchmark driver for the SEA 2017 reproduction (deepseekV4.1 run).
# Runs all 4 variants over the paper's graph families, tolerates per-run
# timeouts and budget hits, writes bench2_results.csv and prints a summary.
import subprocess, sys, os, re, csv, statistics, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PY = sys.executable
MV = os.path.join(ROOT, "mv.exe")
GEN = os.path.join(HERE, "gen.py")
STAT = re.compile(r"phases=(\d+)\s+augmentations=(\d+)\s+time_ms=(\d+)\s+budget_hits=(\d+)")


def gen_graph_text(args, timeout=600):
    r = subprocess.run([PY, GEN] + args, capture_output=True, text=True, timeout=timeout)
    if r.returncode != 0:
        raise RuntimeError("gen failed: " + r.stderr[:200])
    return r.stdout


def run_variant(v, gtext, timeout=240):
    try:
        r = subprocess.run([MV, str(v)], input=gtext, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return {"timeout": True}
    if r.returncode != 0:
        return {"crash": r.returncode}
    m = STAT.search(r.stderr)
    return {
        "size": int(r.stdout.split()[0]),
        "phases": int(m.group(1)),
        "ms": int(m.group(3)),
        "budget": int(m.group(4)),
    }


def main():
    trials = int(sys.argv[1]) if len(sys.argv) > 1 else 3
    configs = []
    # Erdős–Rényi, expected degree sqrt(8) ~ 2.83 (paper's peak-phase region ~3)
    for lg in (10, 12, 14, 16):
        configs.append(("random", ["er", str(2 ** lg), "2.83", "1000"], f"er-n2^{lg}-d2.83", trials))
    # Grid graphs, expected degree 3.12 (paper Table 6)
    for n in (32, 64, 128):
        configs.append(("grid", ["grid", str(n), "3.12", "2000"], f"grid-{n}x{n}-d3.12", trials))
    # One-connected triangles (paper Table 2; the paper's headline case)
    for k in (10, 12, 14, 16):
        configs.append(("tri1", ["tri1", str(k), "3000"], f"tri1-2^{k}", trials))
    configs.append(("tri1", ["tri1", "18", "5000"], "tri1-2^18", 1))
    # Three-connected triangles (paper Table 5)
    for k in (10, 12, 14):
        configs.append(("tri3", ["tri3", str(k), "4000"], f"tri3-2^{k}", trials))

    rows = []
    for family, gargs, label, tr in configs:
        t0 = time.time()
        gtexts = [gen_graph_text(list(gargs[:-1]) + [str(int(gargs[-1]) + i)]) for i in range(tr)]
        row = {"family": family, "label": label, "trials": tr}
        for v in range(4):
            sizes, phases, times, budgets = [], [], [], 0
            timeouts = 0
            for gt in gtexts:
                res = run_variant(v, gt)
                if "timeout" in res:
                    timeouts += 1
                elif "crash" in res:
                    timeouts += 1
                else:
                    sizes.append(res["size"]); phases.append(res["phases"])
                    times.append(res["ms"]); budgets += res["budget"]
            row[f"v{v}_size"] = sizes[0] if sizes else None
            row[f"v{v}_phases"] = round(statistics.mean(phases), 1) if phases else None
            row[f"v{v}_ms"] = round(statistics.mean(times), 1) if times else None
            row[f"v{v}_budget"] = budgets
            row[f"v{v}_timeouts"] = timeouts
        p0 = row["v0_phases"]
        if p0:
            for v in (1, 2, 3):
                pv = row[f"v{v}_phases"]
                row[f"v{v}_phase_red%"] = round(100 * (1 - pv / p0), 1) if pv else None
        rows.append(row)
        print(f"{label:<20} v0={row['v0_phases']}/v1={row['v1_phases']}/v2={row['v2_phases']}/v3={row['v3_phases']} phases "
              f"({time.time()-t0:.0f}s) sizes {row['v0_size']}/{row['v1_size']}/{row['v2_size']}/{row['v3_size']}",
              flush=True)

    out = os.path.join(HERE, "bench2_results.csv")
    keys = ["family", "label", "trials"] + \
           [f"v{v}_{s}" for v in (0, 1, 2, 3) for s in ("size", "phases", "ms", "budget", "timeouts")] + \
           [f"v{v}_phase_red%" for v in (1, 2, 3)]
    with open(out, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=keys, extrasaction="ignore")
        w.writeheader()
        for r in rows:
            w.writerow(r)
    print("wrote " + out)

    print("\n=== SUMMARY (avg per run) ===")
    print(f"{'case':<20} {'phases v0/v1/v2/v3':<26} {'ms v0/v1/v2/v3':<26} {'ph-red v1/v2/v3 %':<22} sizes")
    for r in rows:
        ph = "/".join(str(r[f"v{v}_phases"]) for v in range(4))
        ms = "/".join(str(r[f"v{v}_ms"]) for v in range(4))
        red = "/".join(str(r.get(f"v{v}_phase_red%")) for v in range(1, 4))
        sz = "/".join(str(r[f"v{v}_size"]) for v in range(4))
        print(f"{r['label']:<20} {ph:<26} {ms:<26} {red:<22} {sz}")


if __name__ == "__main__":
    main()
