#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void){
    int expected=0,f,seq,arrival,tp,total=0,last=0;char b[80];
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0},peer;socklen_t len=sizeof(peer);
    addr.sin_family=AF_INET;addr.sin_port=htons(9310);addr.sin_addr.s_addr=INADDR_ANY;
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("bind");return 1;}
    puts("Waiting for sender...");
    while(1){
        int k=recvfrom(s,b,sizeof(b)-1,0,(struct sockaddr *)&peer,&len);if(k<=0)break;b[k]=0;
        if(!strcmp(b,"END"))break;
        if(sscanf(b,"%d%d%d%d",&f,&seq,&arrival,&tp)!=4)continue;
        printf("Receiver window [%d]: frame %d (seq %d) at %d ms",last+1,f,seq,arrival);
        if(seq==expected){puts(" ACCEPTED");expected^=1;last=f;}else puts(" DUPLICATE");
        total=arrival;printf("ACK %d sent; receiver elapsed %d ms\n",expected^1,total);
        sprintf(b,"%d %d",expected^1,arrival+tp);
        sendto(s,b,strlen(b)+1,0,(struct sockaddr *)&peer,len);
    }
    printf("Total receiver time: %d ms\n",total);close(s);return 0;
}
