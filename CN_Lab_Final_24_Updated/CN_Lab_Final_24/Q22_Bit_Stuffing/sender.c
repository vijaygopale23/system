#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int sendall(int s,char *b,int n){int k;while(n){k=send(s,b,n,0);if(k<=0)return 0;b+=k;n-=k;}return 1;}
int main(void){char data[201],buf[260]="01111110",flag[]="01111110";int n=8,ones=0,added=0;
    printf("Enter binary data: ");if(scanf("%200s",data)!=1)return 1;
    for(int i=0;data[i];i++){if(data[i]!='0'&&data[i]!='1')return 1;buf[n++]=data[i];ones=data[i]=='1'?ones+1:0;if(ones==5){buf[n++]='0';ones=0;added++;}}
    printf("Original Data: %s\nStuffed Data: %.*s\nInserted Bits: %d\n",data,n-8,buf+8,added);
    for(int i=0;i<8;i++)buf[n++]=flag[i];buf[n]=0;printf("Final Frame: %s\n",buf);
    int s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9322);addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||connect(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("connect");return 1;}
    if(!sendall(s,buf,n))return 1;close(s);return 0;
}
