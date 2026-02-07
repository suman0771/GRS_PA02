# Roll No: MT25047
CC = gcc
CFLAGS = -Wall -pthread -O2

all: server client_a1 client_a2 client_a3

server: MT25047_Part_A_Server.c
	$(CC) $(CFLAGS) -o MT25047_Part_A_Server MT25047_Part_A_Server.c

client_a1: MT25047_Part_A1_Client.c
	$(CC) $(CFLAGS) -o MT25047_Part_A1_Client MT25047_Part_A1_Client.c

client_a2: MT25047_Part_A2_Client.c
	$(CC) $(CFLAGS) -o MT25047_Part_A2_Client MT25047_Part_A2_Client.c

client_a3: MT25047_Part_A3_Client.c
	$(CC) $(CFLAGS) -o MT25047_Part_A3_Client MT25047_Part_A3_Client.c

clean:
	rm -f MT25047_Part_A_Server MT25047_Part_A1_Client MT25047_Part_A2_Client MT25047_Part_A3_Client
