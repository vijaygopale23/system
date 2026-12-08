#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int main(void){char buf[100];int n=0;printf("Enter message: ");if(!fgets(buf,sizeof(buf),stdin))return 1;while(buf[n]&&buf[n]!='\n')n++;buf[n]=0;
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9302);
    addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||sendto(s,buf,n+1,0,(struct sockaddr *)&addr,sizeof(addr))<0){perror("sendto");return 1;}
    close(s);printf("Message sent: %s\n",buf);return 0;}
