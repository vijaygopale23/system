#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buf[4096]={0};
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9301);
    addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0 || bind(s,(struct sockaddr *)&addr,sizeof(addr))<0) {perror("bind");return 1;}
    puts("Waiting for sender...");
    int k=recvfrom(s,buf,sizeof(buf)-1,0,NULL,NULL);
    close(s);
    if(k<=0) {perror("recvfrom");return 1;}
    printf("Received: %s\n",buf);
    return 0;
}
