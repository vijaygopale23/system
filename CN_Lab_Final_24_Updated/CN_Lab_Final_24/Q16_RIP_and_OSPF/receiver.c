#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
struct Graph {int n,m,src,e[100][3];};
#define INF 1000000
void table(int d[],int n){printf("Node    ");for(int i=0;i<n;i++)printf("%5c",'A'+i);printf("\nDistance");for(int i=0;i<n;i++)if(d[i]==INF)printf("  INF");else printf("%5d",d[i]);puts("");}
void result(int d[],int prev[],int n,int src){
    puts("Destination  Cost  Next Hop  Shortest Path");
    for(int i=0;i<n;i++){printf("%c            ",'A'+i);if(d[i]==INF){puts("INF   -");continue;}
        int a[10],k=0,v=i;while(v>=0&&k<n){a[k++]=v;if(v==src)break;v=prev[v];}
        printf("%-6d%c         ",d[i],k>1?'A'+a[k-2]:'-');while(k){k--;printf("%c%s",'A'+a[k],k?" -> ":"");}puts("");
    }
}
void dijkstra(struct Graph g){
    int d[10],prev[10],seen[10]={0};for(int i=0;i<g.n;i++){d[i]=INF;prev[i]=-1;}d[g.src]=0;
    puts("=== DIJKSTRA / OSPF ===\nInitial Distance Table:");table(d,g.n);
    for(int step=1;step<=g.n;step++){
        int u=-1;for(int i=0;i<g.n;i++)if(!seen[i]&&(u<0||d[i]<d[u]))u=i;
        if(u<0||d[u]==INF)break;seen[u]=1;printf("\nSTEP %d: Selected %c, Minimum Distance %d\n",step,'A'+u,d[u]);
        for(int i=0;i<g.m;i++)if(g.e[i][0]==u){int v=g.e[i][1],w=g.e[i][2];printf("%c -> %c: %d + %d = %d",'A'+u,'A'+v,d[u],w,d[u]+w);
            if(!seen[v]&&d[u]+w<d[v]){d[v]=d[u]+w;prev[v]=u;puts(" (Updated)");}else puts(" (No change)");}
        table(d,g.n);printf("Visited:");for(int i=0;i<g.n;i++)if(seen[i])printf(" %c",'A'+i);puts("");
    }result(d,prev,g.n,g.src);
}
void bellman(struct Graph g){
    int d[10],old[10],prev[10];for(int i=0;i<g.n;i++){d[i]=INF;prev[i]=-1;}d[g.src]=0;
    puts("=== BELLMAN-FORD / RIP (cost model) ===\nLEVEL 0 - INITIALIZATION");table(d,g.n);
    for(int step=1;step<g.n;step++){
        for(int i=0;i<g.n;i++)old[i]=d[i];printf("\nLEVEL %d - ITERATION %d\n",step,step);
        for(int i=0;i<g.m;i++){int u=g.e[i][0],v=g.e[i][1],w=g.e[i][2];printf("%c -> %c: ",'A'+u,'A'+v);
            if(old[u]==INF){puts("Skipped (unreachable)");continue;}
            printf("%d + %d = %d",old[u],w,old[u]+w);
            if(old[u]+w<d[v]){d[v]=old[u]+w;prev[v]=u;puts(" (Updated)");}else puts(" (No change)");}
        table(d,g.n);
    }for(int i=0;i<g.m;i++){int u=g.e[i][0],v=g.e[i][1];if(d[u]!=INF&&d[u]+g.e[i][2]<d[v]){puts("Further relaxation possible");return;}}
    puts("Routing table converged.\nNegative cycle: Not detected (nonnegative link costs)\nFinal routing table:");result(d,prev,g.n,g.src);
}
int main(void){struct Graph g;
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9316);
    addr.sin_addr.s_addr=INADDR_ANY;
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("bind");return 1;}
    puts("Waiting for sender...");
    int k=recvfrom(s,&g,sizeof(g),0,NULL,NULL);
    close(s);if(k<=0)return 1;
    if(k!=sizeof(g)||g.n<1||g.n>10||g.m<0||g.m>100||g.src<0||g.src>=g.n)return 1;
    for(int i=0;i<g.m;i++)if(g.e[i][0]<0||g.e[i][0]>=g.n||g.e[i][1]<0||g.e[i][1]>=g.n||g.e[i][2]<0||g.e[i][2]>10000)return 1;
    bellman(g);
    dijkstra(g);return 0;
}
