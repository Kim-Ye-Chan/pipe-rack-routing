# Mixed-size pipe-rack routing problems

228 synthetic problems. Everything here comes from fixed random seeds in `make.py` and `gen.cpp`; no real plant, drawing or company data was used.

## Rules
A pipe of size w (1 or 2) is a w x w x w cube swept along a grid path; a path cell is the cube's lowest corner.
1. It starts and ends at its nozzles and leaves each one along the given normal for at least min(w, L) moves.
2. Somewhere it makes at least K = 10 consecutive x-moves with the whole cube resting on a rack floor.
3. Between two bends it moves straight for at least L cells (3w in most groups, 2w in `narrow`).
4. It touches no box, no other pipe, no other pipe's nozzle, and not itself (overlap within 2(w-1) steps around a corner is allowed).

## File format
`grid X Y Z`, `minrun K`, `box x0 y0 z0 x1 y1 z1` (solid, inclusive), `rack x0 y0 z0 x1 y1 z1` (floor at z0), `pipe id w L xs ys zs ds xt yt zt dt`. Directions 0..5 = +x -x +y -y +z -z.
A solution has one line per pipe: `path id x,y,z x,y,z ...`.

## Groups
| Group | Problems | Content |
|---|---|---|
| planted | 72 | 24 plants at 100, 90, 80 % of a full rack; solvable, solution in `witness/` |
| random | 96 | 24 plants at rack loads 60, 70, 80, 90 %; 30 % thick pipes drawn |
| mix0, mix15, mix50 | 36 | 12 plants, load 80 %, other shares of thick pipes |
| narrow | 24 | 12 plants, loads 70 and 80 %, racks 7 instead of 11 cells apart, shorter straights |

Rack load = sum of w(10 + w) over the pipes, divided by 528 floor cells.
Solvability is settled for all 228: 200 have been solved (shortest one found is in `solutions/`; `witness/` holds the hidden solutions of the planted group), 28 are impossible. `impossible.txt` lists 16 problems in which some pipe has no legal path even when it is alone (other nozzles kept). `impossible_packing.txt` lists 12 whose pipes cannot all fit on the rack floor; `packbound.py` prints the counting proof. Leave both out of comparisons.
Planted seeds 604, 606, 607, 608, 609 and 628 were not generated within the time limit, so the hardest plants may be missing. The planted generator itself uses negotiated routing for the pipe ends, which may favour methods of that family.

## Larger problems (`large/`)
96 random problems on 16 plants with racks twice as long: `long2` (two tiers, loads 70, 80, 90 %) and `long3` (three tiers, loads 60, 70, 80 %), 47 to 90 pipes, built by `large.py`. `impossible_large.txt` lists the 12 with a pipe that has no legal path alone; none fails the packing bound. Solvability of the others is not settled.

## Use
`g++ -std=c++17 -O3 gen.cpp -o gen && python3 make.py` rebuilds the set. Planted generation has a wall-clock limit, so a slower machine can yield a different planted list; use the shipped files for comparisons.
`python3 check.py instances/NAME.txt solution.txt` checks a solution independently of any solver.
