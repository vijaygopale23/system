#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int main(void){char buf[403],data[201];int j=0;
    int s=socket(AF_INET,SOCK_STREAM,0),one=1;struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9321);addr.sin_addr.s_addr=INADDR_ANY;
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one));
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0||listen(s,5)<0){perror("server");return 1;}
    puts("Waiting for sender...");int c=accept(s,NULL,NULL);if(c<0)return 1;
    int n=0,k;while(n<(int)sizeof(buf)-1&&(k=recv(c,buf+n,sizeof(buf)-1-n,0))>0)n+=k;
    close(c);close(s);buf[n]=0;
    if(n<2||buf[0]!='F'||buf[n-1]!='F')return 1;printf("Received Frame: %s\n",buf);
    for(int i=1;i<n-1;i++){if(buf[i]=='E'){if(++i>=n-1)return 1;}else if(buf[i]=='F')return 1;if(j>=200)return 1;data[j++]=buf[i];}
    data[j]=0;printf("Recovered Data: %s\n",data);return 0;
}
