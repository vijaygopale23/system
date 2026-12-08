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
    int p = 1;
    while(p <= x)
    {
        if(p == x)
            return 1;
        p = p * 2;
    }
    return 0;
}

int main()
{
    char data[200];
    char parity, manip;
    int manipPos = 0;

    printf("Enter Data Bits : ");
    scanf("%s",data);

    int m = strlen(data);

    printf("Choose Parity (e/o): ");
    scanf(" %c",&parity);

    printf("Manipulate Bit? (y/n): ");
    scanf(" %c",&manip);

    if(manip=='y' || manip=='Y')
    {
        printf("Enter Bit Position to Flip : ");
        scanf("%d",&manipPos);
    }

    int r = 0;

    while(pow(2,r) < (m+r+1))
        r++;

    int n = m+r;

    printf("\nData Bits      : %s\n",data);
    printf("Parity Bits(r) : %d\n",r);
    printf("Code Length(n) : %d\n\n",n);

    // malloc
    int *code = (int *)malloc((n+1)*sizeof(int));

    for(int i=0;i<=n;i++)
        code[i]=0;

    int d = 0;

    printf("Placing Data Bits\n");

    for(int i=n;i>=1;i--)
    {
        if(!isPowerOf2(i))
        {
            code[i] = data[d]-'0';
            printf("Position %d = %d\n",i,code[i]);
            d++;
        }
    }

    // Parity Calculation
    for(int i=0;i<r;i++)
    {
        int p = (int)pow(2,i);
        int xor = 0;

        printf("\nCalculating P%d\n",p);

        for(int j=p;j<=n;j=j+2*p)
        {
            for(int k=j;k<j+p && k<=n;k++)
            {
                xor ^= code[k];
            }
        }

        if(parity=='e' || parity=='E')
            code[p]=xor;
        else
            code[p]=xor^1;

        printf("P%d = %d\n",p,code[p]);
    }

    printf("\nHamming Code Before Manipulation : ");

    char *codestr = (char *)malloc((n+1)*sizeof(char));

    int idx=0;
    for(int i=n;i>=1;i--)
    {
        printf("%d",code[i]);
        codestr[idx++] = code[i]+'0';
    }
    codestr[idx]='\0';

    // Manipulation
    if(manipPos>0 && manipPos<=n)
    {
        code[manipPos] ^= 1;

        printf("\nManipulated Position %d\n",manipPos);

        idx=0;

        printf("New Hamming Code : ");
        for(int i=n;i>=1;i--)
        {
            printf("%d",code[i]);
            codestr[idx++] = code[i]+'0';
        }
        codestr[idx]='\0';
    }

    // realloc (allocate exact size)
    codestr = realloc(codestr,(strlen(codestr)+1));

    char buffer[300];
    sprintf(buffer,"%c,%d,%s",parity,n,codestr);

    struct sockaddr_in receiver;

    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(9100);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    int sock = socket(AF_INET,SOCK_DGRAM,0);

    sendto(sock,buffer,strlen(buffer),0,
           (struct sockaddr*)&receiver,sizeof(receiver));

    printf("\nSent to Receiver : %s\n",buffer);

    free(code);
    free(codestr);
    close(sock);

    return 0;
}
