// Roll No: MT25047
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

/* Roll No: MT25047 */

#define BACKLOG 10

typedef struct {
  int client_sock;
  struct sockaddr_in client_addr;
} thread_arg_t;

void *handle_client(void *arg) {
  thread_arg_t *t_arg = (thread_arg_t *)arg;
  int sock = t_arg->client_sock;

  // Each thread manages its own recv buffer to handle a specific client
  char *buffer = malloc(1024 * 1024); // 1MB consumption buffer
  if (!buffer) {
    perror("malloc");
    close(sock);
    free(t_arg);
    return NULL;
  }

  ssize_t bytes_read;
  /**
   * The server's main job is to sink the data.
   * It uses 'recv()' which moves data from the kernel Socket Buffer (SKB)
   * into our user-space buffer.
   */
  while ((bytes_read = recv(sock, buffer, 1024 * 1024, 0)) > 0) {
    // Just consume the data; in a real app, this is where processing happens.
  }

  close(sock);
  free(buffer);
  free(t_arg);
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    fprintf(stderr, "Usage: %s <PORT>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  int port = atoi(argv[1]);
  int server_sock;
  struct sockaddr_in server_addr;

  if ((server_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket");
    exit(EXIT_FAILURE);
  }

  int opt = 1;
  setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = INADDR_ANY;
  server_addr.sin_port = htons(port);

  if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) <
      0) {
    perror("bind");
    exit(EXIT_FAILURE);
  }

  if (listen(server_sock, BACKLOG) < 0) {
    perror("listen");
    exit(EXIT_FAILURE);
  }

  while (1) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    // Accept new client connections
    int client_sock =
        accept(server_sock, (struct sockaddr *)&client_addr, &client_len);
    if (client_sock < 0)
      continue;

    // Allocate memory for thread arguments
    thread_arg_t *arg = malloc(sizeof(thread_arg_t));
    arg->client_sock = client_sock;
    arg->client_addr = client_addr;

    // Create a dedicated thread for each client to handle concurrency
    pthread_t tid;
    pthread_create(&tid, NULL, handle_client, arg);
    pthread_detach(tid); // Automatically release thread resources on exit
  }

  return 0;
}
