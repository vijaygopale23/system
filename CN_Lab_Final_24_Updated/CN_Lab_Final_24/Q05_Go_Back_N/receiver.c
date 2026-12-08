#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int expected=1,seq,n,arrival,tp,discard=0;
    char buf[80];
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0},sender;
    socklen_t len=sizeof(sender);
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9103);
    addr.sin_addr.s_addr=INADDR_ANY;
    if (s<0 || bind(s,(struct sockaddr *)&addr,sizeof(addr))<0) {
        perror("socket/bind"); return 1;
    }
    printf("===== GO BACK N RECEIVER =====\nWaiting for sender...\n");
    while (1) {
        int k=recvfrom(s,buf,sizeof(buf)-1,0,(struct sockaddr *)&sender,&len);
        if (k<0) { perror("recvfrom"); close(s); return 1; }
        buf[k]='\0';
        if (sscanf(buf,"%d%d%d%d",&seq,&n,&arrival,&tp)!=4) continue;
        printf("Window [%d], frame %d at %d ms: ",expected,seq,arrival);
        if (seq==expected) {
            printf("ACCEPTED\n"); expected++;
        } else {puts("DISCARDED");discard++;}
        printf("ACK %d sent at %d ms\n",expected-1,arrival);
        sprintf(buf,"%d %d",expected-1,arrival+tp);
        if (sendto(s,buf,strlen(buf)+1,0,(struct sockaddr *)&sender,len)<0) {
            perror("sendto"); close(s); return 1;
        }
        printf("Receiver elapsed time: %d ms\n\n",arrival);
        if (expected>n) break;
    }
    printf("All frames received\nReceived: %d\nDiscarded: %d\nTotal receiver time: %d ms\n",expected-1,discard,arrival);
    close(s);
    return 0;
}
