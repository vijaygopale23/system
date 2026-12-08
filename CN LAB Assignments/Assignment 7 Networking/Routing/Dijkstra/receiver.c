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
#define PORT 9201
#define TITLE "DIJKSTRA"
typedef struct { int u, v, w; } Edge;

/* Read exactly one network-order integer, handling partial TCP reads. */
int recv_int(int sock, int *value) {
    uint32_t net;
    char *p = (char *)&net;
    int left = sizeof(net);
    while (left > 0) {
        ssize_t n = recv(sock, p, left, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return 0;
        p += n; left -= (int)n;
    }
    uint32_t v = ntohl(net);
    if (v > 2U * MAXW) return 0;
    *value = (int)v;
    return 1;
}
void cost_field(int d) {
    if (d == INF) printf("%10s", "INF");
    else printf("%10d", d);
}
void cost_text(int d) {
    if (d == INF) printf("INF"); else printf("%d", d);
}
void header(int V, const char *label) {
    printf("%-12s", label);
    for (int i=0; i<V; i++) printf("%10c", 'A'+i);
    printf("\n");
}
void row(int V, const char *label, const int d[]) {
    printf("%-12s", label);
    for (int i=0; i<V; i++) cost_field(d[i]);
    printf("\n");
}
void distance_table(int V, const int d[]) {
    header(V, "Node"); row(V, "Distance", d);
}
void rule(int V) {
    for (int i=0; i<12+10*V; i++) printf("-");
    printf("\n");
}
/* Print vertices in a path in forward order. */
void path_print(const int path[], int len) {
    for (int i=0; i<len; i++) printf("%s%c", i ? " -> " : "", 'A'+path[i]);
}
void routing_header(int source) {
    printf("\n================ FINAL ROUTING TABLE ================\n\n");
    printf("Source Node: %c\n\n", 'A'+source);
    printf("%-14s%-11s%-12s%s\n", "Destination", "Cost", "Next Hop", "Shortest Path");
    printf("-----------------------------------------------------\n");
}
void routing_row(int v, int source, int cost, const int path[], int len) {
    printf("%-14c", 'A'+v);
    if (cost == INF) { printf("%-11s%-12sUnreachable\n", "INF", "-"); return; }
    printf("%-11d", cost);
    if (v == source) printf("%-12s", "-");
    else if (len > 1) printf("%-12c", 'A'+path[1]);
    else printf("%-12s", "-");
    if (len > 0) path_print(path, len); else printf("Path unavailable");
    printf("\n");
}
void node_list(int V, const int flags[]) {
    int first=1;
    printf("[");
    for (int i=0; i<V; i++) if (flags[i]) {
        printf("%s%c", first ? "" : ", ", 'A'+i); first=0;
    }
    printf("]\n");
}

/* Select the unvisited reachable vertex with the smallest distance. */
int choose(int V, const int dist[], const int visited[]) {
    int u=-1;
    for (int i=0; i<V; i++)
        if (!visited[i] && dist[i] != INF && (u == -1 || dist[i] < dist[u])) u=i;
    return u;
}
void ordered_list(const int order[], int count) {
    printf("[");
    for (int i=0; i<count; i++) printf("%s%c", i ? ", " : "", 'A'+order[i]);
    printf("]\n");
}
void solve(int V, int E, const Edge edges[], int source) {
    int invalid=0;
    printf("Validating edge weights...\n");
    for (int i=0; i<E; i++) {
        printf("%c -> %c : %d (%s)\n", 'A'+edges[i].u, 'A'+edges[i].v, edges[i].w, edges[i].w<0?"Invalid":"Valid");
        if (edges[i].w<0) invalid=1;
    }
    if (invalid) {
        printf("\nERROR: Negative edge weight detected.\nDijkstra's algorithm cannot be used with negative edge weights.\nAlgorithm Terminated.\n"); return;
    }
    int dist[MAXV], visited[MAXV]={0}, pred[MAXV], order[MAXV];
    int history[MAXV+1][MAXV], count=0;
    for (int i=0; i<V; i++) { dist[i]=INF; pred[i]=-1; }
    dist[source]=0;
    for (int i=0; i<V; i++) history[0][i]=dist[i];
    printf("\nInitial Distance Table:\n\n"); distance_table(V,dist);
    printf("\nVisited Nodes: None\nINF = INFINITY\n");
    for (int step=1; step<=V; step++) {
        int u=choose(V,dist,visited);
        if (u<0) { printf("\nNo more reachable unvisited vertices.\n"); break; }
        visited[u]=1; order[count++]=u;
        printf("\nSTEP %d\n----------------------------------------------\n",step);
        printf("Selected Node    : %c\nMinimum Distance : %d\n\nChecking neighbours of %c:\n", 'A'+u,dist[u],'A'+u);
        int found=0;
        for (int j=0; j<E; j++) if (edges[j].u==u) {
            int v=edges[j].v, w=edges[j].w; found=1;
            printf("\n%c -> %c:\n",'A'+u,'A'+v);
            if (visited[v]) { printf("Skipped: destination already finalized.\n"); continue; }
            int candidate=dist[u]+w;
            printf("New Distance = %d + %d = %d\nOld Distance = ",dist[u],w,candidate);
            cost_text(dist[v]); printf("\n");
            if (candidate<dist[v]) {
                dist[v]=candidate; pred[v]=u;
                printf("Updated Distance of %c = %d\n",'A'+v,dist[v]);
            } else printf("No Change\n");
        }
        if (!found) printf("No outgoing neighbours.\n");
        for (int i=0; i<V; i++) history[count][i]=dist[i];
        printf("\nUpdated Distance Table:\n\n"); distance_table(V,dist);
        printf("\nVisited Nodes: "); ordered_list(order,count);
        int next=choose(V,dist,visited);
        if (next>=0) printf("\nNext Minimum Node: %c\n",'A'+next);
        else if (count==V) printf("\nAll vertices visited successfully.\n");
    }
    printf("\n================ ITERATION TABLE ================\n\n");
    header(V,"Selected"); rule(V); row(V,"Initial",history[0]);
    for (int k=0; k<count; k++) { char label[2]={(char)('A'+order[k]),'\0'}; row(V,label,history[k+1]); }
    rule(V); printf("Node Selection Order: "); path_print(order,count); printf("\n");
    routing_header(source);
    for (int v=0; v<V; v++) {
        int rev[MAXV], path[MAXV], n=0;
        if (dist[v]!=INF) {
            int cur=v;
            while (cur>=0 && n<V) { rev[n++]=cur; if (cur==source) break; cur=pred[cur]; }
            for (int i=0; i<n; i++) path[i]=rev[n-1-i];
        }
        routing_row(v,source,dist[v],path,n);
    }
    printf("-----------------------------------------------------\nDijkstra Algorithm Completed Successfully.\n");
}

int main(void) {
    printf("============== %s RECEIVER ==============\n\n", TITLE);
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) { perror("socket"); return 1; }
    int reuse=1;
    if (setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("setsockopt"); close(server); return 1;
    }
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) < 0 || listen(server, 1) < 0) {
        perror("bind/listen"); close(server); return 1;
    }
    printf("Waiting for sender on 127.0.0.1:%d...\n", PORT);
    fflush(stdout);
    int client = accept(server, NULL, NULL);
    if (client < 0) { perror("accept"); close(server); return 1; }
    int V, E, source;
    Edge edges[MAXE];
    int ok = recv_int(client, &V) && recv_int(client, &E);
    if (ok) ok = V >= 1 && V <= MAXV && E >= 0 && E <= MAXE;
    for (int i=0; ok && i<E; i++) {
        int weight;
        ok = recv_int(client, &edges[i].u) && recv_int(client, &edges[i].v) && recv_int(client, &weight);
        if (ok) {
            edges[i].w = weight - MAXW;
            ok = edges[i].u >= 0 && edges[i].u < V && edges[i].v >= 0 && edges[i].v < V;
        }
    }
    if (ok) ok = recv_int(client, &source) && source >= 0 && source < V;
    close(client); close(server);
    if (!ok) { printf("ERROR: Invalid or incomplete graph received.\n"); return 1; }
    printf("\nGraph received successfully.\n\nNumber of Vertices : %d\nNumber of Edges    : %d\nSource Node        : %c\n\n", V, E, 'A'+source);
    solve(V, E, edges, source);
    return 0;
}
