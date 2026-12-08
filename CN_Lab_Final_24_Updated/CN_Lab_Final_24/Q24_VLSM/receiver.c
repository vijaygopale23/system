#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
struct Request {unsigned a,b,c,d;int p,n,h[20];};
#define IP(x) (unsigned)((x)>>24),(unsigned)(((x)>>16)&255),(unsigned)(((x)>>8)&255),(unsigned)((x)&255)
#define DOT "%u.%u.%u.%u"
int main(void){
    struct Request p;char report[8192];int len=0;
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0},peer;socklen_t plen=sizeof(peer);
    addr.sin_family=AF_INET;addr.sin_port=htons(9324);addr.sin_addr.s_addr=INADDR_ANY;
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0)return 1;
    puts("Waiting for sender...");if(recvfrom(s,&p,sizeof(p),0,(struct sockaddr *)&peer,&plen)!=sizeof(p))return 1;
    if(p.p<0||p.p>30||p.n<1||p.n>20||p.a>255||p.b>255||p.c>255||p.d>255)return 1;
    uint64_t size=1ULL<<(32-p.p),net=((p.a<<24)|(p.b<<16)|(p.c<<8)|p.d)&~(size-1),start=net;
    len+=sprintf(report+len,"Base Network      : " DOT "/%d\nSubnets Requested : %d\n",IP(net),p.p,p.n);
    for(int i=0;i<p.n;i++){if(p.h[i]<1||p.h[i]>1000000000)return 1;for(int j=i+1;j<p.n;j++)if(p.h[j]>p.h[i]){int t=p.h[i];p.h[i]=p.h[j];p.h[j]=t;}}
    int count=p.n;
    for(int i=0;i<count;i++){
        int b=2;while((1ULL<<b)<(uint64_t)p.h[i]+2)b++;uint64_t block=1ULL<<b;int prefix=32-b;
        if(net+block>start+size){len+=sprintf(report+len,"Insufficient address space\n");break;}
        uint64_t end=net+block-1;
        len+=sprintf(report+len,"\nSubnet %d:\n",i+1);
        len+=sprintf(report+len,"  Required Hosts : %d\n  Allocated Hosts: %llu\n",p.h[i],(unsigned long long)(block-2));
        len+=sprintf(report+len,"  Network ID : " DOT "/%d\n",IP(net),prefix);
        len+=sprintf(report+len,"  Subnet Mask: " DOT "\n",IP(0xffffffffULL^(block-1)));
        len+=sprintf(report+len,"  First Host : " DOT "\n  Last Host  : " DOT "\n  Broadcast  : " DOT "\n",IP(net+1),IP(end-1),IP(end));net+=block;
    }
    printf("%s",report);sendto(s,report,len,0,(struct sockaddr *)&peer,plen);close(s);return 0;
}
