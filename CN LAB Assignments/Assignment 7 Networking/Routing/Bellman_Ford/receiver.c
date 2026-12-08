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

/* For each level, use ONLY the previous level's distances.
   chosen[k][v] is the edge used to improve v in level k; -1 means carry. */
int recover(int level, int v, const int chosen[][MAXV], const Edge edges[], int path[], int weights[]) {
    int rev[MAXV+1], revw[MAXV], n=1;
    rev[0]=v;
    while (level>0) {
        int j=chosen[level][v];
        if (j>=0) {
            revw[n-1]=edges[j].w;
            v=edges[j].u; rev[n++]=v;
        }
        level--;
    }
    for (int i=0;i<n;i++) path[i]=rev[n-1-i];
    for (int i=0;i<n-1;i++) weights[i]=revw[n-2-i];
    return n;
}
void solve(int V, int E, const Edge edges[], int source) {
    int dist[MAXV+1][MAXV], chosen[MAXV+1][MAXV];
    for (int i=0;i<V;i++) { dist[0][i]=INF; chosen[0][i]=-1; }
    dist[0][source]=0;
    printf("Maximum Iterations : %d\n\nLEVEL 0 - INITIALIZATION\n----------------------------------------------\n",V-1);
    printf("Allowed Edges in Path: 0\n\nDistance from source to itself = 0\nDistance to all other nodes = INF\n\n");
    distance_table(V,dist[0]); printf("\nINF = INFINITY\n");
    /* Always display V-1 levels, even when some levels have no changes. */
    for (int k=1;k<V;k++) {
        int reachable[MAXV], updated[MAXV];
        for (int i=0;i<V;i++) {
            reachable[i]=dist[k-1][i]!=INF; updated[i]=0;
            dist[k][i]=dist[k-1][i]; chosen[k][i]=-1;
        }
        printf("\nLEVEL %d - ITERATION %d\n----------------------------------------------\n",k,k);
        printf("Allowed Edges in Path: %d\nReachable Nodes at Previous Level: ",k);
        node_list(V,reachable); printf("\nChecking edges:\n");
        for (int j=0;j<E;j++) {
            int u=edges[j].u,v=edges[j].v,w=edges[j].w;
            printf("%c -> %c: ",'A'+u,'A'+v);
            if (!reachable[u]) { printf("Skipped (%c was unreachable)\n",'A'+u); continue; }
            int candidate=dist[k-1][u]+w;
            printf("%d + (%d) = %d",dist[k-1][u],w,candidate);
            if (candidate<dist[k][v]) {
                printf(" | "); cost_text(dist[k][v]); printf(" -> %d (Updated)\n",candidate);
                dist[k][v]=candidate; chosen[k][v]=j; updated[v]=1;
            } else { printf(" | Current Best = "); cost_text(dist[k][v]); printf(" (No Change)\n"); }
        }
        printf("\nUpdated Distance Table:\n\n"); distance_table(V,dist[k]);
        printf("\nUpdated Nodes: "); node_list(V,updated);
    }
    printf("\nAll V-1 iterations completed.\n");
    printf("\n================ ITERATION TABLE ================\n\n");
    header(V,"Level"); rule(V);
    for (int k=0;k<V;k++) { char label[3]; if(k<10){label[0]=(char)('0'+k);label[1]='\0';}else{label[0]=(char)('0'+k/10);label[1]=(char)('0'+k%10);label[2]='\0';} row(V,label,dist[k]); }
    rule(V);
    /* One additional synchronous level: any improvement proves a reachable negative cycle. */
    printf("\n========== NEGATIVE CYCLE DETECTION ==========\n\nPerforming one additional relaxation check...\n\n");
    for(int i=0;i<V;i++){dist[V][i]=dist[V-1][i];chosen[V][i]=-1;}
    int witness=-1;
    for(int j=0;j<E;j++) {
        int u=edges[j].u,v=edges[j].v,w=edges[j].w;
        printf("%c -> %c: ",'A'+u,'A'+v);
        if(dist[V-1][u]==INF){printf("Skipped (%c was unreachable)\n",'A'+u);continue;}
        int candidate=dist[V-1][u]+w;
        printf("%d + (%d) = %d",dist[V-1][u],w,candidate);
        if(candidate<dist[V][v]){
            printf(" | ");cost_text(dist[V][v]);printf(" -> %d (Further relaxation possible)\n",candidate);
            dist[V][v]=candidate;chosen[V][v]=j;witness=v;
        }else printf(" (No Change)\n");
    }
    if(witness>=0){
        printf("\nNEGATIVE WEIGHT CYCLE DETECTED!\n");
        /* The improving path has V edges and contains a negative cycle. */
        int path[MAXV+1], weights[MAXV];
        int n=recover(V,witness,chosen,edges,path,weights), found=0;
        for(int i=0;i<n-1 && !found;i++){
            int sum=0;
            for(int j=i+1;j<n;j++){
                sum+=weights[j-1];
                if(path[i]==path[j] && sum<0){
                    printf("Cycle: ");path_print(path+i,j-i+1);
                    printf("\nCycle Weight: ");
                    for(int k=i;k<j;k++)printf("%s%d",k==i?"":" + ",weights[k]);
                    printf(" = %d\n",sum); found=1;break;
                }
            }
        }
        printf("No finite shortest paths exist for nodes affected by the negative cycle.\nAlgorithm Terminated.\n"); return;
    }
    printf("\nNo further relaxation possible.\nResult: No reachable negative-weight cycle.\nShortest distances have converged.\nNegative Cycle Check: PASSED\n");
    routing_header(source);
    for(int v=0;v<V;v++){
        int path[MAXV+1], weights[MAXV], n=0;
        if(dist[V-1][v]!=INF) n=recover(V-1,v,chosen,edges,path,weights);
        routing_row(v,source,dist[V-1][v],path,n);
    }
    printf("-----------------------------------------------------\nBellman-Ford Algorithm Completed Successfully.\n");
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
