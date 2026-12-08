#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
struct Request {unsigned a,b,c,d;int p,n,h[20];};
int main(void){
    struct Request p={0};char report[8192];
    printf("Enter network address: ");if(scanf("%u.%u.%u.%u",&p.a,&p.b,&p.c,&p.d)!=4||p.a>255||p.b>255||p.c>255||p.d>255)return 1;
    printf("Enter prefix (0-30): ");if(scanf("%d",&p.p)!=1||p.p<0||p.p>30)return 1;
    printf("Enter number of subnets (1-20): ");if(scanf("%d",&p.n)!=1||p.n<1||p.n>20)return 1;
    for(int i=0;i<p.n;i++){printf("Hosts needed for subnet %d: ",i+1);if(scanf("%d",&p.h[i])!=1||p.h[i]<1||p.h[i]>1000000000)return 1;}
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9324);addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||sendto(s,&p,sizeof(p),0,(struct sockaddr *)&addr,sizeof(addr))<0)return 1;
    int k=recvfrom(s,report,sizeof(report)-1,0,NULL,NULL);if(k<0)return 1;report[k]=0;printf("%s",report);close(s);return 0;
}
