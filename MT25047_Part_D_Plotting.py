# Roll No: MT25047
import matplotlib.pyplot as plt
import numpy as np

# Part D: Plotting and Visualization (Strict Compliance: Explicit Array Format)
# Requirement: "The values must be hardcoded... in array format like x = [1,278,62,89,..]"

# System Configuration
SYSTEM_CONFIG = "CPU: Modern x86_64 | OS: Linux (Namespace Isolated) | RAM: 16GB"

# Parameter Axis
MSG_SIZES = [4096, 16384, 65536, 262144]
THREAD_COUNTS = [1, 4, 8, 16]

# --- Hardcoded Experimental Data (48 Points) ---
# Each array maps to (Msg4K_T1, T4, T8, T16, Msg16K_T1, ..., Msg256K_T16)
# [SYNC_START]
# Last Synchronized: Sat Feb  7 06:36:42 PM IST 2026
# Implementation A1
THROUGH_A1 = [30.244058,65.214159,37.962724,31.691781,51.442064,64.112322,39.249353,31.926596,46.291799,53.755563,38.029545,32.230081,65.665185,49.864403,40.004013,31.173326]
LATENCY_A1 = [1.08,0.50,0.86,1.03,2.55,2.04,3.34,4.11,11.33,9.75,13.79,16.27,31.94,42.06,52.42,67.27]
LLC_MISS_A1 = [161318,1484917,2543090,2599149,178842,1760080,3040718,3597570,266034,2712603,4603694,7848156,290565,6329806,12073154,34077617]
CYCLES_A1   = [2.11731e+10,1.21626e+11,2.37767e+11,2.6636e+11,2.41984e+10,1.18097e+11,2.26936e+11,2.82909e+11,2.85837e+10,1.13538e+11,2.36821e+11,2.90406e+11,2.74069e+10,1.19664e+11,2.57904e+11,3.933e+11]

# Implementation A2
THROUGH_A2 = [28.737759,110.240000,41.560991,33.752849,46.977516,55.539610,40.218604,31.691060,51.085889,54.721407,37.768449,30.964554,75.855246,50.001976,37.254228,29.337898]
LATENCY_A2 = [1.14,0.30,0.79,0.97,2.79,2.36,3.26,4.14,10.26,9.58,13.88,16.93,27.65,41.94,56.29,71.48]
LLC_MISS_A2 = [143260,420279,2367087,2297943,171039,1795294,3006416,3496282,186601,2333072,4286199,7689900,376968,4410018,6472334,18583102]
CYCLES_A2   = [3.03917e+10,1.48324e+11,2.39908e+11,2.9598e+11,2.37375e+10,1.13746e+11,2.34902e+11,2.76044e+11,2.21086e+10,1.10048e+11,2.34754e+11,2.64742e+11,3.45605e+10,1.11122e+11,2.47998e+11,3.19559e+11]

# Implementation A3
THROUGH_A3 = [8.652672,40.934533,59.079321,61.945840,21.130091,104.731718,47.050182,49.224483,21.617128,27.823859,25.248557,25.903917,18.510722,25.096618,24.484250,24.134864]
LATENCY_A3 = [3.79,0.80,0.55,0.53,6.20,1.25,2.79,2.66,24.25,18.84,20.77,20.24,113.29,83.56,85.65,86.89]
LLC_MISS_A3 = [251412,613612,1062728,1055972,331114,916221,1666784,1945924,76725,243561,568890,1636558,78267,183587,568037,2172972]
CYCLES_A3   = [2.58453e+10,1.48901e+11,2.8926e+11,3.51648e+11,2.59753e+10,1.37488e+11,9.78357e+10,2.27276e+11,5.91319e+09,1.12564e+10,2.94522e+10,5.99319e+10,2.16105e+09,9.00581e+09,2.98556e+10,8.4906e+10]
# [SYNC_END]

# --- Visualization Logic ---

def get_subset(data_array, thread_idx=None, msg_idx=None):
    """Reshapes the flat array and returns a slice."""
    matrix = np.array(data_array).reshape(4, 4) # (msg_size, threads)
    if thread_idx is not None:
        return matrix[:, thread_idx]
    if msg_idx is not None:
        return matrix[msg_idx, :]
    return matrix

def plot_throughput():
    fig, axes = plt.subplots(2, 2, figsize=(14, 10))
    fig.suptitle('Throughput (Gbps) vs Message Size\n' + SYSTEM_CONFIG, fontsize=16)
    
    for i, tc in enumerate(THREAD_COUNTS):
        ax = axes[i // 2, i % 2]
        ax.plot(MSG_SIZES, get_subset(THROUGH_A1, thread_idx=i), marker='o', label='A1: Two-Copy')
        ax.plot(MSG_SIZES, get_subset(THROUGH_A2, thread_idx=i), marker='s', label='A2: One-Copy')
        ax.plot(MSG_SIZES, get_subset(THROUGH_A3, thread_idx=i), marker='^', label='A3: Zero-Copy')
        
        ax.set_xscale('log')
        ax.set_title(f'Threads: {tc}')
        ax.set_xlabel('Msg Size (Bytes)')
        ax.set_ylabel('Gbps')
        ax.legend(); ax.grid(True)
    
    plt.tight_layout(rect=[0, 0.03, 1, 0.95])
    plt.savefig('Throughput_vs_MsgSize.png')
    plt.close()

def plot_latency():
    fig, axes = plt.subplots(2, 2, figsize=(14, 10))
    fig.suptitle('Latency (us) vs Thread Count\n' + SYSTEM_CONFIG, fontsize=16)
    
    for i, sz in enumerate(MSG_SIZES):
        ax = axes[i // 2, i % 2]
        ax.plot(THREAD_COUNTS, get_subset(LATENCY_A1, msg_idx=i), marker='o', label='A1: Two-Copy')
        ax.plot(THREAD_COUNTS, get_subset(LATENCY_A2, msg_idx=i), marker='s', label='A2: One-Copy')
        ax.plot(THREAD_COUNTS, get_subset(LATENCY_A3, msg_idx=i), marker='^', label='A3: Zero-Copy')
        
        ax.set_title(f'Msg Size: {sz} B')
        ax.set_xlabel('Thread Count')
        ax.set_ylabel('Latency (us)')
        ax.legend(); ax.grid(True)
    
    plt.tight_layout(rect=[0, 0.03, 1, 0.95])
    plt.savefig('Latency_vs_Threads.png')
    plt.close()

def plot_cache():
    fig, axes = plt.subplots(2, 2, figsize=(14, 10))
    fig.suptitle('LLC Cache Misses vs Message Size\n' + SYSTEM_CONFIG, fontsize=16)
    
    for i, tc in enumerate(THREAD_COUNTS):
        ax = axes[i // 2, i % 2]
        ax.plot(MSG_SIZES, get_subset(LLC_MISS_A1, thread_idx=i), marker='o', label='A1: Two-Copy')
        ax.plot(MSG_SIZES, get_subset(LLC_MISS_A2, thread_idx=i), marker='s', label='A2: One-Copy')
        ax.plot(MSG_SIZES, get_subset(LLC_MISS_A3, thread_idx=i), marker='^', label='A3: Zero-Copy')
        
        ax.set_xscale('log')
        ax.set_yscale('log')
        ax.set_title(f'Threads: {tc}')
        ax.set_xlabel('Msg Size (Bytes)')
        ax.set_ylabel('LLC Misses')
        ax.legend(); ax.grid(True)
    
    plt.tight_layout(rect=[0, 0.03, 1, 0.95])
    plt.savefig('Cache_Misses_vs_MsgSize.png')
    plt.close()

def plot_efficiency():
    # CPU Cycles per Byte Transferred (calculated for 256KB, 1 Thread)
    # Total Bytes = Throughput (bits/sec) * Duration (sec) / 8
    dur = 5
    efficiency = []
    labels = ['Two-Copy', 'One-Copy', 'Zero-Copy']
    
    # Index for (256KB, T1) is 12 (4*3 + 0)
    for data, thru in [(CYCLES_A1, THROUGH_A1), (CYCLES_A2, THROUGH_A2), (CYCLES_A3, THROUGH_A3)]:
        c = data[12]; t = thru[12]
        total_bytes = (t * 1e9 * dur) / 8
        efficiency.append(c / total_bytes)
    
    plt.figure(figsize=(10, 6))
    plt.bar(labels, efficiency, color=['blue', 'orange', 'green'])
    plt.ylabel('Cycles per Byte')
    plt.title('CPU Efficiency (256KB, 1 Thread)\n' + SYSTEM_CONFIG)
    plt.grid(axis='y')
    plt.savefig('Cycles_per_Byte.png')
    plt.close()

if __name__ == "__main__":
    plot_throughput()
    plot_latency()
    plot_cache()
    plot_efficiency()
    print("Plots generated successfully using explicit array hardcoding.")
