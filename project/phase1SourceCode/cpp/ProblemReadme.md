# CCP: SmogCast — A 48-Hour Smog Forecast for Lahore

## Problem Statement

The team must build a parallel smog-dispersion forecasting system for a **120 km × 120 km region around Lahore**. The objective is to determine which grid resolution, ensemble size, and computing platform can deliver a defensible 48-hour PM2.5 forecast within a strict **60-minute execution window**.

The client is a fictional city air-quality cell, and all input data are generated using an instructor-supplied synthetic data generator.

## 1. Scenario

Wind forecasts for the next 48 hours arrive at **6:00 PM**. The air-quality cell must issue a public advisory by **8:00 PM**, including recommendations on whether schools in each district should close.

The complete forecasting process, including simulation, post-processing, and output generation, must finish within **60 minutes**, leaving the remaining hour for human review and decision-making.

An additional challenge is that smog from crop burning enters the region through its eastern boundary. Therefore, boundary inflow must be incorporated into the simulation.

## 2. Stakeholders and Their Requirements

| Stakeholder | Requirements | Conflicting Interests |
|:---|:---|:---|
| **Air-quality cell (client)** | A timely, defensible advisory with clearly stated uncertainty. | Budget limitations on ensemble size and grid resolution. |
| **School Education Department** | A yes/no school-closure recommendation for each district by 8:00 PM. False alarms result in unnecessary lost school days. | Health authorities prefer precautionary decisions. |
| **Hospitals and Health Department** | Early warnings and identification of pollution hotspots near clinics and schools. | Coarse grid resolutions can obscure localized hotspots. |
| **Citizens (public app)** | Simple, transparent maps and reliable information without misleading all-clear warnings. | Officials may prefer communicating a single overall pollution figure. |
| **Industry, brick kilns, and traffic police** | Emission restrictions should be imposed only when supported by sufficient evidence. | Precautionary restrictions may affect operations. |
| **University Computing Center** | Computing resources must remain within a fair-share node-hour allocation. GPU access is guaranteed for only 30 minutes of the available window. | Higher resolution and larger ensemble sizes increase computational costs. |

## 3. Computational Model

The PM2.5 concentration field, represented by \(C(x,y,t)\), follows a two-dimensional advection-diffusion equation with a decay coefficient \(\lambda\) and emission sources \(S\).

Students are provided with the discrete numerical update equation. **No PDE derivation is required.**

Each simulation step updates every grid cell using its four neighboring cells through a **five-point stencil**, incorporating first-order upwind advection.

### 3.1 Numerical Stability

The time step is constrained by the following stability condition:

\[
\Delta t \leq
\frac{0.9}{
\frac{|u|_{\max}+|v|_{\max}}{\Delta x}
+
\frac{4K}{\Delta x^2}
}
\]

Where:

- \(\Delta t\): Simulation time step.
- \(\Delta x\): Grid spacing.
- \(|u|_{\max}\): Maximum horizontal wind velocity.
- \(|v|_{\max}\): Maximum vertical wind velocity.
- \(K\): Diffusion coefficient.

The simulation parameters are:

- Maximum wind velocity components: \(|u|, |v| \leq 3\text{ m/s}\).
- Diffusion coefficient: \(K = 50\text{ m}^2/\text{s}\).
- Stability safety factor: \(0.9\).

The time step must be rounded down to ensure that an integer number of simulation steps fills each simulated hour.

### 3.2 Hourly Output and Post-processing

At the end of every simulated hour, the program must calculate:

1. Mean PM2.5 concentration for each district.
2. Maximum PM2.5 concentration for each district.
3. Population-weighted pollution exposure.
4. Number of grid cells exceeding each specified pollution threshold.
5. The top 20 pollution hotspot cells.

These statistics provide the information needed to generate district-level advisories and identify areas requiring immediate attention.

## 4. Data and Problem Sizes

The assignment defines four computational tiers with different spatial resolutions.

| Tier | Grid Spacing | Grid Dimensions | Steps (48 Hours) | Cell Updates per Ensemble Member | One Field (Double) |
|:---|---:|---:|---:|---:|---:|
| **S (Development)** | 1 km | 120 × 120 | 1,200 | \(1.7 \times 10^7\) | 0.1 MB |
| **M** | 250 m | 480 × 480 | 5,232 | \(1.2 \times 10^9\) | 1.8 MB |
| **L** | 100 m | 1,200 × 1,200 | 15,360 | \(2.2 \times 10^{10}\) | 11.5 MB |
| **XL** | 50 m | 2,400 × 2,400 | 38,400 | \(2.2 \times 10^{11}\) | 46 MB |

**Important computational consideration:**

Halving the grid spacing from 100 m to 50 m increases the computational workload by approximately **10 times rather than 4 times**.

This happens because reducing the grid spacing also decreases the maximum stable time step, requiring significantly more simulation steps.

## 5. Main Objective

The team must evaluate the trade-offs between:

- Spatial resolution.
- Ensemble size and forecast uncertainty.
- Computational execution time.
- CPU and GPU performance.
- Memory consumption.
- Parallel scalability.
- Forecast accuracy and reliability.

The final solution must identify a computational configuration capable of producing a defensible 48-hour PM2.5 forecast within the **60-minute execution window**.

---

**Note:** The supplied problem statement ends with the incomplete sentence "The generator supplies e...". The remaining generator specifications and input-data requirements must be added from the original assignment document. No missing requirements have been assumed or invented.