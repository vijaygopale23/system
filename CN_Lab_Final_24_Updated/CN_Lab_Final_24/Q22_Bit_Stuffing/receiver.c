#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int main(void){char buf[260],data[201],flag[]="01111110";int ones=0,j=0,removed=0;
    int s=socket(AF_INET,SOCK_STREAM,0),one=1;struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9322);addr.sin_addr.s_addr=INADDR_ANY;
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one));
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0||listen(s,5)<0){perror("server");return 1;}
    puts("Waiting for sender...");int c=accept(s,NULL,NULL);if(c<0)return 1;
    int n=0,k;while(n<(int)sizeof(buf)-1&&(k=recv(c,buf+n,sizeof(buf)-1-n,0))>0)n+=k;
    close(c);close(s);buf[n]=0;
    if(n<16)return 1;for(int i=0;i<8;i++)if(buf[i]!=flag[i]||buf[n-8+i]!=flag[i])return 1;
    printf("Received Frame: %s\nFlags Removed: %.*s\n",buf,n-16,buf+8);
    for(int i=8;i<n-8;i++){if(j>=200||(buf[i]!='0'&&buf[i]!='1'))return 1;data[j++]=buf[i];ones=buf[i]=='1'?ones+1:0;if(ones==5){if(++i>=n-8||buf[i]!='0')return 1;ones=0;removed++;}}
    data[j]=0;printf("Stuffed Bits Removed: %d\nRecovered Data: %s\n",removed,data);return 0;
}
