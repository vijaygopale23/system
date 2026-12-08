#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
struct Graph {int n,m,src,e[100][3];};
int main(void){
    struct Graph g={0};
    printf("Enter number of vertices: ");if(scanf("%d",&g.n)!=1||g.n<1||g.n>10)return 1;
    printf("Enter number of edges: ");if(scanf("%d",&g.m)!=1||g.m<0||g.m>100)return 1;
    puts("Vertex Mapping:");for(int i=0;i<g.n;i++)printf("%d = %c\n",i,'A'+i);
    puts("Enter edges (source destination weight):");
    for(int i=0;i<g.m;i++){int *e=g.e[i];if(scanf("%d%d%d",e,e+1,e+2)!=3||e[0]<0||e[0]>=g.n||e[1]<0||e[1]>=g.n||e[2]<0||e[2]>10000)return 1;}
    printf("Enter source vertex: ");if(scanf("%d",&g.src)!=1||g.src<0||g.src>=g.n)return 1;
    printf("Source Node: %c\n",'A'+g.src);
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9316);
    addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||sendto(s,&g,sizeof(g),0,(struct sockaddr *)&addr,sizeof(addr))<0){perror("sendto");return 1;}
    close(s);
    puts("Graph sent successfully.");return 0;
}
