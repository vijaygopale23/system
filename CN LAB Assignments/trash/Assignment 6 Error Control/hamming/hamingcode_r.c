#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<math.h>

int isPowerOf2(int x)
{
    int p=1;

    while(p<=x)
    {
        if(p==x)
            return 1;

        p = p*2;
    }

    return 0;
}

int main()
{
    int sock;
    struct sockaddr_in receiver,sender;

    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(9100);
    receiver.sin_addr.s_addr = INADDR_ANY;

    sock = socket(AF_INET,SOCK_DGRAM,0);

    bind(sock,(struct sockaddr*)&receiver,sizeof(receiver));

    socklen_t len = sizeof(sender);

    char buffer[300];

    printf("Waiting For Sender...\n");

    int bytes = recvfrom(sock,buffer,sizeof(buffer)-1,0,
                        (struct sockaddr*)&sender,&len);

    buffer[bytes]='\0';

    char parity;
    int n;
    char codeword[200];

    sscanf(buffer,"%c,%d,%s",&parity,&n,codeword);

    printf("\nReceived Message : %s\n",buffer);
    printf("Codeword Length  : %d\n",n);

    int *code = (int *)malloc((n+1)*sizeof(int));

    int idx=0;

    for(int i=n;i>=1;i--)
        code[i]=codeword[idx++]-'0';

    int r=0;

    while(pow(2,r)<=n)
        r++;

    int error=0;

    printf("\nChecking Parity Bits\n");

    for(int i=0;i<r;i++)
    {
        int p=(int)pow(2,i);

        if(p>n)
            break;

        int xor=0;

        for(int j=p;j<=n;j=j+2*p)
        {
            for(int k=j;k<j+p && k<=n;k++)
                xor ^= code[k];
        }

        int mismatch;

        if(parity=='e'||parity=='E')
            mismatch=xor;
        else
            mismatch=xor^1;

        printf("P%d Check = %d\n",p,mismatch);

        error += mismatch*p;
    }

    if(error==0)
    {
        printf("\nNo Error Detected.\n");
    }
    else
    {
        printf("\nError Found At Position %d\n",error);

        code[error]^=1;
    }

    printf("\nCorrected Codeword : ");

    char *corrected = malloc((n+1)*sizeof(char));

    idx=0;

    for(int i=n;i>=1;i--)
    {
        printf("%d",code[i]);
        corrected[idx++]=code[i]+'0';
    }

    corrected[idx]='\0';

    corrected = realloc(corrected,(strlen(corrected)+1));

    printf("\n\nOriginal Data Bits : ");

    for(int i=n;i>=1;i--)
    {
        if(!isPowerOf2(i))
            printf("%d",code[i]);
    }

    printf("\n");

    free(code);
    free(corrected);
    close(sock);

    return 0;
}

