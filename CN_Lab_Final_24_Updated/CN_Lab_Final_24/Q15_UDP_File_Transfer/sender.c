#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/time.h>
int packet(int s,struct sockaddr_in addr,void *b,int n,unsigned seq){uint32_t a;
    for(int tries=0;tries<8;tries++){
        if(sendto(s,b,n,0,(struct sockaddr *)&addr,sizeof(addr))<0)return 0;
        if(recvfrom(s,&a,4,0,NULL,NULL)==4&&ntohl(a)==seq)return 1;
        printf("Timeout: retry packet %u\n",seq);
    }return 0;
}
int main(int argc,char **argv){
    int choice;char name[100]={0};
    printf("===== UDP FILE TRANSFER =====\n1. Script File\n2. Text File\n3. Audio File\n4. Video File\nEnter choice: ");
    if(scanf("%d",&choice)!=1||choice<1||choice>4)return 1;
    printf("Enter filename: ");if(scanf("%99s",name)!=1)return 1;
    FILE *f=fopen(name,"rb");if(!f){perror("file");return 1;}
    if(fseek(f,0,SEEK_END))return 1;long size=ftell(f);rewind(f);if(size<0||size>1000000000)return 1;
    printf("Filename: %s\nFile Size: %ld bytes\nProtocol: UDP\n",name,size);
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0};struct timeval tv={0,300000};
    addr.sin_family=AF_INET;addr.sin_port=htons(9315);addr.sin_addr.s_addr=inet_addr(argc>1?argv[1]:"127.0.0.1");
    if(s<0||setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv))<0)return 1;
    struct {uint32_t seq,choice,size;char name[100];} head={0,htonl(choice),htonl(size),{0}};
    for(int i=0;name[i];i++)head.name[i]=name[i];if(!packet(s,addr,&head,sizeof(head),0))return 1;
    struct {uint32_t seq;char data[1024];} p;unsigned seq=1;int k,total=0;
    do{k=fread(p.data,1,sizeof(p.data),f);if(ferror(f))return 1;p.seq=htonl(seq);
        if(!packet(s,addr,&p,k+4,seq))return 1;
        printf("Packet %u sent (%d bytes), ACK %u received\n",seq,k,seq);seq++;total+=k;
    }while(k);fclose(f);
    printf("Total Bytes Sent: %d\nTransfer Completed\n",total);close(s);return total!=size;
}
