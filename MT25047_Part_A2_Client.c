// Roll No: MT25047
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define NUM_FIELDS 8

typedef struct {
  char *server_ip;
  int port;
  int msg_size;
  int duration;
  long bytes_sent;
  long messages_sent;
} client_thread_arg_t;

void fill_random(char *buf, int size) {
  for (int i = 0; i < size; i++) {
    buf[i] = 'A' + (rand() % 26);
  }
}

void *client_thread(void *arg) {
  client_thread_arg_t *t_arg = (client_thread_arg_t *)arg;

  int sock;
  struct sockaddr_in server_addr;

  if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket");
    return NULL;
  }

  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(t_arg->port);
  if (inet_pton(AF_INET, t_arg->server_ip, &server_addr.sin_addr) <= 0) {
    perror("inet_pton");
    close(sock);
    return NULL;
  }

  if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
    perror("connect");
    close(sock);
    return NULL;
  }

  // A2 Implementation: One-Copy (Scatter-Gather Logic)
  // Step 1: Manage 8 separate heap-allocated fields
  char *fields[NUM_FIELDS];
  struct iovec iov[NUM_FIELDS]; // Array of I/O vectors
  int chunk_size = t_arg->msg_size / NUM_FIELDS;
  int last_chunk_size = t_arg->msg_size - (chunk_size * (NUM_FIELDS - 1));

  for (int i = 0; i < NUM_FIELDS; i++) {
    int sz = (i == NUM_FIELDS - 1) ? last_chunk_size : chunk_size;
    fields[i] = malloc(sz);
    fill_random(fields[i], sz);

    // Step 2: Initialize iovec to point directly to these separate fields.
    // The kernel will 'gather' these directly during the transfer.
    iov[i].iov_base = fields[i];
    iov[i].iov_len = sz;
  }

  // Step 3: Setup the message header for sendmsg()
  struct msghdr msg;
  memset(&msg, 0, sizeof(msg));
  msg.msg_iov = iov;
  msg.msg_iovlen = NUM_FIELDS;

  time_t start_time = time(NULL);
  long bytes = 0;
  long msgs = 0;

  while (time(NULL) - start_time < t_arg->duration) {
    /**
     * ONE-COPY MECHANISM:
     * 1. Eliminated Copy: The User-to-User coalesce (memcpy) is GONE.
     *    The CPU does not touch/move the data bytes in user-space.
     * 2. Remaining Copy: User-to-Kernel.
     *    When 'sendmsg' is called, the kernel networking stack gathers the
     *    data from the 8 separate locations directly into the kernel SKB.
     */
    ssize_t sent = sendmsg(sock, &msg, 0);
    if (sent < 0) {
      perror("sendmsg");
      break;
    }
    bytes += sent;
    msgs++;
  }

  t_arg->bytes_sent = bytes;
  t_arg->messages_sent = msgs;

  for (int i = 0; i < NUM_FIELDS; i++)
    free(fields[i]);
  close(sock);
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc < 6) {
    fprintf(stderr, "Usage: %s <IP> <PORT> <MSG_SIZE> <THREADS> <DURATION>\n",
            argv[0]);
    exit(EXIT_FAILURE);
  }

  char *ip = argv[1];
  int port = atoi(argv[2]);
  int msg_size = atoi(argv[3]);
  int threads = atoi(argv[4]);
  int duration = atoi(argv[5]);

  pthread_t *tids = malloc(threads * sizeof(pthread_t));
  client_thread_arg_t *args = malloc(threads * sizeof(client_thread_arg_t));

  for (int i = 0; i < threads; i++) {
    args[i].server_ip = ip;
    args[i].port = port;
    args[i].msg_size = msg_size;
    args[i].duration = duration;
    args[i].bytes_sent = 0;
    args[i].messages_sent = 0;
    pthread_create(&tids[i], NULL, client_thread, &args[i]);
  }

  long total_bytes = 0;
  long total_msgs = 0;

  for (int i = 0; i < threads; i++) {
    pthread_join(tids[i], NULL);
    total_bytes += args[i].bytes_sent;
    total_msgs += args[i].messages_sent;
  }

  double throughput_bps = (double)total_bytes * 8.0 / duration;
  double throughput_gbps = throughput_bps / 1e9;
  double avg_latency = 0;
  if (total_msgs > 0) {
    avg_latency = ((double)duration * 1000000.0) / total_msgs;
  }

  printf("Throughput: %.6f Gbps\n", throughput_gbps);
  printf("Latency: %.2f us\n", avg_latency);

  return 0;
}
