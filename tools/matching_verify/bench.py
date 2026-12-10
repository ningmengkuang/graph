# Performance benchmark reproducing the SEA 2017 experiments (Kimi K3 harness).
# Runs mv.exe variants {0,1,2,3} on the paper's graph families, records
# phases / augmentations / time from the program's stderr stats line,
# writes bench_results.csv and prints a summary with phase-reduction ratios.
import subprocess, sys, os, re, csv, statistics

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PY = sys.executable
MV = os.path.join(ROOT, "mv.exe")
GEN = os.path.join(HERE, "gen.py")

STAT_RE = re.compile(r"phases=(\d+)\s+augmentations=(\d+)\s+time_ms=(\d+)")


def gen_graph_text(args):
    r = subprocess.run([PY, GEN] + args, capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        raise RuntimeError("gen failed: " + r.stderr)
    return r.stdout


def run_variant(variant, gtext, timeout=600):
    r = subprocess.run([MV, str(variant)], input=gtext, capture_output=True,
                       text=True, timeout=timeout)
    if r.returncode != 0:
        raise RuntimeError(f"mv variant {variant} crashed: {r.stderr[:300]}")
    size = int(r.stdout.split()[0])
    m = STAT_RE.search(r.stderr)
    if not m:
        raise RuntimeError(f"no stats line in stderr: {r.stderr[:200]}")
    return size, int(m.group(1)), int(m.group(2)), int(m.group(3))


def bench_case(family, gargs, label, trials=3):
    gtexts = []
    base_seed = int(gargs[-1])
    for t in range(trials):
        args = list(gargs)
        args[-1] = str(base_seed + t)
        gtexts.append(gen_graph_text(args))
    row = {"family": family, "label": label}
    for v in (0, 1, 2, 3):
        sizes, phases, times = [], [], []
        for gtext in gtexts:
            s, p, a, ms = run_variant(v, gtext)
            sizes.append(s)
            phases.append(p)
            times.append(ms)
        if len(set(sizes)) > 1:
            row[f"v{v}_note"] = f"SIZE MISMATCH {sizes}"
        row[f"v{v}_size"] = sizes[0]
        row[f"v{v}_phases"] = round(statistics.mean(phases), 1)
        row[f"v{v}_ms"] = round(statistics.mean(times), 1)
    # phase reductions vs MV0 (paper's headline metric)
    p0 = row["v0_phases"]
    if p0:
        for v in (1, 2, 3):
            row[f"v{v}_phase_red%"] = round(100 * (1 - row[f"v{v}_phases"] / p0), 1)
        row["best_time_speedup"] = round(row["v0_ms"] / max(row["v3_ms"], 0.1), 2)
    return row


def main():
    configs = []
    # Random graphs, expected degree sqrt(8)~2.83 (paper's worst-case-ish peak is ~3),
    # sizes 2^10..2^14 (C++ is far faster than the paper's Python, so we also go larger)
    for lg in (10, 12, 14, 16):
        n = 2 ** lg
        configs.append(("random", ["er", str(n), "2.83", "1000"], f"er-n2^{lg}-d2.83", 3))
    # Grid graphs, expected degree ~3.12 (paper Table 6), n x n with n=2^5..2^7
    for n in (32, 64, 128):
        configs.append(("grid", ["grid", str(n), "3.12", "2000"], f"grid-{n}x{n}-d3.12", 3))
    # One-connected triangles, k=10..16 (paper Table 2)
    for k in (10, 12, 14, 16):
        configs.append(("tri1", ["tri1", str(k), "3000"], f"tri1-2^{k}", 3))
    # Three-connected triangles, k=10..14 (paper Table 5)
    for k in (10, 12, 14):
        configs.append(("tri3", ["tri3", str(k), "4000"], f"tri3-2^{k}", 3))
    # Larger one-connected triangles to show the phase gap widening
    for k in (18,):
        configs.append(("tri1", ["tri1", str(k), "5000"], f"tri1-2^{k}", 2))

    rows = []
    for family, gargs, label, trials in configs:
        print(f"bench {label} ...", flush=True)
        row = bench_case(family, gargs, label, trials)
        rows.append(row)
        print("  " + " | ".join(
            f"v{v}: ph={row[f'v{v}_phases']} ms={row[f'v{v}_ms']}" for v in (0, 1, 2, 3)))

    outcsv = os.path.join(HERE, "bench_results.csv")
    keys = ["family", "label"] + [f"v{v}_{s}" for v in (0, 1, 2, 3) for s in ("size", "phases", "ms")] + \
           [f"v{v}_phase_red%" for v in (1, 2, 3)] + ["best_time_speedup"]
    with open(outcsv, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=keys, extrasaction="ignore")
        w.writeheader()
        for r in rows:
            w.writerow(r)
    print("\nwrote " + outcsv)

    print("\n=== SUMMARY (avg over trials) ===")
    hdr = f"{'case':<20} {'v0 ph':>8} {'v1 ph':>8} {'v2 ph':>8} {'v3 ph':>8} {'red1%':>7} {'red2%':>7} {'red3%':>7} {'v0 ms':>9} {'v3 ms':>9}"
    print(hdr)
    for r in rows:
        print(f"{r['label']:<20} {r['v0_phases']:>8} {r['v1_phases']:>8} {r['v2_phases']:>8} {r['v3_phases']:>8} "
              f"{r.get('v1_phase_red%', ''):>7} {r.get('v2_phase_red%', ''):>7} {r.get('v3_phase_red%', ''):>7} "
              f"{r['v0_ms']:>9} {r['v3_ms']:>9}")


if __name__ == "__main__":
    main()
