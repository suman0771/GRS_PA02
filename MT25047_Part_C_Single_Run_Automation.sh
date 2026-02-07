#!/bin/bash
# Roll No: MT25047
# Part C: Single Run Automation Helper
# Usage: ./MT25047_Part_C_Single_Run_Automation.sh <A1|A2|A3> <MsgSize> <Threads> <Time>

if [ "$#" -ne 4 ]; then
    echo "Usage: $0 <A1|A2|A3> <MsgSize> <Threads> <Time>"
    exit 1
fi

VARIANT=$1
MSG_SIZE=$2
THREADS=$3
DURATION=$4
PORT=9091

BINARY="./MT25047_Part_${VARIANT}_Client"
SERVER="./MT25047_Part_A_Server"

# Comment at the start of scripts and other files is already handled.
# Ensuring binary existence
if [ ! -f "$BINARY" ] || [ ! -f "$SERVER" ]; then
    echo "Binaries not found. Running make..."
    make
fi

# Cleanup previous instances
killall -9 MT25047_Part_A_Server 2>/dev/null
sleep 1

# Start Server
$SERVER $PORT &
SERVER_PID=$!
sleep 1

echo "Starting Experiment: Implementation=$VARIANT, MsgSize=$MSG_SIZE, Threads=$THREADS"
$BINARY 127.0.0.1 $PORT $MSG_SIZE $THREADS $DURATION

# Cleanup
kill $SERVER_PID
wait $SERVER_PID 2>/dev/null
echo "Run Completed."
