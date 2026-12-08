#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#include <sys/time.h>
int main(void){
    int n,tt,tp,loss,now=0,seq=0,ack,t,rto,sent=0;char b[80];
    int transmitted[101]={0},outstanding[101]={0},acknowledge[101]={0};
    int mode=1,w,bits;
    printf("Enter sender window size (1): ");if(scanf("%d",&w)!=1||w!=1)return 1;
    printf("Enter sequence bits (1): ");if(scanf("%d",&bits)!=1||bits!=1)return 1;
    printf("Enter number of frames: ");if(scanf("%d",&n)!=1||n<1||n>100)return 1;
    printf("Enter Tt and Tp (ms): ");if(scanf("%d%d",&tt,&tp)!=2||tt<1||tt>10000||tp<0||tp>10000)return 1;
    printf("Frame to lose (0 for none): ");if(scanf("%d",&loss)!=1||loss<0||loss>n)return 1;
    printf("Enter timeout (ms): ");if(scanf("%d",&rto)!=1||rto<=tt+2*tp)return 1;
    printf("Sender window size: 1; Receiver window size: 1\nRTT (2Tp): %d ms; ACK cycle (Tt+2Tp): %d ms\n",2*tp,tt+2*tp);
    int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in addr={0};struct timeval tv={0,300000};
    addr.sin_family=AF_INET;addr.sin_port=htons(9310);addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(s<0||setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv))<0){perror("socket");return 1;}
    for(int f=1;f<=n;){
        transmitted[f]++;outstanding[f]=1;sent++;
        printf("Window [%d]: frame %d (seq %d) at %d ms; timer %d ms\n",f,f,seq,now,now+rto);
        printf("Transmitted:");for(int i=1;i<=n;i++)printf(" %d",transmitted[i]);
        printf("\nOutstanding:");for(int i=1;i<=n;i++)printf(" %d",outstanding[i]);
        printf("\nAcknowledge:");for(int i=1;i<=n;i++)printf(" %d",acknowledge[i]);puts("");
        if(f==loss){puts("Frame LOST");loss=0;}
        else{sprintf(b,"%d %d %d %d",f,seq,now+tt+tp,tp);sendto(s,b,strlen(b)+1,0,(struct sockaddr *)&addr,sizeof(addr));}
        int k=recvfrom(s,b,sizeof(b)-1,0,NULL,NULL);
        if(k<=0){now+=rto;printf("TIMEOUT at %d ms\n",now);if(!mode){puts("No ARQ: transmission stopped");break;}puts("Retransmitting same frame");continue;}
        b[k]=0;if(sscanf(b,"%d%d",&ack,&t)!=2||ack!=seq)continue;
        now=t;outstanding[f]=0;acknowledge[f]=1;
        printf("ACK %d at %d ms; timer stopped; sender elapsed %d ms\n",ack,now,now);
        printf("Transmitted:");for(int i=1;i<=n;i++)printf(" %d",transmitted[i]);
        printf("\nOutstanding:");for(int i=1;i<=n;i++)printf(" %d",outstanding[i]);
        printf("\nAcknowledge:");for(int i=1;i<=n;i++)printf(" %d",acknowledge[i]);puts("");
        seq^=1;f++;
    }
    printf("Total transmissions: %d\nTotal sender time: %d ms\n",sent,now);
    sendto(s,"END",4,0,(struct sockaddr *)&addr,sizeof(addr));close(s);return 0;
}
