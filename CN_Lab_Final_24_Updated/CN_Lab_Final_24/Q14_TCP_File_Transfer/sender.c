#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
int transfer(int s,void *buf,int n,int writing){char *p=buf;while(n){int k=writing?send(s,p,n,0):recv(s,p,n,0);if(k<=0)return 0;p+=k;n-=k;}return 1;}
int main(int argc,char **argv){
    int choice;char name[100]={0};
    printf("===== TCP FILE TRANSFER =====\n1. Text File\n2. Audio File\n3. Video File\nEnter choice: ");
    if(scanf("%d",&choice)!=1||choice<1||choice>3)return 1;
    printf("Enter filename: ");if(scanf("%99s",name)!=1)return 1;
    FILE *f=fopen(name,"rb");if(!f){perror("file");return 1;}
    if(fseek(f,0,SEEK_END))return 1;long size=ftell(f);rewind(f);if(size<0||size>1000000000)return 1;
    printf("Filename: %s\nFile Size: %ld bytes\nProtocol: TCP\n",name,size);
    int s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9314);addr.sin_addr.s_addr=inet_addr(argc>1?argv[1]:"127.0.0.1");
    if(s<0||connect(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("connect");return 1;}
    uint32_t head[2]={htonl(choice),htonl(size)};char b[1024];int k,total=0;
    if(!transfer(s,head,8,1)||!transfer(s,name,100,1))return 1;
    while((k=fread(b,1,sizeof(b),f))>0){if(!transfer(s,b,k,1))return 1;total+=k;}
    if(ferror(f)||total!=size)return 1;fclose(f);
    if(!transfer(s,b,1,0)||b[0]!='K')return 1;
    printf("Bytes Sent: %d\nProgress: 100%%\nReceiver Confirmation: SUCCESS\nFile transferred successfully.\n",total);close(s);return 0;
}
