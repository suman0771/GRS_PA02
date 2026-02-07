#!/bin/bash
# Roll No: MT25047
# Part C: Network Namespace Execution Script

# Check for sudo
if [ "$(id -u)" -ne 0 ]; then
   echo "This script must be run with sudo for ip netns commands."
   exit 1
fi

NS_SERVER="ns_server"
NS_CLIENT="ns_client"
VETH_SERVER="veth_s"
VETH_CLIENT="veth_c"
IP_SERVER="10.0.0.1"
IP_CLIENT="10.0.0.2"
PORT=9090

echo "Enter Number of Threads (e.g., 4):"
read -r THREADS
echo "Enter Duration in seconds (e.g., 5):"
read -r DURATION
echo "Enter Message Size in bytes (e.g., 65536):"
read -r MSG_SIZE

# Simple validation (POSIX compliant)
case "$THREADS" in
    ''|*[!0-9]*) echo "Error: Threads must be a positive integer."; exit 1 ;;
esac
case "$DURATION" in
    ''|*[!0-9]*) echo "Error: Duration must be a positive integer."; exit 1 ;;
esac
case "$MSG_SIZE" in
    ''|*[!0-9]*) echo "Error: Message Size must be a positive integer."; exit 1 ;;
esac

echo "Creating namespaces..."
# Cleanup first if they exist
ip netns del $NS_SERVER 2>/dev/null
ip netns del $NS_CLIENT 2>/dev/null
ip link del $VETH_SERVER 2>/dev/null

ip netns add $NS_SERVER
ip netns add $NS_CLIENT

echo "Setting up veth pair..."
ip link add $VETH_SERVER type veth peer name $VETH_CLIENT
ip link set $VETH_SERVER netns $NS_SERVER
ip link set $VETH_CLIENT netns $NS_CLIENT

echo "Assigning IP addresses..."
ip netns exec $NS_SERVER ip addr add $IP_SERVER/24 dev $VETH_SERVER
ip netns exec $NS_SERVER ip link set $VETH_SERVER up
ip netns exec $NS_SERVER ip link set lo up

ip netns exec $NS_CLIENT ip addr add $IP_CLIENT/24 dev $VETH_CLIENT
ip netns exec $NS_CLIENT ip link set $VETH_CLIENT up
ip netns exec $NS_CLIENT ip link set lo up

echo "Building binaries..."
make clean >/dev/null
make >/dev/null

echo "Starting Server in $NS_SERVER..."
ip netns exec $NS_SERVER ./MT25047_Part_A_Server $PORT &
SERVER_PID=$!
sleep 1

# Loop through all implementations
for impl in A1 A2 A3; do
    echo "------------------------------------------------"
    echo "Running Implementation: $impl"
    echo "MsgSize: $MSG_SIZE, Threads: $THREADS, Duration: $DURATION"
    BINARY="./MT25047_Part_${impl}_Client"
    
    ip netns exec $NS_CLIENT "$BINARY" $IP_SERVER $PORT "$MSG_SIZE" "$THREADS" "$DURATION"
    echo "------------------------------------------------"
done

echo "Cleaning up..."
kill $SERVER_PID
wait $SERVER_PID 2>/dev/null
ip netns del $NS_SERVER
ip netns del $NS_CLIENT
ip link del $VETH_SERVER 2>/dev/null

echo "Namespace Run Completed."
