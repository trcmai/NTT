#include <bits/stdc++.h>
using namespace std;

using ll = long long;

const ll Q = 65537;

static ll reduce(ll x){
    ll r = (x & 0xFFFF) - (x >> 16);
    return (r < 0 ? r + Q : r);
}

static ll mul_pow2(ll x,ll s){
    if(s < 16) return reduce(x << s);
    else{
        ll r = reduce(x << (s - 16));
        return (r == 0 ? 0 : Q - r);
    }
}

static ll mod_add(ll a, ll b){
    ll r = a + b;
    return (r >= Q ? r - Q : r);
}

static ll mod_sub(ll a, ll b){
    ll r = a - b;
    return (r < 0 ? r + Q : r);
}

vector<ll> ntt(vector<ll> x,bool invert){
    int n = x.size();

    for(int i = 1,j = 0;i < n;++i){
        int bit = n >> 1;
        for(;j & bit;bit >>= 1) j ^= bit;
        j ^= bit;
        if(i < j) swap(x[i],x[j]);
    }

    for(int len = 2;len <= n;len <<= 1){
        for(int i = 0;i < n;i += len){
            for(int k = 0;k < len/2;++k){
                ll s = (32 / len) * k;
                if(invert) s = (32 - s) % 32;
                ll u = x[i + k];
                ll t = mul_pow2(x[i + k + len/2], s);
                x[i+k]       = mod_add(u, t);
                x[i+k+len/2] = mod_sub(u, t);
            }
        }
    }
    if(invert){
        int lg = __builtin_ctz(n);
        for(ll& v : x) v = mul_pow2(v, (32 - lg) % 32);
    }
    return x;
}

ll modpow(ll a, ll e){
    ll r = 1; a %= Q;
    for(; e > 0; e >>= 1, a = a * a % Q) if(e & 1) r = r * a % Q;
    return r;
}

vector<ll> ntt_naive(const vector<ll>& x, bool invert){
    int n = x.size();
    ll w = modpow(2, 32 / n);
    if(invert) w = modpow(w, Q - 2);
    vector<ll> F(n, 0);
    for(int k = 0; k < n; ++k)
        for(int j = 0; j < n; ++j)
            F[k] = (F[k] + x[j] * modpow(w, (ll)k * j % n)) % Q;
    if(invert){
        ll ninv = modpow(n, Q - 2);
        for(ll& v : F) v = v * ninv % Q;
    }
    return F;
}

static const char* verdict(bool ok){ return ok ? "OK  " : "FAIL"; }

int main(){
    bool all_ok = true;

    long bad_mul = 0, bad_add = 0, bad_sub = 0;
    for(ll x = 0; x < Q; ++x)
        for(ll s = 0; s < 32; ++s)
            if(mul_pow2(x, s) != x * modpow(2, s) % Q) ++bad_mul;
    for(ll a = 0; a < Q; a += 7)
        for(ll b = 0; b < Q; ++b){
            if(mod_add(a, b) != (a + b) % Q)     ++bad_add;
            if(mod_sub(a, b) != (a - b + Q) % Q) ++bad_sub;
        }
    all_ok = all_ok && !bad_mul && !bad_add && !bad_sub;
    printf("mul_pow2 (all 65537 x 32)  : %ld mismatches\n", bad_mul);
    printf("mod_add / mod_sub (sampled): %ld / %ld mismatches\n\n", bad_add, bad_sub);

    vector<ll> x = {1, 2, 3, 4, 0, 0, 0, 0};
    vector<ll> F = ntt(x, false);
    printf("ntt{1,2,3,4,0,0,0,0}:");
    for(ll c : F) printf(" %lld", c);
    printf("\n(expect 10 17185 65023 7489 65535 49890 510 56514)\n\n");
    all_ok = all_ok && F == ntt_naive(x, false);

    mt19937 rng(1);
    uniform_int_distribution<ll> val(0, Q - 1), small(-50, 50);
    printf("   N   vs naive   round trip   cyclic convolution\n");
    for(int n : {1, 2, 4, 8, 16, 32}){
        bool ok1 = true, ok2 = true, ok3 = true;
        for(int t = 0; t < 500; ++t){
            vector<ll> a(n);
            for(ll& v : a) v = val(rng);
            ok1 = ok1 && ntt(a, false) == ntt_naive(a, false) && ntt(a, true) == ntt_naive(a, true);
            ok2 = ok2 && ntt(ntt(a, false), true) == a;

            vector<ll> p(n), q(n), direct(n, 0), pm(n), qm(n);
            for(ll& v : p) v = small(rng);
            for(ll& v : q) v = small(rng);
            for(int i = 0; i < n; ++i)
                for(int j = 0; j < n; ++j)
                    direct[(i + j) % n] += p[i] * q[j];
            for(int i = 0; i < n; ++i){ pm[i] = (p[i] + Q) % Q; qm[i] = (q[i] + Q) % Q; }
            vector<ll> P = ntt(pm, false), R = ntt(qm, false);
            for(int i = 0; i < n; ++i) P[i] = P[i] * R[i] % Q;
            vector<ll> c = ntt(P, true);
            for(int i = 0; i < n; ++i){
                ll sgn = c[i] > Q / 2 ? c[i] - Q : c[i];
                ok3 = ok3 && sgn == direct[i];
            }
        }
        all_ok = all_ok && ok1 && ok2 && ok3;
        printf("%4d   %s       %s         %s\n", n, verdict(ok1), verdict(ok2), verdict(ok3));
    }

    printf("\n%s\n", all_ok ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return all_ok ? 0 : 1;
}
