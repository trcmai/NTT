# NTT-implementation

# What is this 
Implementations of "shift-only" NTT (Number Theoretic Transform): 
- Fully parallel (pipe vs unpipe) (done) 
- Stage-folded (done)
- SDF (pipe vs unpipe) (planned)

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
In modulo $q$, the result transformation can be up to $q-1$ points long, but since $2^{k}$ forms a cyclic group of order 32, $w_N^k$ is a multiplier-free for $N \mid 32$. Hence, for this project, we mainly use $N \in \{2,4,8,16,32\}$.  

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

## Architecture overview

### In-place computation 

[Further reading for implemmentation and the math behind](https://cp-algorithms.com/algebra/fft.html#number-theoretic-transform).

All of the version follow the same radix-2 NTT. After bit-reversing the input, the transform runs in $O(\log_2 N)$ stages, that is: 

```
for lg in [0, LG_N-1]:
    len = 2 << lg
    for blk = 0; blk < N; blk += len:
        for k in [0, len/2 - 1]:
            u = a[blk + k]
            v = a[blk + k + len/2]
            a[blk + k]         = u + w_len^k * v   // top
            a[blk + k + len/2] = u - w_len^k * v   // bot
```

Every stage performs $\frac{N}{2}$ butterflies, making the whole transform $\frac{N}{2}\log_2 N$ butterfly operations. 
Because $w_{len}^k = 2^S$ with $S = \frac{32}{len}k$, calculating $w_{len}^k \cdot v$ only requires shifting operation.  

### Fully parallel
For this version, every butterfly operation (computing (top,bot) pairs) gets its own butterfly core, so $A = \frac{N}{2}\log_2 N$ cores. 
For pipelining, a register is implemented after each stage. A new transform can be performed every cycle with latency of $\log_2 N + 1$ cycles. 
The below diagram shows the butterfly operations for $N = 8$ of this version. 

![In-place butterflies](docs/butterfly_inplace_N8.svg) 

### Stage-folded 
Because the number of butterfly operation for each stage is the same ($N/2$), the idea for this version is that we can reuse the butterfly cores from previous stage to this stage, making $A = \frac{N}{2}$. Thus, instead of in-place indexing like the previous version, this version uses the constant-geometry ordering: core $b$ always reads index $b$ and $b + N/2$ and writes in index $2b$ and $2b+1$. This rule fixed $S$ to be constant for each core and be: 

$$
S = \sum_{i < lg} b[i] \cdot 2^{3-i}
$$

Because of this, the upper bound for $S$ will be always $S \leq 2^3 + 2^2 + 2^1 + 2^0 = 15$. 

The below diagram shows the butterfly operations for $N = 8$ of this version. 
![Constant-geometry](docs/butterfly_cg_N8.svg)

### SDF (DIF)
Instead of splitting the input indices (DIT), this version uses the DIF decomposition: it splits the output indices into even and odd, which moves the rotation after the subtraction. The butterfly operation becomes:

$$
\begin{align*}
\mathrm{top} &= u + v \\
\mathrm{bot} &= (u - v)\, w_{len}^k
\end{align*}
$$

In this version, each stage has one butterfly core, reused over time within that stage, making $A = \log_2 N$.
The wiring rule for the butterfly core of stage $lg$ is:

$$
(u, v) = (x[i],\; x[i + D]) \;\rightarrow\; (\mathrm{top}, \mathrm{bot}) = (y[i],\; y[i + D]), \qquad D = 2^{\log_2 N - 1 - lg}
$$

for every $i$ whose bit $\log_2 D$ is $0$. Define $len = 2D$ (the block length, which shrinks every stage) and $k = i \bmod D$; then $w_{len}^k = 2^S$ with $S = \frac{32}{len}k = 2^{4 - \log_2 D}\,k < 16$.

Because the input is sent as a data stream (one sample per cycle) and not as a whole vector, each stage has a queue of $D$ words (implemented as a ring buffer). It stores $x[i]$ until its partner $x[i + D]$ arrives, and then the $\mathrm{bot}$ result until its turn to be output.

The output comes out in bit-reversed order, $f[m] = X_{rev(m)}$. The first output appears after $N - 1$ samples, and the last frame needs $N - 1$ extra samples to be flushed out. Since each butterfly only computes during half of the cycles, $A \cdot T = N \log_2 N$, twice the minimum.

The below diagram shows the butterfly operations for $N = 8$ of this version.
![SDF](docs/butterfly_sdf_N8.svg)

# AI assistance
Claude (Anthropic) was used for code review, debugging, build scripts, diagrams and README drafting. All RTL and testbench code was written or rewritten by me and verified against the C++ reference model."
