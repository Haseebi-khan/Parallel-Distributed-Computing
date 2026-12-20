// serial baseline

// Build: g++ -O2 -std=c++17 -o smog_serial smog_serial.cpp

// Run:   ./smog_serial 120 32 mine_S.txt && python3 compare.py ref_S_n120_M32.txt mine_S.txt
//        ./smog_serial 480 4  mine_M.txt && python3 compare.py ref_M_n480_M4.txt  mine_M.txt

// 6:00 PM: The wind forecasts for the next 48 hours arrive, and you start running your program.
// 6:00 PM – 7:00 PM (60 minutes): Your code computes the entire 48-hour smog forecast.
// 7:00 PM – 8:00 PM (60 minutes): Left over for human review by officials.
// 8:00 PM: Public advisory (like school closure decisions) is issued.


#include <iostream>
#include <vector>
#include <cmath>

using namespace std;

// K = 50 m²/s
constexpr double KDIFF = 50.0;      // eddy diffusivity, m^2/s
constexpr double LAMBDA = 1.0e-5;    // decay rate, 1/s
// |u|, |v| ≤ 3 m/s
constexpr double UMAX = 3.0;

// background PM2.5, ug/m^3 
constexpr double CBG = 48.0;   // start from 40 then east border to west goes up to 150 to 200   
// 2 days 
constexpr int HOURS = 48;


struct Grid 
{
    int n; // s, m , l, xl       
    double dx, dt;  //dx->(physical width of a single cell in meters> our case 1000meter,  
                    //dt ->(size of one simulation time step in seconds) (hour in sec / steps_per_hour)

    int steps_per_hour; // dt * steps_per_hour or Step / 48 in our case
};

constexpr int NDIST = 9; // 3 x 3 districts 
// +------------+------------+------------+
// | District 6 | District 7 | District 8 |  (North)
// +------------+------------+------------+
// | District 3 | District 4 | District 5 |  (Middle)
// +------------+------------+------------+
// | District 0 | District 1 | District 2 |  (South)
// +------------+------------+------------+

// Hourly statistics for one (member, hour).
struct Stats {
    double dsum[NDIST];  // sum of C per district (turned into a mean when printed)
    double dmax[NDIST];  // max of C per district
    double expo;         // sum of population*C
    long   exc[2];       // cells with C > 150, C > 250
    long   border[2];    // cells within BAND of 150 / 250
};


// Largest stable dt that splits one hour into an integer number of steps.
Grid make_grid(int N, int S, int SH) 
{
    Grid g; 
    g.n = N;
    g.dx = S / N;
    // Δt ≤ 0.9 / ((|u|max + |v|max)/Δx + 4K/Δx²), with |u|, |v| ≤ 3 m/s
    // and K = 50 m²/s
    double dtmax = 0.9 / ((2.0 * UMAX) / g.dx + 4.0 * KDIFF / (g.dx * g.dx));
    g.steps_per_hour = SH / 48;
    // g.steps_per_hour = (int)ceil(3600.0 / dtmax - 1e-9);
    g.dt = 3600.0 / g.steps_per_hour;
    return g;
}

// Uniform wind (same at every cell) for ensemble member m during hour h.
void wind(int m, int h, double &u, double &v) {
    double th = 0.35 * h + 0.6 * sin(0.21 * h) + 0.17 * m;
    double sp = 1.6 + 1.2 * sin(0.13 * h + 0.5 * m);
    u = sp * cos(th);
    v = sp * sin(th);
}

// ======================= synthetic emissions data generation ===================================================================

// Emission rate (ug/m^3/s) at a cell CENTRE (x,y) during hour h.
inline double emission(double x, double y, int h) {
    double di = 0.6 + 0.4 * sin(2.0 * PI * ((h % 24) - 6) / 24.0); // daily traffic cycle
    double cx = x - 60000.0, cy = y - 60000.0, r = sqrt(cx * cx + cy * cy);
    double s = 8.0e-3 * di * exp(-r * r / (2.0 * 12000.0 * 12000.0));       // urban area
    s += 6.0e-2 * di * exp(-pow((r - 15000.0) / 800.0, 2));            // ring road
    s += 4.0e-2 * di * exp(-pow((y - 60000.0) / 600.0, 2));            // E-W artery
    s += 4.0e-2 * di * exp(-pow((x - 55000.0) / 600.0, 2));            // N-S artery
    s += 6.0e-2 * exp(-((x - 85000.0) * (x - 85000.0) +
                             (y - 30000.0) * (y - 30000.0)) / (2.0 * 3000.0 * 3000.0)); // kilns
    return s;
}

// Fill the source array S for local rows 1..nloc (global row of local row jl is j0+jl-1).
// For the serial code: nloc = n, j0 = 1.
inline void fill_source(double *S, int n, int nloc, int j0, double dx, int h) 
{
    int w = n + 2;
    // there is no race condition so just parallize it and it only assign value to to s, S is reference from driver funciton.
    for (int jl = 1; jl <= nloc; jl++)
        for (int i = 1; i <= n; i++)
            S[(size_t)jl * w + i] = emission((i - 0.5) * dx, (j0 + jl - 1 - 0.5) * dx, h);
}

// =============================================================================================================


// Write the boundary ring. West/south/north = 40, east = inflow. Held for the whole hour.
// Serial: nloc = n, has_south = has_north = true.
inline void set_ghosts(double *C, int n, int nloc, bool has_south, bool has_north, int h) 
{
    int w = n + 2; 
    
    // Smoke entering through the east edge (60..200 ug/m^3), same along the edge.
    // East inflow
    double ce = 60.0 + 70.0 * (1.0 + cos(2.0 * PI * (h - 2) / 24.0));
    
    for (int jl = 0; jl <= nloc + 1; jl++) 
    { 
        C[(size_t)jl * w] = CBG; C[(size_t)jl * w + n + 1] = ce; 
    }

    if (has_south) for (int i = 0; i <= n + 1; i++) C[i] = CBG;
    if (has_north) for (int i = 0; i <= n + 1; i++) C[(size_t)(nloc + 1) * w + i] = CBG;
    if (has_south) C[n + 1] = ce;
    if (has_north) C[(size_t)(nloc + 1) * w + n + 1] = ce;
}


#include "smog_common.hpp"
int main(int argc, char **argv) 
{
    if (argc < 6) 
    { 
        fprintf(stderr, "usage: %s->(Executation File), n->(Grid), m->(Ensembel=>(Average of Multiple runs)), \
            s->(Grid Space), sh->steps for hours, ExecutableFile\n", argv[0]); 
        
        return 2; 
    }

    // grid size: 120 (S), 480 (M), 1200 (L), 2400 (XL)
    const int n = atoi(argv[1]);        
    
    // number of ensemble members
    const int M = atoi(argv[2]);        

    // Grid Space Given
    const int s = atoi(argv[3]);

    // Steps for hours 48
    const int sh = atoi(argv[4]);

    // https://en.cppreference.com/cpp/io/c/fopen
    // std::FILE* fopen( const char* filename, const char* mode );

    FILE *out = fopen(argv[5], "w");
    if (!out)
    { 
        perror("File opening failed"); 
        return 2; 
    }
    
    const Grid g = make_grid(n, s, sh);

    const int padded_w = n + 2;
    const size_t N2 = (size_t)padded_w * padded_w;

    // LAMBDA Func to select 1D value in grid 
    auto AT = [padded_w](int i, int j) { return (size_t)j * padded_w + i; };  // i = x, j = y

    
    // the reason i choose the vector data struct is cuda calculation in future 
    vector<double> bufA(N2); // current timestep 
    vector<double> bufB(N2); // next timestep
    vector<double> S(N2, 0.0); // Emission sources
    vector<double> peak(N2); // PM2.5 tracker

    vector<int> exceedMap(N2, 0);       // how many members' 48 h peak > 250, per cell
    
    // number of ensemble 0 to M 
    for (int m = 0; m < M; m++) 
    {
        // std::vector<int> v
        // std::fill(v.begin(), v.end(), 8);
        // 8 8 8 8 8 8 8 8 8

        // 1. Fresh start: everything CBG = 40; peak = 0.
        fill(bufA.begin(), bufA.end(), CBG);
        fill(bufB.begin(), bufB.end(), CBG);
        fill(peak.begin(), peak.end(), 0.0);

        // for every ensemble fill grid and create buffer
        double *C = bufA.data();   // old (double buffering)
        double *Cn = bufB.data();   // new (double buffering)

        for (int h = 0; h < HOURS; h++) 
        {
            // Per-hour setup: wind, emissions, boundary ring for both c cn.
            double u, v; 
            wind(m, h, u, v);
            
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

                        // D = $\frac{K(C_{i+1,j}+C_{i-1,j}+C_{i,j+1}+C_{i,j-1}-4C_{i,j})}{\Delta x^2}$
                        double D = KDIFF * (C[AT(i+1,j)] + C[AT(i-1,j)] + C[AT(i,j+1)] + C[AT(i,j-1)] - 4.0*c)
                                   / (g.dx * g.dx);
                        // Advection: how the wind u->x, v->y
                        // upwind advection: look at the neighbour the wind comes FROM
                        double Ax; 
                        double Ay; 
                        if(u > 0)
                        {
                            Ax = u * (c - C[AT(i-1,j)]) / g.dx;
                        }
                        else
                        {
                            Ax = u * (C[AT(i+1,j)] - c) / g.dx;
                        }

                        if (v > 0) 
                        {
                            Ay = v * (c - C[AT(i,j-1)]) / g.dx;
                        }
                        else
                        {
                            Ay = v * (C[AT(i,j+1)] - c) / g.dx;
                        }
                        
                        // S: new PM2.5 emissions added to cell $(i, j)$ during the current hour (traffic).
                        
                        double diffusionDecayCSource = (D - Ax - Ay - LAMBDA * c + S[AT(i, j)]);
                        
                        // Next Time Step
                        Cn[AT(i, j)] = c + g.dt * diffusionDecayCSource;
                    }
                }

                swap(C, Cn);            // new becomes old; ghosts untouched
            }

            // 4. End-of-hour statistics, labelled h+1 (1..48).
            Stats st; 
            stats_zero(&st);
            accum_stats(C, n, n, 1, g.dx, &st);
            write_stats(out, m, h + 1, &st, n, g.dx);

            // 5. 48 h peak uses ONLY these end-of-hour fields (not every step).
            for (int j = 1; j <= n; j++)
                for (int i = 1; i <= n; i++)
                    if (C[AT(i, j)] > peak[AT(i, j)]) 
                        peak[AT(i, j)] = C[AT(i, j)];
        }
        // 6. After hour 48: add to exceedance map where peak > 250.
        for (int j = 1; j <= n; j++)
            for (int i = 1; i <= n; i++)
                exceedMap[AT(i, j)] += (peak[AT(i, j)] > TAU2);
    }

    long prob_sum = 0;
    // for (int j = 1; j <= n; j++) for (int i = 1; i <= n; i++) prob_sum += exceedMap[AT(i, j)];

    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= n; j++) {
            prob_sum += exceedMap[AT(i, j)];
        }
    }

    fprintf(out, "# prob_sum %ld\n", prob_sum);
    fclose(out);

    return 0;
}
