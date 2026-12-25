# Mixed-size pipes through a shared pipe rack

Yechan Kim. Problems, checker, solvers and raw results for the paper *Routing mixed-size pipes through a shared pipe rack: a public problem set and a comparison of multi-pipe routing methods*.

![One problem with a solution: pipes of two sizes share a two-tier rack](docs/scene.png)

- `bench/`: the problems, their generator and the solution checker. Rules and file format are in `bench/README.md`.
- `paper/`: the manuscript (LaTeX source and PDF). Draft, not yet published.
- `experiments/`: the compared methods (`rack8.cpp`), run scripts, raw results and analysis.

All problems are synthetic. No real plant, drawing or company data was used. Most of the code was written with an AI assistant (Claude, Anthropic).

## Quick check (about a minute, Linux, g++ and Python 3 only)
`python3 selfcheck.py` compiles everything, checks all shipped solutions and stored results, rebuilds the random problems and solves a few problems afresh.

## Tables of the paper
Run inside `experiments/`:

| Command | Gives |
|---|---|
| `python3 analyze.py results/main.csv` | Tables 2 and 3 |
| `python3 analyze_abl.py results/ablation.csv` | Table 4 |
| `python3 analyze_large.py results/larger.csv` | Tables 5 and 6 |
| `python3 figure1.py` | Figure 1 (SVG) |
| `tar xJf results/main_paths.tar.xz -C results && python3 why.py` | Section 7 |
| `python3 prooftest2.py 3000 thin` (or `mixed`, `thick`) | check of the "impossible" verdicts against full enumeration |

## Full rerun
`g++ -std=c++17 -O3 rack8.cpp -o rack8`, then `./run_main.sh`, `./run_ablation.sh`, `./run_larger.sh`. They write to `new/` and run 44 jobs at a time; change `-P 44` to suit the machine. On 44 cores each script takes up to about three hours. Results depend on wall-clock time, so counts will differ slightly.

Result rows: problem, method, seed, correct pipes, pipes, solved, total length, time of best result (s), then sum of single-pipe shortest lengths and three length-refinement columns.

## Main result
On 200 solvable problems, three seeds each, choosing all rack places together (`hybrid`) solves 577 of 600 runs in 120 s, against 535 for a thick-first edge rule and 487 for negotiated congestion. On 84 larger problems its lead over negotiated congestion is not statistically confirmed. The ingredients of `hybrid` are known; the contribution is the problem set and the comparison.

## Licence
Code: MIT (`LICENSE`). Problems and results: CC BY 4.0 (`LICENSE-DATA.md`). The paper is not covered by these licences.
