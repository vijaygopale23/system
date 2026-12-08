#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int main(void){
    char spread[1101]={0},pn[]="10110111000",data[101]={0};int n=0;
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9308);
    addr.sin_addr.s_addr=INADDR_ANY;
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("bind");return 1;}
    puts("Waiting for sender...");
    int k=recvfrom(s,spread,1100,0,NULL,NULL);
    close(s);if(k<=0)return 1;
    if(k%11)return 1;printf("Received Spread Data: %s\nDespreading Process:\n",spread);
    for(int i=0;i<k;i+=11){int ones=0;printf("Received bits: %.*s\nXOR Result: ",11,spread+i);
        for(int j=0;j<11;j++){int v=spread[i+j]!=pn[j];ones+=v;printf("%d",v);}
        data[n++]=ones<6?'1':'0';printf("\nRecovered Bit: %c\n",data[n-1]);
    }
    printf("Recovered Original Data: %s\n",data);return 0;
}
