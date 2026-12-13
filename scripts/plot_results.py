"""results/results.csv -> 보고서용 그래프(results/*.png)와 요약(results/summary.txt).

실행: python3 scripts/plot_results.py
"""
import math
import os

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

OUT = "results"
df = pd.read_csv(os.path.join(OUT, "results.csv"))

ALGOS = ["naive", "kmp", "horspool", "rabin_karp"]
LABEL = {"naive": "Naive", "kmp": "KMP", "horspool": "Horspool", "rabin_karp": "Rabin-Karp"}
COLOR = {"naive": "#7f7f7f", "kmp": "#1f77b4", "horspool": "#d62728", "rabin_karp": "#2ca02c"}
MARK = {"naive": "s", "kmp": "o", "horspool": "^", "rabin_karp": "D"}


def draw(ax, sub, x, y, logx=True, logy=False, base=2):
    for a in ALGOS:
        d = sub[sub.algo == a].sort_values(x)
        if d.empty:
            continue
        ax.plot(d[x], d[y], marker=MARK[a], color=COLOR[a], label=LABEL[a], ms=4)
    if logx:
        ax.set_xscale("log", base=base)
    if logy:
        ax.set_yscale("log")
    ax.grid(alpha=0.3, which="both")


def save(fig, name):
    fig.tight_layout()
    fig.savefig(os.path.join(OUT, name), dpi=180)
    plt.close(fig)
    print("saved", name)


summary = []

# ---------- 1. 평균 입력: m에 따른 시간 / 비교 횟수 ----------
avg = df[df.experiment == "average"]
panels = [("random", 2, "Random, sigma=2"), ("random", 4, "Random, sigma=4 (DNA-like)"),
          ("random", 26, "Random, sigma=26"), ("words", 27, "English-like words (Zipf)")]
if not avg.empty:
    n = int(avg.n.iloc[0])
    for col, ylabel, fname, logy in [("time_ms", "time (ms)", "avg_time.png", True),
                                     ("cmp_per_char", "comparisons per text char", "avg_cmp.png", True)]:
        fig, axes = plt.subplots(2, 2, figsize=(10, 7), sharex=True)
        for ax, (inp, s, title) in zip(axes.flat, panels):
            draw(ax, avg[(avg.input == inp) & (avg.sigma == s)], "m", col, logy=logy)
            ax.set_title(title)
            ax.set_xlabel("pattern length m")
            ax.set_ylabel(ylabel)
        axes[0, 0].legend()
        fig.suptitle(f"Average-case input (n = {n:,})")
        save(fig, fname)

    summary.append(f"[평균 입력, n={n:,}] 시간(ms)")
    for inp, s, title in panels:
        sub = avg[(avg.input == inp) & (avg.sigma == s)]
        t = sub.pivot(index="m", columns="algo", values="time_ms")[ALGOS]
        summary.append(f"  {title}\n" + t.round(2).to_string())

# ---------- 2. 최악 입력 ----------
worst = df[df.experiment == "worst"]
if not worst.empty:
    n = int(worst.n.iloc[0])
    for col, ylabel, fname, logy in [("cmp_per_char", "comparisons per text char", "worst_cmp.png", True),
                                     ("time_ms", "time (ms)", "worst_time.png", True)]:
        fig, axes = plt.subplots(1, 2, figsize=(10, 4), sharey=True)
        for ax, (inp, title) in zip(axes, [("worst_ab", "text a...a, pattern a...ab"),
                                           ("worst_ba", "text a...a, pattern ba...a")]):
            draw(ax, worst[worst.input == inp], "m", col, logy=logy)
            ax.set_title(title)
            ax.set_xlabel("pattern length m")
            ax.set_ylabel(ylabel)
        axes[0].legend()
        fig.suptitle(f"Worst-case input (n = {n:,})")
        save(fig, fname)

    summary.append(f"\n[최악 입력, n={n:,}] 문자당 비교 횟수")
    for inp in ["worst_ab", "worst_ba"]:
        t = worst[worst.input == inp].pivot(index="m", columns="algo", values="cmp_per_char")[ALGOS]
        summary.append(f"  {inp}\n" + t.round(3).to_string())
    summary.append(f"\n[최악 입력] 시간(ms)")
    for inp in ["worst_ab", "worst_ba"]:
        t = worst[worst.input == inp].pivot(index="m", columns="algo", values="time_ms")[ALGOS]
        summary.append(f"  {inp}\n" + t.round(3).to_string())

# ---------- 3. n에 따른 시간 (log-log, 기울기 = 차수) ----------
sc = df[df.experiment == "scaling"]
if not sc.empty:
    fig, ax = plt.subplots(figsize=(6, 4.5))
    draw(ax, sc, "n", "time_ms", logy=True, base=10)
    ax.set_xlabel("text length n")
    ax.set_ylabel("time (ms)")
    ax.set_title("Time vs n (random, sigma=26, m=16), log-log")
    ax.legend()
    save(fig, "scaling.png")

    summary.append("\n[n에 따른 시간] log-log 기울기 (1이면 선형)")
    for a in ALGOS:
        d = sc[sc.algo == a].sort_values("n")
        xs = [math.log10(v) for v in d.n]
        ys = [math.log10(max(v, 1e-6)) for v in d.time_ms]
        k = len(xs)
        mx, my = sum(xs) / k, sum(ys) / k
        slope = sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sum((x - mx) ** 2 for x in xs)
        ratio = d.time_ms.iloc[-1] / d.time_ms.iloc[0]
        nratio = d.n.iloc[-1] / d.n.iloc[0]
        summary.append(f"  {LABEL[a]:<11} 기울기 {slope:.3f}, n {nratio:.0f}배 -> 시간 {ratio:.0f}배")

# ---------- 4. Rabin-Karp 모듈러 q ----------
rk = df[df.experiment == "rk_modulus"].sort_values("q")
if not rk.empty:
    fig, ax1 = plt.subplots(figsize=(6, 4.5))
    ax1.plot(rk.q, rk.spurious, marker="o", color="#2ca02c", label="spurious hits")
    ax1.set_xscale("log")
    ax1.set_yscale("symlog", linthresh=1)
    ax1.set_xlabel("modulus q")
    ax1.set_ylabel("spurious hits (hash collisions)")
    ax2 = ax1.twinx()
    ax2.plot(rk.q, rk.time_ms, marker="s", ls="--", color="#555", label="time (ms)")
    ax2.set_ylabel("time (ms)")
    ax2.set_ylim(0, rk.time_ms.max() * 1.3)
    ax1.set_title(f"Rabin-Karp: modulus vs spurious hits (n = {int(rk.n.iloc[0]):,}, m=16)")
    ax1.grid(alpha=0.3)
    h1, l1 = ax1.get_legend_handles_labels()
    h2, l2 = ax2.get_legend_handles_labels()
    ax1.legend(h1 + h2, l1 + l2, loc="upper right")
    save(fig, "rk_modulus.png")
    summary.append("\n[Rabin-Karp 모듈러]\n" + rk[["q", "spurious", "time_ms"]].to_string(index=False))

# ---------- 5. 실제 데이터 ----------
real = df[df.experiment == "real"]
if not real.empty:
    inputs = list(real.input.unique())
    fig, axes = plt.subplots(1, len(inputs), figsize=(5 * len(inputs), 4), squeeze=False)
    for ax, inp in zip(axes[0], inputs):
        sub = real[real.input == inp]
        draw(ax, sub, "m", "time_ms", logy=True)
        ax.set_title(f"{inp} (n = {int(sub.n.iloc[0]):,}, sigma = {int(sub.sigma.iloc[0])})")
        ax.set_xlabel("pattern length m")
        ax.set_ylabel("time (ms)")
    axes[0][0].legend()
    fig.suptitle("Real data")
    save(fig, "real.png")
    summary.append("\n[실제 데이터] 시간(ms)")
    for inp in inputs:
        t = real[real.input == inp].pivot(index="m", columns="algo", values="time_ms")[ALGOS]
        summary.append(f"  {inp}\n" + t.round(2).to_string())

# ---------- 6. 메모리 ----------
mem = df[(df.experiment == "average") & (df.input == "random") & (df.sigma == 26)]
if not mem.empty:
    t = mem.pivot(index="m", columns="algo", values="mem_bytes")[ALGOS]
    summary.append("\n[전처리 테이블 메모리, 바이트]\n" + t.to_string())

with open(os.path.join(OUT, "summary.txt"), "w", encoding="utf-8") as f:
    f.write("\n".join(summary) + "\n")
print("saved summary.txt")
