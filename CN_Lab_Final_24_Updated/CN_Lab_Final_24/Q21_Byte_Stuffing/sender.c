#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int sendall(int s,char *b,int n){int k;while(n){k=send(s,b,n,0);if(k<=0)return 0;b+=k;n-=k;}return 1;}
int main(void){char data[201],buf[403];int n=0;
    printf("Enter data: ");if(!fgets(data,sizeof(data),stdin))return 1;
    buf[n++]='F';for(int i=0;data[i]&&data[i]!='\n';i++){if(data[i]=='F'||data[i]=='E')buf[n++]='E';buf[n++]=data[i];}
    buf[n++]='F';buf[n]=0;printf("Flag: F, Escape: E\nStuffed Data: %.*s\nFinal Frame: %s\n",n-2,buf+1,buf);
    int s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9321);addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||connect(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("connect");return 1;}
    if(!sendall(s,buf,n))return 1;close(s);return 0;
}
