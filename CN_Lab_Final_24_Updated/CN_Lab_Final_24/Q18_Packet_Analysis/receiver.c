#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

unsigned u16(const unsigned char *p){return (p[0]<<8)|p[1];}
unsigned u32(const unsigned char *p){return ((unsigned)p[0]<<24)|((unsigned)p[1]<<16)|(p[2]<<8)|p[3];}
void mac(const unsigned char *p){for(int i=0;i<6;i++)printf("%s%02X",i?":":"",p[i]);}
void ip(const unsigned char *p){printf("%u.%u.%u.%u",p[0],p[1],p[2],p[3]);}
void analyse(unsigned char *b,int n){
    if(n<14){puts("Truncated Ethernet");return;}
    printf("Ethernet destination: ");mac(b);printf("\nEthernet source: ");mac(b+6);
    unsigned type=u16(b+12);int off=14;
    printf("\nEtherType: 0x%04X\n",type);
    while((type==0x8100||type==0x88a8)&&n>=off+4){printf("VLAN ID: %u\n",u16(b+off)&4095);type=u16(b+off+2);off+=4;}
    if(type!=0x0800){puts("Not IPv4");return;}
    unsigned char *p=b+off;int cap=n-off;
    if(cap<20||p[0]>>4!=4){puts("Truncated/invalid IPv4");return;}
    int ihl=(p[0]&15)*4,total=u16(p+2),proto=p[9];
    if(ihl<20||ihl>cap||total<ihl){puts("Invalid IPv4 length");return;}
    printf("IPv4 source: ");ip(p+12);printf("\nIPv4 destination: ");ip(p+16);
    printf("\nIHL: %d bytes, Total length: %d, TTL: %u, Protocol: %d, Checksum: 0x%04X\n",ihl,total,p[8],proto,u16(p+10));
    if(u16(p+6)&0x1fff){puts("Noninitial IPv4 fragment");return;}
    int avail=(total<cap?total:cap)-ihl;p+=ihl;
    if(proto==6&&avail>=20){
        int th=(p[12]>>4)*4;if(th<20||th>avail){puts("Truncated/invalid TCP header");return;}
        printf("TCP source port: %u, destination port: %u\n",u16(p),u16(p+2));
        printf("TCP sequence: %u, ACK number: %u, header: %d bytes, flags: 0x%02X, window: %u, checksum: 0x%04X\n",u32(p+4),u32(p+8),th,p[13],u16(p+14),u16(p+16));
    }else if(proto==17&&avail>=8){
        printf("UDP source port: %u, destination port: %u, length: %u, checksum: 0x%04X\n",u16(p),u16(p+2),u16(p+4),u16(p+6));
    }else puts("Other transport or truncated header");
}
int main(void){
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0};unsigned char b[16384];
    addr.sin_family=AF_INET;addr.sin_port=htons(9318);addr.sin_addr.s_addr=INADDR_ANY;
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("bind");return 1;}
    puts("Waiting for Ethernet frames...");int k,i=0;
    while((k=recvfrom(s,b,sizeof(b),0,NULL,NULL))>0){printf("\n--- Frame %d (%d bytes) ---\n",++i,k);analyse(b,k);}
    printf("Analysed %d frames\n",i);close(s);return k<0;
}
