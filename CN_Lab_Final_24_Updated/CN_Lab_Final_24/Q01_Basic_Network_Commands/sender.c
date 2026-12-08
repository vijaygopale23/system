#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buf[]="Hello from UDP"; puts("Sending UDP test message");
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9301);
    addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0 || sendto(s,buf,strlen(buf)+1,0,(struct sockaddr *)&addr,sizeof(addr))<0) {perror("sendto");return 1;}
    close(s);
    return 0;
}
