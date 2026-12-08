#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int main(void){char buf[402];
    int s=socket(AF_INET,SOCK_STREAM,0),one=1;struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9320);addr.sin_addr.s_addr=INADDR_ANY;
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one));
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0||listen(s,5)<0){perror("server");return 1;}
    puts("Waiting for sender...");int c=accept(s,NULL,NULL);if(c<0)return 1;
    int n=0,k;while(n<(int)sizeof(buf)-1&&(k=recv(c,buf+n,sizeof(buf)-1-n,0))>0)n+=k;
    close(c);close(s);buf[n]=0;
    printf("Received Frame: ");for(int j=0;j<n;){int count=(unsigned char)buf[j++];if(count<2||j+count-1>n)return 1;printf("%d%.*s",count,count-1,buf+j);j+=count-1;}puts("");
    for(int j=0;j<n;){int count=(unsigned char)buf[j++];printf("Count = %d -> Data = %.*s\n",count,count-1,buf+j);j+=count-1;}
    printf("Recovered Data: ");for(int j=0;j<n;){int count=(unsigned char)buf[j++];printf("%.*s%s",count-1,buf+j,j+count-1<n?" ":"");j+=count-1;}puts("");return 0;
}
