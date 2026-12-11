/*
 * solver.c - Cache Lab Bonus.
 * Probe the mystery cache to recover b, s, E, policy and write_allocate.
 */
#include "solver.h"

static int probe_b(void)
{
    int b = 0;
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;
    return b;
}

/* Load n blocks spaced by stride, then re-read them; return 1 if any miss. */
static int overflow(int n, uint32_t stride)
{
    int k, any = 0;
    cache_flush();
    for (k = 0; k < n; k++)
        cache_load((uint32_t)k * stride);
    for (k = 0; k < n; k++)
        if (!cache_load((uint32_t)k * stride))
            any = 1;
    return any;
}

static int probe_E(int b)
{
    uint32_t stride = 1u << (b + 9);
    int n;
    for (n = 1; n <= 17; n++)
        if (overflow(n, stride))
            return n - 1;
    return 16;
}

static int probe_s(int b, int E)
{
    int cand;
    for (cand = 1; cand <= 9; cand++)
        if (overflow(E + 1, 1u << (b + cand)))
            return cand;
    return 9;
}

static int probe_wa(void)
{
    cache_flush();
    cache_store(0);
    return cache_load(0);
}

static int probe_policy(int b, int s, int E)
{
    uint32_t stride = 1u << (b + s);
    int trial, k;
    int kept1 = 0, evicted1 = 0, kept0 = 0, evicted0 = 0;
    if (E == 1)
        return POLICY_LRU;
    for (trial = 0; trial < 200; trial++) {
        cache_flush();
        for (k = 0; k < E; k++)
            cache_load((uint32_t)k * stride);
        cache_load(0);
        cache_load((uint32_t)E * stride);
        if (trial % 2 == 0) {
            if (cache_load(stride))
                kept1++;
            else
                evicted1++;
        } else {
            if (cache_load(0))
                kept0++;
            else
                evicted0++;
        }
    }
    if (evicted1 == 100 && kept0 == 100)
        return POLICY_LRU;
    if (kept1 == 100 && evicted0 == 100)
        return POLICY_FIFO;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b = probe_b();
    int E = probe_E(b);
    int s = probe_s(b, E);
    int wa = probe_wa();
    int policy = probe_policy(b, s, E);
    report(b, s, E, policy, wa);
}