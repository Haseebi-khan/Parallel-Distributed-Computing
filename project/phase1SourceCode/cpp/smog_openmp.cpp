// smog_serial.cpp -- THE PART YOU MUST WRITE: serial baseline (Phase 1).
// Build: g++ -O2 -std=c++17 -o smog_serial smog_serial.cpp
// Run:   ./smog_serial 120 32 threads(add) mine_S.txt && python3 compare.py ref_S_n120_M32.txt mine_S.txt
//        ./smog_serial 480 4 threads(add) mine_M.txt && python3 compare.py ref_M_n480_M4.txt  mine_M.txt
//
// What we are simulating: PM2.5 smoke concentration C on a grid, evolving by
//   dC/dt = diffusion - wind transport (upwind) - decay + emissions
// for an ENSEMBLE of M members (each has a different wind), 48 hours each.

// OPENMP  Parallel PROGRAM

#include "smog_common.hpp"
#include <vector>
#include <cstdlib>
#include <utility>
#include <omp.h>

using namespace std;

int main(int argc, char **argv) 
{   // increment 1 in argc for threads
    if (argc < 5)
    {
        fprintf(stderr, "usage: %s n M threads outfile\n", argv[0]);
        return 2;
    }
    const int n = atoi(argv[1]);        // grid size: 120 (S), 480 (M), 1200 (L), 2400 (XL)
    const int M = atoi(argv[2]);        // number of ensemble members
    const int p = atoi(argv[3]);        // threads
    FILE *out = fopen(argv[4], "w");
    if (!out)
    {
        perror("outfile");
        return 2;
    }

    const Grid g = make_grid(n);             // dx, dt, steps_per_hour: DON'T recompute these
    const int w = n + 2;
    const size_t N2 = (size_t)w * w;
    auto AT = [w](int i, int j) { return (size_t)j * w + i; };  // i = x, j = y

    
    vector<int> exceedMap(N2, 0);       // how many members' 48 h peak > 250, per cell
    vector<Stats> allStats((size_t)M * HOURS);
    


    double starttime = omp_get_wtime();

    #pragma omp parallel num_threads(p)
    {
        // make this private which are shared memory locations
        vector<double> bufA(N2), bufB(N2), S(N2, 0.0), peak(N2);
        

        // Dynamically assigns 1 iterations.
        #pragma omp for schedule(dynamic, 1)
        for (int m = 0; m < M; m++) 
        {
            // 1. Fresh start: everything (ghosts included) = 40; peak = 0.
            fill(bufA.begin(), bufA.end(), CBG);
            fill(bufB.begin(), bufB.end(), CBG);
            fill(peak.begin(), peak.end(), 0.0);
            double *C = bufA.data(), *Cn = bufB.data();   // old / new (double buffering)

            for (int h = 0; h < HOURS; h++) 
            {
                // 2. Per-hour setup: wind, emissions, boundary ring (BOTH buffers).
                double u, v; wind(m, h, u, v);
                fill_source(S.data(), n, n, 1, g.dx, h);
                set_ghosts(C,  n, n, true, true, h);
                set_ghosts(Cn, n, n, true, true, h);

                // 3. Time steps with wind/source/ghosts held constant for the hour.
                for (int s = 0; s < g.steps_per_hour; s++) 
                {
                    for (int j = 1; j <= n; j++) 
                    {
                        for (int i = 1; i <= n; i++) 
                        {
                            double c = C[AT(i, j)];
                            // diffusion (5-point Laplacian)
                            double D = KDIFF * (C[AT(i+1,j)] + C[AT(i-1,j)] + C[AT(i,j+1)] + C[AT(i,j-1)] - 4.0*c)
                                    / (g.dx * g.dx);
                            // upwind advection: look at the neighbour the wind comes FROM
                            double Ax = u > 0 ? u * (c - C[AT(i-1,j)]) / g.dx
                                            : u * (C[AT(i+1,j)] - c) / g.dx;
                            double Ay = v > 0 ? v * (c - C[AT(i,j-1)]) / g.dx
                                            : v * (C[AT(i,j+1)] - c) / g.dx;
                            Cn[AT(i, j)] = c + g.dt * (D - Ax - Ay - LAMBDA * c + S[AT(i, j)]);
                        }
                    }
                    swap(C, Cn);            // new becomes old; ghosts untouched
                }

                // 4. End-of-hour statistics, labelled h+1 (1..48).
                Stats &st = allStats[(size_t)m * HOURS + h];
                stats_zero(&st);
                accum_stats(C, n, n, 1, g.dx, &st);

                // 5. 48 h peak uses ONLY these end-of-hour fields (not every step).
                for (int j = 1; j <= n; j++)
                    for (int i = 1; i <= n; i++)
                        if (C[AT(i, j)] > peak[AT(i, j)]) 
                            peak[AT(i, j)] = C[AT(i, j)];
            }
            // 6. After hour 48: add to exceedance map where peak > 250.
            for (int j = 1; j <= n; j++)
                for (int i = 1; i <= n; i++)
                    if (peak[AT(i, j)] > TAU2)
                    {
                        #pragma omp atomic
                        exceedMap[AT(i, j)] += 1;
                    }
        }
    }

    double endtime = omp_get_wtime();

        for (int m = 0; m < M; m++)
        for (int h = 0; h < HOURS; h++)
            write_stats(out, m, h + 1, &allStats[(size_t)m * HOURS + h], n, g.dx);

    long prob_sum = 0;
    // for (int j = 1; j <= n; j++) for (int i = 1; i <= n; i++) prob_sum += exceedMap[AT(i, j)];

    #pragma omp parallel for reduction(+:prob_sum) num_threads(p)
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= n; j++) {
            prob_sum += exceedMap[AT(i, j)];
        }
    }

    fprintf(out, "# prob_sum %ld\n", prob_sum);
    fprintf(stderr, "threads=%d  sim_time=%.3f s\n", p, endtime - starttime);
    fclose(out);
    return 0;
}
