// smog_common.hpp -- C++ translation of the instructor's smog_common.h (v1.1).
// Same maths, same order of operations, so results match the reference.
// Study this file to see WHAT the inputs are; for submission use the
// instructor's original header unchanged (the spec forbids editing it).
//
// KEY IDEAS
//  * Domain is 120 km x 120 km, n x n cells, dx = 120000/n metres.
//  * i = x (west->east), j = y (south->north), both 1..n.
//  * A field is (n+2)*(n+2) doubles: the extra ring is the "ghost" boundary.
//    Cell (i,j) lives at C[j*(n+2) + i]  (x is the contiguous direction).
//  * Ghost ring: west/south/north = 40 ug/m3, east = east_inflow(h).
#pragma once
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstddef>

constexpr double L_DOMAIN = 120000.0;  // domain side, m
constexpr double KDIFF    = 50.0;      // eddy diffusivity, m^2/s
constexpr double LAMBDA   = 1.0e-5;    // decay rate, 1/s
constexpr double UMAX     = 3.0;       // bound on |u|,|v|, m/s
constexpr int    HOURS    = 48;
constexpr int    NDIST    = 9;         // 3 x 3 districts
constexpr double CBG      = 40.0;      // background PM2.5, ug/m^3
constexpr double TAU1     = 150.0;     // threshold 1
constexpr double TAU2     = 250.0;     // threshold 2
constexpr double BAND     = 1.0e-6;    // "borderline" band around a threshold
constexpr double PI       = 3.14159265358979323846;

// Grid size and time-stepping, computed ONCE by make_grid(n). Don't recompute.
struct Grid {
    int n;               // cells per side
    double dx, dt;       // cell size (m), time step (s)
    int steps_per_hour;  // dt * steps_per_hour == 3600
};

// Hourly statistics for one (member, hour).
struct Stats {
    double dsum[NDIST];  // sum of C per district (turned into a mean when printed)
    double dmax[NDIST];  // max of C per district
    double expo;         // sum of population*C
    long   exc[2];       // cells with C > 150, C > 250
    long   border[2];    // cells within BAND of 150 / 250
};

// Largest stable dt that splits one hour into an integer number of steps.
inline Grid make_grid(int n) {
    Grid g; g.n = n; g.dx = L_DOMAIN / n;
    double dtmax = 0.9 / ((2.0 * UMAX) / g.dx + 4.0 * KDIFF / (g.dx * g.dx));
    g.steps_per_hour = (int)std::ceil(3600.0 / dtmax - 1e-9);
    g.dt = 3600.0 / g.steps_per_hour;
    return g;
}

// Uniform wind (same at every cell) for ensemble member m during hour h.
inline void wind(int m, int h, double &u, double &v) {
    double th = 0.35 * h + 0.6 * std::sin(0.21 * h) + 0.17 * m;
    double sp = 1.6 + 1.2 * std::sin(0.13 * h + 0.5 * m);
    u = sp * std::cos(th);
    v = sp * std::sin(th);
}

// Emission rate (ug/m^3/s) at a cell CENTRE (x,y) during hour h.
inline double emission(double x, double y, int h) {
    double di = 0.6 + 0.4 * std::sin(2.0 * PI * ((h % 24) - 6) / 24.0); // daily traffic cycle
    double cx = x - 60000.0, cy = y - 60000.0, r = std::sqrt(cx * cx + cy * cy);
    double s = 8.0e-3 * di * std::exp(-r * r / (2.0 * 12000.0 * 12000.0));       // urban area
    s += 6.0e-2 * di * std::exp(-std::pow((r - 15000.0) / 800.0, 2));            // ring road
    s += 4.0e-2 * di * std::exp(-std::pow((y - 60000.0) / 600.0, 2));            // E-W artery
    s += 4.0e-2 * di * std::exp(-std::pow((x - 55000.0) / 600.0, 2));            // N-S artery
    s += 6.0e-2 * std::exp(-((x - 85000.0) * (x - 85000.0) +
                             (y - 30000.0) * (y - 30000.0)) / (2.0 * 3000.0 * 3000.0)); // kilns
    return s;
}

// Smoke entering through the east edge (60..200 ug/m^3), same along the edge.
inline double east_inflow(int h) {
    return 60.0 + 70.0 * (1.0 + std::cos(2.0 * PI * (h - 2) / 24.0));
}

// Relative population weight (1 in countryside, 21 at the centre).
inline double population(double x, double y) {
    double cx = x - 60000.0, cy = y - 60000.0;
    return 1.0 + 20.0 * std::exp(-(cx * cx + cy * cy) / (2.0 * 12000.0 * 12000.0));
}

// District 0..8 of 1-based cell (i,j): a 3x3 split, row-major from south-west.
inline int district(int i, int j, int n) {
    return ((j - 1) * 3 / n) * 3 + ((i - 1) * 3 / n);
}

// Fill the source array S for local rows 1..nloc (global row of local row jl is j0+jl-1).
// For the serial code: nloc = n, j0 = 1.
inline void fill_source(double *S, int n, int nloc, int j0, double dx, int h) {
    int w = n + 2;
    for (int jl = 1; jl <= nloc; jl++)
        for (int i = 1; i <= n; i++)
            S[(std::size_t)jl * w + i] = emission((i - 0.5) * dx, (j0 + jl - 1 - 0.5) * dx, h);
}

inline void stats_zero(Stats *st) { std::memset(st, 0, sizeof *st); }

// Accumulate the hourly statistics from the end-of-hour field C.
inline void accum_stats(const double *C, int n, int nloc, int j0, double dx, Stats *st) {
    int w = n + 2;
    for (int jl = 1; jl <= nloc; jl++) {
        int j = j0 + jl - 1;
        for (int i = 1; i <= n; i++) {
            double c = C[(std::size_t)jl * w + i];
            int d = district(i, j, n);
            st->dsum[d] += c;
            if (c > st->dmax[d]) st->dmax[d] = c;
            st->expo += population((i - 0.5) * dx, (j - 0.5) * dx) * c;
            st->exc[0] += (c > TAU1);
            st->exc[1] += (c > TAU2);
            st->border[0] += (std::fabs(c - TAU1) < BAND);
            st->border[1] += (std::fabs(c - TAU2) < BAND);
        }
    }
}

// Turn sums into means / exposure and print ONE output line for (member m, hour label h).
inline void write_stats(std::FILE *f, int m, int h, const Stats *st, int n, double dx) {
    static int cached_n = -1; static double popsum = 0.0; static double cnt[NDIST];
    if (cached_n != n) {  // constants: computed once per grid size
        popsum = 0.0; cached_n = n;
        for (int d = 0; d < NDIST; d++) cnt[d] = 0.0;
        for (int j = 1; j <= n; j++) for (int i = 1; i <= n; i++) {
            popsum += population((i - 0.5) * dx, (j - 0.5) * dx);
            cnt[district(i, j, n)] += 1.0;
        }
    }
    std::fprintf(f, "%d %d", m, h);
    for (int d = 0; d < NDIST; d++) std::fprintf(f, " %.12e", st->dsum[d] / cnt[d]);
    for (int d = 0; d < NDIST; d++) std::fprintf(f, " %.12e", st->dmax[d]);
    std::fprintf(f, " %.12e %ld %ld %ld %ld\n", st->expo / popsum, st->exc[0], st->exc[1],
                 st->border[0], st->border[1]);
}

// Write the boundary ring. West/south/north = 40, east = inflow. Held for the whole hour.
// Serial: nloc = n, has_south = has_north = true.
inline void set_ghosts(double *C, int n, int nloc, bool has_south, bool has_north, int h) {
    int w = n + 2; double ce = east_inflow(h);
    for (int jl = 0; jl <= nloc + 1; jl++) { C[(std::size_t)jl * w] = CBG; C[(std::size_t)jl * w + n + 1] = ce; }
    if (has_south) for (int i = 0; i <= n + 1; i++) C[i] = CBG;
    if (has_north) for (int i = 0; i <= n + 1; i++) C[(std::size_t)(nloc + 1) * w + i] = CBG;
    if (has_south) C[n + 1] = ce;
    if (has_north) C[(std::size_t)(nloc + 1) * w + n + 1] = ce;
}
