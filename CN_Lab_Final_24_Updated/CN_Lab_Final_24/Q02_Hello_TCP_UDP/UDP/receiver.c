#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int main(void){char buf[100]={0};
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9302);
    addr.sin_addr.s_addr=INADDR_ANY;
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("bind");return 1;}
    puts("Waiting for sender...");
    int k=recvfrom(s,buf,sizeof(buf)-1,0,NULL,NULL);
    close(s);if(k<=0)return 1;printf("Message received: %s\n",buf);return 0;}
