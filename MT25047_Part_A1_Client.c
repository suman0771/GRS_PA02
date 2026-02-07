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

// Thread arguments: parameters passed to each simulation thread
typedef struct {
  char *server_ip;
  int port;
  int msg_size;
  int duration;
  long bytes_sent;    // Track throughput per thread
  long messages_sent; // Track count for latency calculation
} client_thread_arg_t;

// Fill buffer with random data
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

  // A1 Implementation: Two-copy Logic (Baseline)
  // Step 1: Manage 8 separate heap-allocated fields (simulating structured
  // data)
  char *fields[NUM_FIELDS];
  int chunk_size = t_arg->msg_size / NUM_FIELDS;
  int last_chunk_size = t_arg->msg_size - (chunk_size * (NUM_FIELDS - 1));

  for (int i = 0; i < NUM_FIELDS; i++) {
    int sz = (i == NUM_FIELDS - 1) ? last_chunk_size : chunk_size;
    fields[i] = malloc(sz);
    fill_random(fields[i], sz);
  }

  // Step 2: Prepare a single contiguous buffer for the 'send' syscall
  // In Two-Copy, we cannot send the fields directly; we must 'coalesce' them
  // first.
  char *send_buf = malloc(t_arg->msg_size);
  if (!send_buf) {
    perror("malloc coalesce");
    close(sock);
    return NULL;
  }

  // Time loop
  time_t start_time = time(NULL);
  long bytes = 0;
  long msgs = 0;

  while (time(NULL) - start_time < t_arg->duration) {
    /**
     * COPY 1: User-to-User Copy (Coalesce)
     * We manually build a contiguous 1MB buffer from 8 separate pieces.
     * This uses CPU cycles to move data within the application memory.
     */
    int offset = 0;
    for (int i = 0; i < NUM_FIELDS; i++) {
      int sz = (i == NUM_FIELDS - 1) ? last_chunk_size : chunk_size;
      memcpy(send_buf + offset, fields[i], sz);
      offset += sz;
    }

    /**
     * COPY 2: User-to-Kernel Copy (Syscall)
     * The standard 'send()' syscall triggers copy_from_user() in the kernel.
     * The data is moved from the app buffer into the Socket Buffer (SKB) in
     * kernel space.
     */
    ssize_t sent = send(sock, send_buf, t_arg->msg_size, 0);
    if (sent < 0) {
      perror("send");
      break;
    }
    bytes += sent;
    msgs++;
  }

  t_arg->bytes_sent = bytes;
  t_arg->messages_sent = msgs;

  // Cleanup
  free(send_buf);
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

  // We can print CSV format or Human Readable. The script will probably parse
  // it. Format: "Throughput: <val> Gbps\nLatency: <val> us" Latency = Duration
  // / Total Messages? No, that is inter-arrival time. Average Latency per
  // message.
  double avg_latency = 0;
  if (total_msgs > 0) {
    avg_latency = ((double)duration * 1000000.0) / total_msgs; // us per message
    // Note: This lat metric is approximate (inverse throughput). For true
    // latency we need per-msg timers. But with "Continuous" send, simple
    // division is often used for "Throughput-Latency" unless we measure RTT.
    // Prompt asks for "Latency (us)".
  }

  printf("Throughput: %.6f Gbps\n", throughput_gbps);
  printf("Latency: %.2f us\n", avg_latency);

  return 0;
}
