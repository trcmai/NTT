#pragma once
#include <cstdint>
#include <utility>
#include <vector>

constexpr int64_t Q = 65537;

inline int64_t reduce(int64_t x) {
    int64_t r = (x & 0xFFFF) - (x >> 16);
    return (r < 0 ? r + Q : r);
}

inline int64_t mul_pow2(int64_t x, int64_t s) {
    if (s < 16) return reduce(x << s);
    int64_t r = reduce(x << (s - 16));
    return (r == 0 ? 0 : Q - r);
}

inline int64_t mod_add(int64_t a, int64_t b) {
    int64_t r = a + b;
    return (r >= Q ? r - Q : r);
}

inline int64_t mod_sub(int64_t a, int64_t b) {
    int64_t r = a - b;
    return (r < 0 ? r + Q : r);
}

inline std::vector<int64_t> ntt(std::vector<int64_t> x, bool invert) {
    int n = static_cast<int>(x.size());

    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(x[i], x[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        for (int i = 0; i < n; i += len) {
            for (int k = 0; k < len / 2; ++k) {
                int64_t s = (32 / len) * k;
                if (invert) s = (32 - s) % 32;
                int64_t u = x[i + k];
                int64_t t = mul_pow2(x[i + k + len / 2], s);
                x[i + k]           = mod_add(u, t);
                x[i + k + len / 2] = mod_sub(u, t);
            }
        }
    }

    if (invert) {
        int lg = __builtin_ctz(n);
        for (int64_t& v : x) v = mul_pow2(v, (32 - lg) % 32);
    }
    return x;
}
