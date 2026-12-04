#include "solver.h"

static int all_hit(int n, uint32_t stride)
{
    cache_flush();

    for (int i = 0; i < n; i++) {
        cache_load((uint32_t)i * stride);
    }

    for (int i = 0; i < n; i++) {
        if (!cache_load((uint32_t)i * stride))
            return 0;
    }

    return 1;
}


static int probe_policy(int E, uint32_t stride, int target)
{
    cache_flush();

    for (int i = 0; i < E; i++) {
        cache_load((uint32_t)i * stride);
    }

    cache_load(0);

    cache_load((uint32_t)E * stride);

    return cache_load((uint32_t)target * stride);
}


void solve(void)
{
    int b = 0;

    cache_flush();
    cache_load(0);

    while (b < 31 && cache_load(1u << b))
        b++;


    uint32_t stride = 1u << (b + 9);

    int E;

    for (E = 1; E <= 16; E++) {
        if (!all_hit(E + 1, stride))
            break;
    }


    int s;

    for (s = 1; s <= 9; s++) {

        uint32_t candidate_stride = 1u << (b + s);

        if (!all_hit(E + 1, candidate_stride))
            break;
    }



    cache_flush();

    cache_store(0);

    int write_allocate = cache_load(0);


    int policy = POLICY_LRU;

    if (E > 1) {

        int possible_lru = 1;
        int possible_fifo = 1;

        for (int trial = 0; trial < 32; trial++) {

            int h0 = probe_policy(E, stride, 0);
            int h1 = probe_policy(E, stride, 1);


            if (h0 != 1 || h1 != 0)
                possible_lru = 0;

            if (h0 != 0 || h1 != 1)
                possible_fifo = 0;

            if (!possible_lru && !possible_fifo)
                break;
        }

        if (possible_lru)
            policy = POLICY_LRU;
        else if (possible_fifo)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }


    report(b, s, E, policy, write_allocate);
}