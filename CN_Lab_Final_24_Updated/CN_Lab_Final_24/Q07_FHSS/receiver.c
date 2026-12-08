#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int hop[8]={4,1,5,7,2,3,0,6};
void code(int h){printf("%d%d%d",h/4,(h/2)%2,h%2);}
void sequence(void){for(int i=0;i<8;i++){printf("Hop %d -> ",i+1);code(hop[i]);printf(" -> %d kHz\n",200+100*hop[i]);}}
int main(void){
    int p[2],k,i=0;char data[101]={0};
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9307);addr.sin_addr.s_addr=INADDR_ANY;
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("bind");return 1;}
    puts("FHSS Receiver Hop Sequence:");sequence();puts("Waiting for transmission...");
    while((k=recvfrom(s,p,sizeof(p),0,NULL,NULL))>0){
        if(k!=sizeof(p)||i>=100||p[0]<0||p[0]>1||p[1]!=hop[i%8]){puts("Hop rejected");return 1;}
        printf("Hop %d | Data = %d | Hop Code = ",i+1,p[0]);code(p[1]);printf(" | Frequency = %d kHz | Accepted\n",200+100*p[1]);data[i++]='0'+p[0];
    }
    if(k<0)return 1;printf("END packet received.\nRecovered Original Data: %s\n",data);close(s);return 0;
}
