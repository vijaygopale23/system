#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int hop[8]={4,1,5,7,2,3,0,6};
void code(int h){printf("%d%d%d",h/4,(h/2)%2,h%2);}
void sequence(void){for(int i=0;i<8;i++){printf("Hop %d -> ",i+1);code(hop[i]);printf(" -> %d kHz\n",200+100*hop[i]);}}
int main(void){
    char data[101];int p[2];printf("Enter binary data: ");if(scanf("%100s",data)!=1)return 1;
    for(int i=0;data[i];i++)if(data[i]!='0'&&data[i]!='1')return 1;
    printf("FHSS Transmission\nOriginal Data: %s\nPseudorandom Hop Sequence:\n",data);sequence();
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9307);addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0)return 1;
    for(int i=0;data[i];i++){
        p[0]=data[i]-'0';p[1]=hop[i%8];
        printf("Hop %d | Data = %d | Hop Code = ",i+1,p[0]);code(p[1]);printf(" | Frequency = %d kHz\n",200+100*p[1]);
        if(sendto(s,p,sizeof(p),0,(struct sockaddr *)&addr,sizeof(addr))<0)return 1;
    }
    sendto(s,"",0,0,(struct sockaddr *)&addr,sizeof(addr));puts("All data transmitted successfully.");close(s);return 0;
}
