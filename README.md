<!-- Roll No: MT25047 -->
# PA02: Analysis of Network I/O Primitives
**Roll No:** MT25047  
**Name:** Suman Moond  
**GitHub:** [https://github.com/suman0771/GRS_PA02](https://github.com/suman0771/GRS_PA02)

---

## 🚀 Overview
This project explores and benchmarks various network I/O primitives on Linux, focusing on the reduction of memory copies and CPU overhead. We implement and compare three distinct approaches:

1.  **Standard Baseline (Two-Copy)**: Uses `send()` / `recv()`. Involves a user-space coalesce copy and a user-to-kernel copy.
2.  **Scatter-Gather (One-Copy)**: Uses `sendmsg()` with `struct iovec`. Eliminates the user-space coalesce copy.
3.  **Kernel Bypass (Zero-Copy)**: Uses `MSG_ZEROCOPY`. Avoids user-to-kernel copies by pinning user pages.

---

## 🛠️ Prerequisites
- **OS**: Linux (Kernel 4.14+ required for `MSG_ZEROCOPY`)
- **Tools**: `gcc`, `make`, `perf`, `python3`, `matplotlib`
- **Permissions**: `sudo` access is required for `perf stat` and network namespace setup.

---

## ⚙️ Installation & Build
To compile the server and all client variants (A1, A2, A3), run:
```bash
make
```
This generates the following binaries:
- `MT25047_Part_A_Server`
- `MT25047_Part_A1_Client`
- `MT25047_Part_A2_Client`
- `MT25047_Part_A3_Client`

---

## 🏃 Running Experiments

### 1. Fully Automated Suite (Recommended)
This script runs the entire matrix of 48 configurations (3 implementations × 4 msg sizes × 4 thread counts) and generates the results CSV.
```bash
sudo ./MT25047_Part_C_Experiment_Script.sh
```

### 2. Manual Automated Single Run
Use this helper to quickly test a specific configuration without manual server management.
```bash
# Usage: ./MT25047_Part_C_Single_Run_Automation.sh <A1|A2|A3> <MsgSize> <Threads> <Time>
./MT25047_Part_C_Single_Run_Automation.sh A2 16384 4 10
```

### 3. Network Namespace Isolation
Required to demonstrate transfer between isolated network stacks.
```bash
sudo ./MT25047_Part_C_Namespace_Run.sh
```
**Sample Output:**
```text
Creating namespaces...
Setting up veth pair...
Assigning IP addresses...
Starting Server in ns_server...
Starting Client in ns_client (One-Copy example)...
Throughput: 264.032171 Gbps
Latency: 1.99 us
Cleaning up...
Namespace Run Completed.
```

---

## 📊 Visualization
To generate performance plots based on the experimental data:
```bash
python3 MT25047_Part_D_Plotting.py
```
> [!IMPORTANT]
> In accordance with the demo requirements, the plotting script uses **hardcoded data points** from the primary experiment run to ensure deterministic results during the presentation.

---

## 📂 File Structure
- `Makefile`: Build instructions.
- `MT25047_Part_A_Server.c`: Multithreaded TCP server.
- `MT25047_Part_A[1-3]_Client.c`: The three I/O implementation variants.
- `MT25047_Part_B_Results.csv`: Captured performance metrics.
- `MT25047_Part_C_*.sh`: Automation and namespace scripts.
- `MT25047_Part_D_Plotting.py`: Visualization engine.


