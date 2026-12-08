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
    addr.sin_family=AF_INET;addr.sin_port=htons(9312);addr.sin_addr.s_addr=INADDR_ANY;
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0)return 1;
    puts("Waiting for sender...");if(recvfrom(s,&p,sizeof(p),0,(struct sockaddr *)&peer,&plen)!=sizeof(p))return 1;
    if(p.p<0||p.p>30||p.n<1||p.n>20||p.a>255||p.b>255||p.c>255||p.d>255)return 1;
    uint64_t size=1ULL<<(32-p.p),net=((p.a<<24)|(p.b<<16)|(p.c<<8)|p.d)&~(size-1),start=net;
    len+=sprintf(report+len,"Base Network      : " DOT "/%d\nSubnets Requested : %d\n",IP(net),p.p,p.n);
    int b=0;while((1<<b)<p.n)b++;int prefix=p.p+b,count=1<<b;
    if(prefix>30){len+=sprintf(report+len,"Not enough host bits\n");count=0;}
    uint64_t block=count?1ULL<<(32-prefix):0;
    if(count)len+=sprintf(report+len,"Subnets Created   : %d\nBorrowed Bits     : %d\nNew Prefix        : /%d\nSubnet Mask       : " DOT "\nHosts per Subnet  : %llu\n",count,b,prefix,IP(0xffffffffULL^(block-1)),(unsigned long long)(block-2));
    for(int i=0;i<count;i++){
        uint64_t end=net+block-1;
        len+=sprintf(report+len,"\nSubnet %d:\n",i+1);
        len+=sprintf(report+len,"  Network ID : " DOT "/%d\n",IP(net),prefix);
        len+=sprintf(report+len,"  First Host : " DOT "\n  Last Host  : " DOT "\n  Broadcast  : " DOT "\n",IP(net+1),IP(end-1),IP(end));net+=block;
    }
    printf("%s",report);sendto(s,report,len,0,(struct sockaddr *)&peer,plen);close(s);return 0;
}
