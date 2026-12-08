#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
int transfer(int s,void *buf,int n,int writing){char *p=buf;while(n){int k=writing?send(s,p,n,0):recv(s,p,n,0);if(k<=0)return 0;p+=k;n-=k;}return 1;}
int main(void){
    int s=socket(AF_INET,SOCK_STREAM,0),one=1;struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(9314);addr.sin_addr.s_addr=INADDR_ANY;
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one));
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0||listen(s,5)<0){perror("server");return 1;}
    puts("Waiting for sender...");int c=accept(s,NULL,NULL);if(c<0)return 1;
    uint32_t head[2];char name[100],b[1024];char *out[]={"received.txt","received.mp3","received.mp4"};
    if(!transfer(c,head,8,0)||!transfer(c,name,100,0))return 1;name[99]=0;
    unsigned choice=ntohl(head[0]),size=ntohl(head[1]),left=size;if(choice<1||choice>3||size>1000000000)return 1;
    FILE *f=fopen(out[choice-1],"wb");if(!f)return 1;
    while(left){unsigned k=left>sizeof(b)?sizeof(b):left;if(!transfer(c,b,k,0)||fwrite(b,1,k,f)!=k)return 1;left-=k;}
    if(fclose(f)||!transfer(c,"K",1,1))return 1;
    printf("Original File: %s\nReceived File: %s\nExpected Bytes: %u\nReceived Bytes: %u\nFile Size Match: YES\nFile saved successfully.\n",name,out[choice-1],size,size-left);close(c);close(s);return 0;
}
