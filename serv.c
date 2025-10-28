// serv.c — TCP server for Linked-List ops

#include <netinet/in.h>   // sockaddr_in
#include <arpa/inet.h>    // htons, htonl
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>       // close
#include <sys/socket.h>
#include <sys/types.h>
#include "list.h"         // Lab 1 list API

#define PORT 9001
#define MAX_COMMAND_LINE_LEN 1024
#define ACK "ACK"

static int g_server_fd = -1;
static int g_client_fd = -1;
static list_t *g_list = NULL;

static void cleanup(void) {
    if (g_list) { list_free(g_list); g_list = NULL; }
    if (g_client_fd >= 0) { close(g_client_fd); g_client_fd = -1; }
    if (g_server_fd >= 0) { close(g_server_fd); g_server_fd = -1; }
}

static void die(const char *msg) { perror(msg); cleanup(); exit(1); }

static void on_sigint(int signo) {
    (void)signo;
    cleanup();
    fprintf(stderr, "\nServer terminated.\n");
    _exit(0);
}

int main(void) {
    // 1) Create socket
    g_server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (g_server_fd < 0) die("socket");

    // Allow quick rebinding while testing
    int opt = 1;
    if (setsockopt(g_server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        die("setsockopt");

    // 2) Bind to 0.0.0.0:PORT
    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family      = AF_INET;
    servAddr.sin_port        = htons(PORT);
    servAddr.sin_addr.s_addr = INADDR_ANY;
    if (bind(g_server_fd, (struct sockaddr*)&servAddr, sizeof(servAddr)) < 0)
        die("bind");

    // 3) Listen
    if (listen(g_server_fd, 1) < 0) die("listen");
    printf("Server listening on port %d …\n", PORT);

    // Ctrl+C cleanup
    struct sigaction sa; memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_sigint;
    sigaction(SIGINT, &sa, NULL);

    // 4) Accept
    g_client_fd = accept(g_server_fd, NULL, NULL);
    if (g_client_fd < 0) die("accept");

    // 5) List
    g_list = list_alloc();
    if (!g_list) die("list_alloc");

    char buf[MAX_COMMAND_LINE_LEN];
    char sbuf[MAX_COMMAND_LINE_LEN];

    for (;;) {
        // 6) Receive command
        ssize_t n = recv(g_client_fd, buf, sizeof(buf) - 1, 0);
        if (n < 0) { perror("recv"); break; }
        if (n == 0) { printf("Client closed connection.\n"); break; }
        buf[n] = '\0';

        // Parse command
        char *token = strtok(buf, " \t\r\n");
        if (!token) {
            const char *msg = "ERR: empty command";
            send(g_client_fd, msg, strlen(msg), 0);
            continue;
        }

        // 7) Dispatch
        if (strcmp(token, "exit") == 0) {
            const char *bye = "BYE";
            send(g_client_fd, bye, strlen(bye), 0);
            break;
        }
        else if (strcmp(token, "print") == 0) {
            char *s = listToString(g_list);      // your Lab-1 often mallocs this
            if (!s) strcpy(sbuf, "[]");
            else { snprintf(sbuf, sizeof(sbuf), "%s", s); free(s); }
        }
        else if (strcmp(token, "get_length") == 0) {
            int len = list_length(g_list);
            snprintf(sbuf, sizeof(sbuf), "Length = %d", len);
        }
        else if (strcmp(token, "add_back") == 0) {
            char *arg = strtok(NULL, " \t\r\n");
            if (!arg) snprintf(sbuf, sizeof(sbuf), "ERR: need <value>");
            else { int v = atoi(arg); list_add_to_back(g_list, v); snprintf(sbuf, sizeof(sbuf), "%s %d", ACK, v); }
        }
        else if (strcmp(token, "add_front") == 0) {
            char *arg = strtok(NULL, " \t\r\n");
            if (!arg) snprintf(sbuf, sizeof(sbuf), "ERR: need <value>");
            else { int v = atoi(arg); list_add_to_front(g_list, v); snprintf(sbuf, sizeof(sbuf), "%s %d", ACK, v); }
        }
        else if (strcmp(token, "add_position") == 0) {
            char *i = strtok(NULL, " \t\r\n");
            char *v = strtok(NULL, " \t\r\n");
            if (!i || !v) snprintf(sbuf, sizeof(sbuf), "ERR: need <index> <value>");
            else { int idx = atoi(i), val = atoi(v); list_add_at_index(g_list, idx, val); snprintf(sbuf, sizeof(sbuf), "%s %d@%d", ACK, val, idx); }
        }
        else if (strcmp(token, "remove_back") == 0) {
            int removed = list_remove_from_back(g_list);
            snprintf(sbuf, sizeof(sbuf), "%d", removed);
        }
        else if (strcmp(token, "remove_front") == 0) {
            int removed = list_remove_from_front(g_list);
            snprintf(sbuf, sizeof(sbuf), "%d", removed);
        }
        else if (strcmp(token, "remove_position") == 0) {
            char *i = strtok(NULL, " \t\r\n");
            if (!i) snprintf(sbuf, sizeof(sbuf), "ERR: need <index>");
            else { int idx = atoi(i); int removed = list_remove_at_index(g_list, idx); snprintf(sbuf, sizeof(sbuf), "%d", removed); }
        }
        else if (strcmp(token, "get") == 0) {
            char *i = strtok(NULL, " \t\r\n");
            if (!i) snprintf(sbuf, sizeof(sbuf), "ERR: need <index>");
            else { int idx = atoi(i); int val = list_get_elem_at(g_list, idx); snprintf(sbuf, sizeof(sbuf), "%d", val); }
        }
        else {
            snprintf(sbuf, sizeof(sbuf), "ERR: unknown command");
        }

        // 8) Send just the message length
        send(g_client_fd, sbuf, strlen(sbuf), 0);

        // hygiene
        memset(buf, 0, sizeof(buf));
        memset(sbuf, 0, sizeof(sbuf));
    }

    cleanup();
    return 0;
}