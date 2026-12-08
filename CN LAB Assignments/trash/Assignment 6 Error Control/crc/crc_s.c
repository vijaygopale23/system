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
    char data[100], key[100];

    printf("Enter Data Bits : ");
    scanf("%s",data);

    printf("Enter Generator Key : ");
    scanf("%s",key);

    int dataLen = my_strlen(data);
    int keyLen  = my_strlen(key);
    int n = keyLen-1;

    // Dynamic Memory
    char *newData = (char *)malloc((dataLen+n+1)*sizeof(char));

    my_strcpy(newData,data);

    for(int i=dataLen;i<dataLen+n;i++)
        newData[i]='0';

    newData[dataLen+n]='\0';

    printf("\nNew Data (Append %d Zeros) : %s\n",n,newData);

    int totalLen = my_strlen(newData);
    int pos=0;

    while(pos <= totalLen-keyLen)
    {
        while(pos<totalLen && newData[pos]=='0')
            pos++;

        if(pos>totalLen-keyLen)
            break;

        printf("\nXOR at Position %d\n",pos);

        for(int j=0;j<keyLen;j++)
        {
            if(newData[pos+j]==key[j])
                newData[pos+j]='0';
            else
                newData[pos+j]='1';
        }

        printf("After XOR : %s\n",newData);

        pos++;
    }

    char *remainder = (char *)malloc((n+1)*sizeof(char));

    for(int i=0;i<n;i++)
        remainder[i]=newData[totalLen-n+i];

    remainder[n]='\0';

    printf("\nCRC Remainder : %s\n",remainder);

    // Final Data
    my_strcpy(newData,data);

    for(int i=0;i<n;i++)
        newData[dataLen+i]=remainder[i];

    newData[dataLen+n]='\0';

    newData = realloc(newData,(my_strlen(newData)+1));

    printf("Final Data Sent : %s\n",newData);

    struct Packet packet;

    my_strcpy(packet.key,key);
    my_strcpy(packet.finalData,newData);

    struct sockaddr_in receiver;

    receiver.sin_family = AF_INET;
    receiver.sin_port   = htons(PORT);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    int sock = socket(AF_INET,SOCK_DGRAM,0);

    sendto(sock,&packet,sizeof(packet),0,
          (struct sockaddr*)&receiver,sizeof(receiver));

    printf("\nData Sent Successfully.\n");

    free(newData);
    free(remainder);

    close(sock);
}
