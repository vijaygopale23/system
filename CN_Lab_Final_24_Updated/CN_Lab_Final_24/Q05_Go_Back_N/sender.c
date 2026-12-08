#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <errno.h>

int main()
{
    int n,w,tt,tp,loss,base=1,next=1,now=0,tx=0,timer=0;
    int ack,t,rto,bits,sent=0;
    char buf[80];
    printf("===== GO BACK N SENDER =====\n");
    printf("Enter frames, window size: ");
    if (scanf("%d%d",&n,&w)!=2 || n<1 || n>100 || w<1 || w>n) return 1;
    printf("Enter Tt and Tp (ms): ");
    if (scanf("%d%d",&tt,&tp)!=2 || tt<1 || tt>10000 || tp<0 || tp>10000) return 1;
    printf("Frame to lose (0 for none): ");
    if (scanf("%d",&loss)!=1 || loss<0 || loss>n) return 1;
    printf("Enter sequence bits: ");if(scanf("%d",&bits)!=1||bits<1||bits>16||w>=(1<<bits))return 1;
    printf("Enter timeout (ms): ");if(scanf("%d",&rto)!=1||rto<w*tt+2*tp)return 1;
    printf("RTT (2Tp): %d ms; ACK cycle (Tt+2Tp): %d ms\n",2*tp,tt+2*tp);

    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0};
    struct timeval tv={0,300000};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(9103);
    addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if (s<0 || setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv))<0) {
        perror("socket/timeout"); return 1;
    }

    while (base<=n) {
        while (next<=n && next<base+w) {
            if (tx<now) tx=now;
            if (next==base) timer=tx+rto;
            printf("Frame %d (Seq %d) sent at %d ms",next,(next-1)%(1<<bits),tx);
            if (next==loss) {
                printf(" (LOST)\n"); loss=0;
            } else {
                sprintf(buf,"%d %d %d %d",next,n,tx+tt+tp,tp);
                if (sendto(s,buf,strlen(buf)+1,0,(struct sockaddr *)&addr,sizeof(addr))<0) {
                    perror("sendto"); close(s); return 1;
                }
                printf("\n");
            }
            tx+=tt; next++;sent++;
        }
        printf("Window [%d-%d], timer expires at %d ms\n",
               base,base+w-1<n?base+w-1:n,timer);
        int k=recvfrom(s,buf,sizeof(buf)-1,0,NULL,NULL);
        if (k<0) {
            if (errno!=EAGAIN && errno!=EWOULDBLOCK) { perror("recvfrom"); close(s); return 1; }
            now=timer>tx?timer:tx;
            printf("TIMEOUT at %d ms: Go back to frame %d\n",now,base);
            next=base;
        } else {
            buf[k]='\0';
            if (sscanf(buf,"%d%d",&ack,&t)!=2) continue;
            if (t>now) now=t;
            printf("ACK %d at %d ms\n",ack,now);
            if (ack>=base && ack<next) {
                base=ack+1;
                timer=now+rto;
            }
        }
        printf("Sender elapsed time: %d ms\n\n",now);
    }
    printf("All frames acknowledged\nTotal transmissions: %d\nRetransmissions: %d\nTotal sender time: %d ms\nUseful link utilization: %.2f%%\n",sent,sent-n,now,100.0*n*tt/now);
    close(s);
    return 0;
}
