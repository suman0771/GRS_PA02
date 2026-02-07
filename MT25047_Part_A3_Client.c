// Roll No: MT25047
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <linux/errqueue.h>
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

#ifndef SO_ZEROCOPY
#define SO_ZEROCOPY 60
#endif

#ifndef MSG_ZEROCOPY
#define MSG_ZEROCOPY 0x4000000
#endif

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

/**
 * MSG_ZEROCOPY completion notifications are delivered via the socket error
 * queue. The application MUST periodically drain this queue to free up kernel
 * resources and know when it's safe to reuse/free the user-space buffers.
 */
void flush_err_queue(int sock) {
  char control[1024];
  struct msghdr msg = {0};
  struct iovec iov;
  char buf[1];

  iov.iov_base = buf;
  iov.iov_len = 1;
  msg.msg_iov = &iov;
  msg.msg_iovlen = 1;
  msg.msg_control = control;
  msg.msg_controllen = sizeof(control);

  // MSG_ERRQUEUE tells the kernel to look in the error queue, not the data
  // queue.
  while (recvmsg(sock, &msg, MSG_ERRQUEUE | MSG_DONTWAIT) > 0) {
    // Each successful recvmsg here acknowledges that a batch of pages
    // is no longer pinned by the NIC for DMA.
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

  int one = 1;
  if (setsockopt(sock, SOL_SOCKET, SO_ZEROCOPY, &one, sizeof(one)) < 0) {
    perror("setsockopt SO_ZEROCOPY");
    // If system doesn't support it, this will fail.
    close(sock);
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

  // A3 Implementation: Zero-Copy (Scatter-Gather + MSG_ZEROCOPY)
  // Step 1: Manage separate fields
  char *fields[NUM_FIELDS];
  struct iovec iov[NUM_FIELDS];
  int chunk_size = t_arg->msg_size / NUM_FIELDS;
  int last_chunk_size = t_arg->msg_size - (chunk_size * (NUM_FIELDS - 1));

  for (int i = 0; i < NUM_FIELDS; i++) {
    int sz = (i == NUM_FIELDS - 1) ? last_chunk_size : chunk_size;
    /**
     * Note: For ideal Zero-Copy, buffers should be page-aligned.
     * Kernel uses 'get_user_pages()' to pin these pages in RAM so the
     * NIC can perform DMA directly from our application memory.
     */
    fields[i] = malloc(sz);
    fill_random(fields[i], sz);
    iov[i].iov_base = fields[i];
    iov[i].iov_len = sz;
  }

  // Step 2: Prepare message header
  struct msghdr msg;
  memset(&msg, 0, sizeof(msg));
  msg.msg_iov = iov;
  msg.msg_iovlen = NUM_FIELDS;

  time_t start_time = time(NULL);
  long bytes = 0;
  long msgs = 0;

  while (time(NULL) - start_time < t_arg->duration) {
    /**
     * ZERO-COPY MECHANISM:
     * 1. The 'MSG_ZEROCOPY' flag tells the kernel: "Don't copy this data."
     * 2. Kernel 'pins' our user-space memory pages in physical RAM.
     * 3. NIC hardware performs DMA (Direct Memory Access) directly from our
     *    malloc'd buffers.
     * 4. Results: Zero CPU cycles spent on moving bytes!
     */
    ssize_t sent = sendmsg(sock, &msg, MSG_ZEROCOPY);
    if (sent < 0) {
      if (errno == ENOBUFS) {
        /**
         * ENOBUFS means the kernel has too many outstanding pinned pages.
         * We MUST drain the error queue to release them.
         */
        flush_err_queue(sock);
        continue;
      }
      perror("sendmsg");
      break;
    }
    bytes += sent;
    msgs++;

    // Periodically drain to prevent ENOBUFS and keep memory usage stable
    if (msgs % 10 == 0) {
      flush_err_queue(sock);
    }
  }

  // Final drain
  flush_err_queue(sock);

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
