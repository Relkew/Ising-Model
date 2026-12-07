# Ising-Model
Project 7 for PH 385

How the Ising model works /n
Setup: each site of an L×L×L lattice (30×30×30 in your code) holds a spin that is +1 or −1. The edges wrap around (periodic boundaries). The energy is lower when neighboring spins agree. <br>
Metropolis step: pick a random spin and compute ΔE, the energy change if it flipped (2 · spin · (sum of neighbors)). If ΔE ≤ 0, flip it. Otherwise flip it with probability e^(−ΔE/T). Thermal noise lets spins flip against their neighbors. /n
Sweep: L³ of these attempts, so every spin gets about one chance to flip. <br>
Magnetization: |M| = |sum of all spins| / L³. At low T the spins line up and |M| is near 1. At high T thermal noise wins and |M| is near 0. A phase transition happens in between at a critical temperature, Tc. <br>
Main.cpp scans T from 0.01 to 4.01, runs 200 sweeps at each T, averages |M| after a warm-up, and writes the result to a CSV. <br>
<br>
The viewer<br>
Left: a 2D slice of the lattice at one z-layer, with orange for spin up and blue for spin down. <br>
Right: a plot of |M| against T, built up live as the simulation runs. A white marker shows the current state. <br>
<br>
Controls: <br>
Left/Right: lower or raise T. <br>
A: auto-ramp T from 0.5 to 4.0, starting from all spins up. <br>
X: random start, where you can watch domains coarsen at low T. <br>
R: reset to all spins up. <br>
" , " and " . ": change the displayed layer. <br>
Up/Down: change sweeps per frame. <br>
Space: pause. <br>
G: record frames. <br>
Esc: quit. <br>

Gif of the simulation:

<img width="500" height="292" alt="ising_model" src="https://github.com/user-attachments/assets/fba425f2-2550-4e14-bced-f8db85329e11" />
