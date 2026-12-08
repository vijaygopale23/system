#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int sendall(int s,char *b,int n){int k;while(n){k=send(s,b,n,0);if(k<=0)return 0;b+=k;n-=k;}return 1;}
int main(void){
    char data[201],buf[402];int n=0,i=0;
    printf("Enter sentence: ");if(!fgets(data,sizeof(data),stdin))return 1;
    while(data[i]&&data[i]!='\n'){
        while(data[i]==' ')i++;int start=i;
        while(data[i]&&data[i]!=' '&&data[i]!='\n')i++;
        if(i==start)break;int count=i-start+1;buf[n++]=count;
        printf("Frame: %.*s, Byte Count: %d\n",count-1,data+start,count);
        for(int j=start;j<i;j++)buf[n++]=data[j];
    }
    printf("Final Frame: ");for(int j=0;j<n;){int count=(unsigned char)buf[j++];printf("%d%.*s",count,count-1,buf+j);j+=count-1;}puts("");
    int s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9320);addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||connect(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("connect");return 1;}
    if(!sendall(s,buf,n))return 1;close(s);return 0;
}
