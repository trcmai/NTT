# NTT-implementation

# What is this 
Implementations of "shift-only" NTT (Number Theoretic Transform): 
- Fully parallel (pipe vs unpipe) (done) 
- Stage-folded (planned)
- SDF (planned)

and comparison in used resources and speed between them. 

## Mathematical constraints
The chosen modulo for this project is $q = 2^{2^4} + 1 = 65537$ (5th Fermat prime). 
Choosing $q$ to be a large Fermat prime will make the modulo operation to be shift-based operation instead of expensive division. 

Since $q = 2^{16} + 1$, we have:

```math
\begin{align*}
& 2^{16} \equiv -1 \pmod q \\
\Rightarrow\ & 2^{32} \equiv 1 \pmod q \\
\Rightarrow\ & \mathrm{ord}_{q}(2) \mid 32 \\
\Leftrightarrow\ & \mathrm{ord}_{q}(2) \in \{1,2,4,8,16,32\}
\end{align*}
```

Suppose $`\mathrm{ord}_{q}(2) = d`$ with $d \mid 16$. Then $2^{16} \equiv 1 \pmod q$, which is a contradiction. Thus $`\mathrm{ord}_{q}(2) = 32`$.

For $N \mid 32$, let  $\omega_N = 2^{\frac{32}{N}}$. 
Then $\omega_N^N = 2^{32} \equiv 1 \pmod q$, and for $0 < m < N$, we have $\omega_N^m = 2^{\frac{32m}{N}}$ with $0 < \frac{32m}{N} < 32$, hence $2^{\frac{32m}{N}} \not \equiv 1 \pmod q$. 
Hence $\omega_N$ is a primitive $N$-th root of unity, and every rotation $\omega_N^k$ is a shift by $S = \frac{32}{N}k$. 
In modulo $q$, the result transformation can be up to $q-1$ points long, but since $2^{k}$ forms a cyclic group of order 32, $w_N^k$ is a multiplier-free for $N \mid 32$. 

# Implementation details 

Let $A$ be the number of butterfly cores we used and $T$ be the number of cycles for one transformation. For every archicture, we always have: 

$$
A \cdot T \geq \frac{N}{2} \log_2{N}
$$

We can consider $A$ as the number of utilized LUTs and $T$ will be time per transform. Table below is a comparison between architectures: 

| Architecture | Butterflies ($A$) | Cycles ($T$) | Critical path | Latency (cycles) | Pipeline registers (bits) | $A \cdot T \cdot t_{clk}$ |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Fully parallel, unpipelined** | $\frac{N}{2}\log_2 N$ | $1$ | $\log_2 N \cdot d$ | $0$ | $0$ | $\frac{N}{2}\log_2^2 N \cdot d$ |
| **Fully parallel, pipelined** | $\frac{N}{2}\log_2 N$ | $1$ | $d$ | $\log_2 N$ | $17N\log_2 N$ | $\frac{N}{2}\log_2 N \cdot d$ |
| **Stage-folded** | $\frac{N}{2}$ | $\log_2 N$ | $\approx d$ | $\log_2 N$ | $17N$ | $\frac{N}{2}\log_2 N \cdot d$ |
| **SDF** | $\log_2 N$ | $N$ | $\approx d$ | $\approx N$ | $17(N-1)$ | $N\log_2 N \cdot d$ |

$d$ = delay of one butterfly stage. $T$ = cycles between the starts of successive transforms (steady state), not latency.
