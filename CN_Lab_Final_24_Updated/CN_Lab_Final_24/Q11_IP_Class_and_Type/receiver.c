#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buf[4096]={0};
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9311);
    addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0 || bind(s,(struct sockaddr *)&addr,sizeof(addr))<0) {perror("bind");return 1;}
    puts("Waiting for sender...");
    int k=recvfrom(s,buf,sizeof(buf)-1,0,NULL,NULL);
    close(s);
    if(k<=0) {perror("recvfrom");return 1;}
    struct in_addr ip; if(inet_pton(AF_INET,buf,&ip)!=1) return 1;
    unsigned x=ntohl(ip.s_addr),a=x>>24,b=(x>>16)&255;
    char cls=a<128?'A':a<192?'B':a<224?'C':a<240?'D':'E';
    const char *type="Ordinary unicast (not RFC1918 private)";
    if(x==0) type="Unspecified";
    else if(x==0xffffffffu) type="Limited broadcast";
    else if(a==0) type="Reserved this-network";
    else if(a==127) type="Loopback";
    else if(a==10 || (a==172 && b>=16 && b<=31) || (a==192 && b==168)) type="Private unicast";
    else if(a==169 && b==254) type="Link-local";
    else if(a>=224 && a<240) type="Multicast";
    else if(a>=240) type="Reserved";
    else if(a==100 && b>=64 && b<=127) type="Shared address space (CGNAT)";
    else if((x>>8)==0xc00002 || (x>>8)==0xc63364 || (x>>8)==0xcb0071) type="Documentation";
    printf("IP address: %s\nClass: %c\nType: %s\n",buf,cls,type);
    if(cls=='A'||cls=='B'||cls=='C'){
        int p=cls=='A'?8:cls=='B'?16:24;unsigned mask=0xffffffffu<<(32-p),net=x&mask,end=net|~mask;
        printf("Network ID bits: %d\nHost ID bits: %d\n",p,32-p);
        unsigned a[5]={mask,net,net+1,end-1,end};char *labels[]={"Default mask","Network address","First usable host","Last usable host","Broadcast address"};
        for(int i=0;i<5;i++)printf("%s: %u.%u.%u.%u\n",labels[i],a[i]>>24,(a[i]>>16)&255,(a[i]>>8)&255,a[i]&255);
        printf("Total usable hosts: %u\n",~mask-1);
    }
    return 0;
}
