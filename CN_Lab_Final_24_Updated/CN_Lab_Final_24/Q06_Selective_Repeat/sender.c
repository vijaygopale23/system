#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#include <sys/time.h>
#include <errno.h>
void transmit(int s,struct sockaddr_in peer,int f,int n,int w,int arrival,int tp){
    char b[80];sprintf(b,"%d %d %d %d %d",f,n,w,arrival,tp);
    if(sendto(s,b,strlen(b)+1,0,(struct sockaddr *)&peer,sizeof(peer))<0){perror("sendto");exit(1);}
}
void sending(int s,struct sockaddr_in peer){
    int n,w,tt,tp,loss,base=1,next=1,now=0,tx=0,ack,t;
    int done[101]={0},timer[101]={0}; char b[80];
    printf("Enter frames, window size: ");
    if(scanf("%d%d",&n,&w)!=2||n<1||n>100||w<1||w>n)exit(1);
    printf("Enter Tt and Tp (ms): ");
    if(scanf("%d%d",&tt,&tp)!=2||tt<1||tt>10000||tp<0||tp>10000)exit(1);
    printf("Frame to lose (0 for none): ");if(scanf("%d",&loss)!=1||loss<0||loss>n)exit(1);
    int rto,bits,sent=0;
    printf("Enter sequence bits: ");if(scanf("%d",&bits)!=1||bits<1||bits>16||w>(1<<(bits-1)))exit(1);
    printf("Enter timeout (ms): ");if(scanf("%d",&rto)!=1||rto<w*tt+2*tp)exit(1);
    printf("RTT (2Tp): %d ms; ACK cycle (Tt+2Tp): %d ms\n",2*tp,tt+2*tp);
    struct timeval tv={0,300000};setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
    while(base<=n){
        while(next<=n && next<base+w){
            if(tx<now)tx=now;
            timer[next]=tx+rto;
            printf("Frame %d (Seq %d) sent at %d ms, timer expires %d ms",next,(next-1)%(1<<bits),tx,timer[next]);
            if(next==loss){puts(" (LOST)");loss=0;}
            else {puts("");transmit(s,peer,next,n,w,tx+tt+tp,tp);}
            tx+=tt;next++;sent++;
        }
        printf("Sender window [%d-%d], elapsed %d ms; active timers:",base,base+w-1<n?base+w-1:n,now);
        for(int i=base;i<next;i++)if(!done[i])printf(" P%d=%d",i,timer[i]);puts("");
        int k=recvfrom(s,b,sizeof(b)-1,0,NULL,NULL);
        if(k<0){
            if(errno!=EAGAIN && errno!=EWOULDBLOCK){perror("recvfrom");exit(1);}
            int f=0;
            for(int i=base;i<next;i++)if(!done[i]&&(!f||timer[i]<timer[f]))f=i;
            if(!f)exit(1);
            if(now<timer[f])now=timer[f];if(tx<now)tx=now;
            printf("TIMEOUT %d ms: retransmit ONLY frame %d at %d ms\n",now,f,tx);
            transmit(s,peer,f,n,w,tx+tt+tp,tp);timer[f]=tx+rto;printf("New timer P%d: %d ms\n",f,timer[f]);tx+=tt;sent++;
        }else{
            b[k]=0;if(sscanf(b,"%d%d",&ack,&t)!=2||ack<base||ack>=next)continue;
            if(t>now)now=t;done[ack]=1;
            printf("ACK %d at %d ms; timer stopped\n",ack,now);
            while(base<=n&&done[base])base++;
        }
    }
    printf("Total transmissions: %d\nRetransmissions: %d\nTotal sender time: %d ms\nUseful link utilization: %.2f%%\n",sent,sent-n,now,100.0*n*tt/now);
    tv=(struct timeval){0,0};setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
    sendto(s,"END",4,0,(struct sockaddr *)&peer,sizeof(peer));
}
void receiving(int s){
    int base=1,seen[101]={0},f,n,w,arrival,tp,total=0;char b[80];
    struct sockaddr_in peer;socklen_t len=sizeof(peer);
    puts("Waiting for peer...");
    while(1){
        int k=recvfrom(s,b,sizeof(b)-1,0,(struct sockaddr *)&peer,&len);
        if(k<=0)exit(1);b[k]=0;
        if(!strcmp(b,"END"))break;
        if(sscanf(b,"%d%d%d%d%d",&f,&n,&w,&arrival,&tp)!=5||n<1||n>100||f<1||f>n||w<1||w>n)exit(1);
        printf("Receiver window [%d-%d]: frame %d at %d ms",base,base+w-1<n?base+w-1:n,f,arrival);
        if(f>=base&&f<base+w){seen[f]=1;puts(f==base?" ACCEPTED":" BUFFERED");}
        else if(f<base)puts(" DUPLICATE");else{puts(" OUTSIDE WINDOW");continue;}
        while(base<=n&&seen[base]){printf("Delivered frame %d\n",base);base++;}
        if(arrival>total)total=arrival;
        printf("ACK %d sent, receiver elapsed %d ms\n",f,total);
        sprintf(b,"%d %d",f,arrival+tp);
        sendto(s,b,strlen(b)+1,0,(struct sockaddr *)&peer,len);
    }
    printf("Total receiver time: %d ms\n",total);
}

int main(void){
    int s=socket(AF_INET,SOCK_DGRAM,0);
    struct sockaddr_in addr={0},peer={0};
    addr.sin_family=peer.sin_family=AF_INET;
    addr.sin_port=htons(9306);peer.sin_port=htons(9406);
    addr.sin_addr.s_addr=peer.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||bind(s,(struct sockaddr *)&addr,sizeof(addr))<0){perror("bind");return 1;}
    sending(s,peer); receiving(s);
    close(s);return 0;
}
