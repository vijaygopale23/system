#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
int main(void){
    char data[101],pn[]="10110111000",spread[1101]={0};int n=0;
    printf("Enter binary data: ");if(scanf("%100s",data)!=1)return 1;
    printf("Spreading Code: %s\nSpreading Process:\n",pn);
    for(int i=0;data[i];i++){
        if(data[i]!='0'&&data[i]!='1')return 1;printf("%c -> ",data[i]);
        for(int j=0;j<11;j++){spread[n]='0'+((pn[j]-'0')^(data[i]=='0'));putchar(spread[n++]);}puts("");
    }
    printf("Final Spread Data: %s\n",spread);
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9308);
    addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||sendto(s,spread,n,0,(struct sockaddr *)&addr,sizeof(addr))<0){perror("sendto");return 1;}
    close(s);
    puts("Complete spread data sent to receiver.");return 0;
}
