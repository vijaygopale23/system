#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>

#define PORT 8080

int my_strlen(char str[])
{
    int i=0;
    while(str[i]!='\0')
        i++;
    return i;
}

void my_strcpy(char dest[], char src[])
{
    int i=0;
    while(src[i]!='\0')
    {
        dest[i]=src[i];
        i++;
    }
    dest[i]='\0';
}

struct Packet
{
    char key[100];
    char finalData[300];
};

int main()
{
    struct sockaddr_in receiver,sender;
    socklen_t len = sizeof(sender);

    receiver.sin_family = AF_INET;
    receiver.sin_port   = htons(PORT);
    receiver.sin_addr.s_addr = INADDR_ANY;

    int sock = socket(AF_INET,SOCK_DGRAM,0);

    bind(sock,(struct sockaddr*)&receiver,sizeof(receiver));

    struct Packet packet;

    printf("Waiting for Sender...\n");

    recvfrom(sock,&packet,sizeof(packet),0,
            (struct sockaddr*)&sender,&len);

    int keyLen = my_strlen(packet.key);
    int dataLen = my_strlen(packet.finalData);
    int n = keyLen-1;

    char *received = (char *)malloc((dataLen+1)*sizeof(char));

    my_strcpy(received,packet.finalData);

    printf("\nReceived Data : %s\n",received);
    printf("Generator Key : %s\n",packet.key);

    int pos=0;

    while(pos <= dataLen-keyLen)
    {
        while(pos<dataLen && received[pos]=='0')
            pos++;

        if(pos>dataLen-keyLen)
            break;

        printf("\nXOR at Position %d\n",pos);

        for(int j=0;j<keyLen;j++)
        {
            if(received[pos+j]==packet.key[j])
                received[pos+j]='0';
            else
                received[pos+j]='1';
        }

        printf("After XOR : %s\n",received);

        pos++;
    }

    printf("\nRemainder : ");

    int error=0;

    for(int i=dataLen-n;i<dataLen;i++)
    {
        printf("%c",received[i]);

        if(received[i]!='0')
            error=1;
    }

    printf("\n");

    if(error==0)
    {
        printf("\nData Accepted (No Error Detected)\n");
    }
    else
    {
        printf("\nData Rejected (Error Detected)\n");
    }

    free(received);

    close(sock);
}

