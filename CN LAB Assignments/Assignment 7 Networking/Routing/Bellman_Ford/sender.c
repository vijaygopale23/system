/* Standalone C program for Ubuntu. No external libraries needed. */
#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#define MAXV 26
#define MAXE (MAXV * MAXV)
#define MAXW 1000000
#define INF 1000000000
#define PORT 9202
#define TITLE "BELLMAN-FORD"
typedef struct { int u, v, w; } Edge;

/* TCP is a byte stream: loop until all four bytes are sent. */
int send_int(int sock, int value) {
    uint32_t net = htonl((uint32_t)value);
    const char *p = (const char *)&net;
    int left = sizeof(net);
    while (left > 0) {
        ssize_t n = send(sock, p, left, MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return 0;
        p += n; left -= (int)n;
    }
    return 1;
}
int main(void) {
    int V, E, source;
    Edge edges[MAXE];
    printf("=============== %s SENDER ===============\n\n", TITLE);
    printf("Enter number of vertices: ");
    if (scanf("%d", &V) != 1 || V < 1 || V > MAXV) {
        printf("ERROR: Number of vertices must be 1 to %d.\n", MAXV); return 1;
    }
    printf("Enter number of edges: ");
    if (scanf("%d", &E) != 1 || E < 0 || E > MAXE) {
        printf("ERROR: Number of edges must be 0 to %d.\n", MAXE); return 1;
    }
    printf("\nVertex Mapping:\n");
    for (int i=0; i<V; i++) printf("%d = %c\n", i, 'A'+i);
    printf("\nEnter edges (source destination weight):\n");
    for (int i=0; i<E; i++) {
        if (scanf("%d %d %d", &edges[i].u, &edges[i].v, &edges[i].w) != 3 ||
            edges[i].u < 0 || edges[i].u >= V || edges[i].v < 0 || edges[i].v >= V ||
            edges[i].w < -MAXW || edges[i].w > MAXW) {
            printf("ERROR: Invalid edge %d. Use valid vertices and weights from -%d to %d.\n", i+1, MAXW, MAXW); return 1;
        }
    }
    printf("\nEnter source vertex: ");
    if (scanf("%d", &source) != 1 || source < 0 || source >= V) {
        printf("ERROR: Invalid source vertex.\n"); return 1;
    }
    printf("\nSource Node: %c\n", 'A'+source);
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }
    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("connect (start the receiver first)"); close(sock); return 1;
    }
    /* Encode weights as nonnegative numbers to avoid signed wire conversions. */
    int ok = send_int(sock, V) && send_int(sock, E);
    for (int i=0; i<E && ok; i++) {
        ok = send_int(sock, edges[i].u) && send_int(sock, edges[i].v) &&
             send_int(sock, edges[i].w + MAXW);
    }
    if (ok) ok = send_int(sock, source);
    close(sock);
    if (!ok) { printf("ERROR: Graph transmission failed.\n"); return 1; }
    printf("\nGraph sent successfully to receiver.\n");
    return 0;
}
