#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#include <stdint.h>
uint32_t word(unsigned char *p,int little){
    uint32_t v=0;for(int i=0;i<4;i++)v=(v<<8)|p[little?3-i:i];return v;
}
int main(int argc,char **argv){
    if(argc!=2){puts("Usage: ./s capture.pcap");return 1;}
    FILE *f=fopen(argv[1],"rb");if(!f){perror(argv[1]);return 1;}
    unsigned char h[24],b[16384];if(fread(h,1,24,f)!=24)return 1;
    uint32_t magic=word(h,0);int little=magic==0xd4c3b2a1||magic==0x4d3cb2a1;
    if(!little&&magic!=0xa1b2c3d4&&magic!=0xa1b23c4d){puts("Use classic pcap, not pcapng");return 1;}
    if(word(h+20,little)!=1){puts("Ethernet capture required");return 1;}
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9318);addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0)return 1;int count=0;
    while(fread(h,1,16,f)==16){
        uint32_t n=word(h+8,little);if(n>sizeof(b)||n<14||fread(b,1,n,f)!=n){puts("Invalid or unsupported packet length");return 1;}
        if(sendto(s,b,n,0,(struct sockaddr *)&addr,sizeof(addr))!=(int)n)return 1;
        printf("Sent captured frame %d (%u bytes)\n",++count,n);
        usleep(10000);
    }
    sendto(s,"",0,0,(struct sockaddr *)&addr,sizeof(addr));fclose(f);close(s);return 0;
}
