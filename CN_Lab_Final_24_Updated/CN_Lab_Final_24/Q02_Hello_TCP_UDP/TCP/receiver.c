#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int sendall(int s,char *b,int n){int k;while(n){k=send(s,b,n,0);if(k<=0)return 0;b+=k;n-=k;}return 1;}
int main(void){char buf[100]={0},reply[100]={0};int n=0;
    int s=socket(AF_INET,SOCK_STREAM,0),one=1;struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9302);addr.sin_addr.s_addr=INADDR_ANY;
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one));
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0||listen(s,5)<0)return 1;
    puts("Waiting for sender...");int c=accept(s,NULL,NULL);if(c<0)return 1;
    while(n<99&&recv(c,buf+n,1,0)==1&&buf[n])n++;
    printf("Message received: %s\n",buf);
    close(c);close(s);return 0;}
