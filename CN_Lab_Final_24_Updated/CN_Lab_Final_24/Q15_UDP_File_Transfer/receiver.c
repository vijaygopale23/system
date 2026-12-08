#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/time.h>
int main(void){
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0},peer;socklen_t len=sizeof(peer);
    addr.sin_family=AF_INET;addr.sin_port=htons(9315);addr.sin_addr.s_addr=INADDR_ANY;
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("bind");return 1;}
    puts("Waiting for sender...");
    struct {uint32_t seq,choice,size;char name[100];} head;
    if(recvfrom(s,&head,sizeof(head),0,(struct sockaddr *)&peer,&len)!=sizeof(head)||head.seq!=0)return 1;
    unsigned choice=ntohl(head.choice),size=ntohl(head.size),expected=1,total=0;head.name[99]=0;
    char *out[]={"received.sh","received.txt","received.mp3","received.mp4"};if(choice<1||choice>4||size>1000000000)return 1;
    FILE *f=fopen(out[choice-1],"wb");if(!f)return 1;
    printf("Received Filename: %s\nExpected Bytes: %u\n",head.name,size);
    sendto(s,&head.seq,4,0,(struct sockaddr *)&peer,len);
    struct {uint32_t seq;char data[1024];} p;int k;
    while(1){k=recvfrom(s,&p,sizeof(p),0,(struct sockaddr *)&peer,&len);if(k<4)continue;
        unsigned seq=ntohl(p.seq);if(seq>expected)continue;
        if(seq<expected){sendto(s,&p.seq,4,0,(struct sockaddr *)&peer,len);continue;}
        if(total+k-4>size||fwrite(p.data,1,k-4,f)!=(unsigned)(k-4))return 1;total+=k-4;
        if(k==4&&(total!=size||fclose(f)))return 1;
        sendto(s,&p.seq,4,0,(struct sockaddr *)&peer,len);expected++;
        printf("Packet %u received (%d bytes), ACK %u sent\n",seq,k-4,seq);if(k==4)break;
    }
    printf("Total Bytes Received: %u\nFile saved as: %s\nTransfer Successful\n",total,out[choice-1]);
    struct timeval tv={1,0};setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
    while(recvfrom(s,&p,sizeof(p),0,(struct sockaddr *)&peer,&len)>=4)if(ntohl(p.seq)<expected)sendto(s,&p.seq,4,0,(struct sockaddr *)&peer,len);
    close(s);return 0;
}
