#!/bin/bash
# Roll No: MT25047
# Part C: Automated Experiment Script

PORT=9090
DURATION=5
RESULTS_CSV="MT25047_Part_B_Results.csv"
PLOT_SCRIPT="MT25047_Part_D_Plotting.py"

# Clean and Build
RESULTS_DIR="raw_results"
mkdir -p "$RESULTS_DIR"

make clean
make

# Header for CSV
echo "Implementation,MessageSize,Threads,Throughput_Gbps,Latency_us,Cycles,L1_Misses,LLC_Misses,ContextSwitches" > "$RESULTS_CSV"

# POSIX-compliant iteration
MSG_SIZES="4096 16384 65536 262144"
THREAD_COUNTS="1 4 8 16"
IMPLEMENTATIONS="A1 A2 A3"

for i in $IMPLEMENTATIONS; do
    BINARY="./MT25047_Part_${i}_Client"
    for sz in $MSG_SIZES; do
        for tc in $THREAD_COUNTS; do
            echo "Running: $i, Msg: $sz, Threads: $tc"
            
            # Robust Port Cleanup
            if command -v fuser >/dev/null 2>&1; then
                fuser -k $PORT/tcp 2>/dev/null
            fi
            killall -9 MT25047_Part_A_Server 2>/dev/null
            sleep 1
            
            # Start Server
            ./MT25047_Part_A_Server $PORT &
            SERVER_PID=$!
            sleep 1
            
            # Run experiment with perf
            PERF_OUT="$RESULTS_DIR/perf_${i}_${sz}_${tc}.txt"
            APP_OUT="$RESULTS_DIR/app_${i}_${sz}_${tc}.txt"
            
            perf stat -o "$PERF_OUT" -e cycles,L1-dcache-load-misses,LLC-load-misses,context-switches "$BINARY" 127.0.0.1 $PORT "$sz" "$tc" $DURATION > "$APP_OUT" 2>&1
            
            # Extract Metrics
            THROUGHPUT=$(grep "Throughput:" "$APP_OUT" | awk '{print $2}' | tail -n 1)
            LATENCY=$(grep "Latency:" "$APP_OUT" | awk '{print $2}' | tail -n 1)
            
            CYCLES=$(grep "cycles" "$PERF_OUT" | awk '{print $1}' | tr -d ',' | grep -v "<not" | awk '{sum+=$1} END {print sum + 0}')
            L1_MISSES=$(grep "L1-dcache-load-misses" "$PERF_OUT" | awk '{print $1}' | tr -d ',' | grep -v "<not" | awk '{sum+=$1} END {print sum + 0}')
            LLC_MISSES=$(grep "LLC-load-misses" "$PERF_OUT" | awk '{print $1}' | tr -d ',' | grep -v "<not" | awk '{sum+=$1} END {print sum + 0}')
            CS=$(grep "context-switches" "$PERF_OUT" | awk '{print $1}' | tr -d ',' | grep -v "<not" | awk '{sum+=$1} END {print sum + 0}')
            
            # Append to CSV
            echo "$i,$sz,$tc,$THROUGHPUT,$LATENCY,$CYCLES,$L1_MISSES,$LLC_MISSES,$CS" >> "$RESULTS_CSV"
            
            kill "$SERVER_PID" 2>/dev/null
            wait "$SERVER_PID" 2>/dev/null
            sleep 1
        done
    done
done

echo "Experiments completed. Results stored in $RESULTS_CSV"

# --- AUTOMATIC DATA SYNC ---
echo "Synchronizing data to $PLOT_SCRIPT..."

get_csv_col() {
    # impl=$1, col_idx=$2
    # This reads the CSV and returns a comma-separated list of values for a specific implementation
    grep "^$1," "$RESULTS_CSV" | cut -d',' -f"$2" | paste -sd "," -
}

TIMESTAMP=$(date)

# Column Indices in MT25047_Part_B_Results.csv: 
# 4=Throughput_Gbps, 5=Latency_us, 6=Cycles, 8=LLC_Misses
SYNC_DATA="# Last Synchronized: $TIMESTAMP
# Implementation A1
THROUGH_A1 = [$(get_csv_col A1 4)]
LATENCY_A1 = [$(get_csv_col A1 5)]
LLC_MISS_A1 = [$(get_csv_col A1 8)]
CYCLES_A1   = [$(get_csv_col A1 6)]

# Implementation A2
THROUGH_A2 = [$(get_csv_col A2 4)]
LATENCY_A2 = [$(get_csv_col A2 5)]
LLC_MISS_A2 = [$(get_csv_col A2 8)]
CYCLES_A2   = [$(get_csv_col A2 6)]

# Implementation A3
THROUGH_A3 = [$(get_csv_col A3 4)]
LATENCY_A3 = [$(get_csv_col A3 5)]
LLC_MISS_A3 = [$(get_csv_col A3 8)]
CYCLES_A3   = [$(get_csv_col A3 6)]"

# Use awk to find the block between [SYNC_START] and [SYNC_END] and replace it with SYNC_DATA
awk -v r="$SYNC_DATA" '/# \[SYNC_START\]/{print; print r; while(getline && !/# \[SYNC_END\]/); print; next}1' "$PLOT_SCRIPT" > "${PLOT_SCRIPT}.tmp" && mv -f "${PLOT_SCRIPT}.tmp" "$PLOT_SCRIPT"

echo "Synchronization complete. $PLOT_SCRIPT is now updated and hardcoded."
