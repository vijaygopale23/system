#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int sendall(int s,char *b,int n){int k;while(n){k=send(s,b,n,0);if(k<=0)return 0;b+=k;n-=k;}return 1;}
int main(void){char buf[100]={0},reply[100]={0};int n=0;
    int s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9313);addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||connect(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("connect");return 1;}
    puts("Connected to server.");printf("Enter message: ");if(!fgets(buf,sizeof(buf),stdin))return 1;while(buf[n]&&buf[n]!='\n')n++;buf[n]=0;
    if(!sendall(s,buf,n+1))return 1;printf("Message sent: %s\n",buf);
    int k=0;while(k<99&&recv(s,reply+k,1,0)==1&&reply[k])k++;printf("Received: %s\n",reply);close(s);return 0;}
