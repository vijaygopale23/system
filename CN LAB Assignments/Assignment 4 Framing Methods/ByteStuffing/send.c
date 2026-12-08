#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

int main()
{
    int senderSocket;
    struct sockaddr_in server;

    char data[200];
    char frame[400];

    char FLAG = 'F';
    char ESC = 'E';

    int i;
    int j = 0;
    int count = 0;

    // Create socket
    senderSocket = socket(AF_INET, SOCK_STREAM, 0);

    if(senderSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    // Receiver details
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to receiver
    if(connect(senderSocket,
               (struct sockaddr *)&server,
               sizeof(server)) < 0)
    {
        printf("Connection failed\n");
        return 1;
    }

    printf("Connected to receiver.\n");

    // Get data
    printf("Enter data: ");
    fgets(data, sizeof(data), stdin);

    // Remove newline using for loop
    for(i = 0; data[i] != '\0'; i++)
    {
        if(data[i] == '\n')
        {
            data[i] = '\0';
            break;
        }
    }

    // Add starting FLAG
    frame[j++] = FLAG;

    // Byte stuffing
    for(i = 0; data[i] != '\0'; i++)
    {
        if(data[i] == FLAG)
        {
            // Add ESC before FLAG
            frame[j++] = ESC;
            frame[j++] = FLAG;
        }
        else if(data[i] == ESC)
        {
            // Add ESC before ESC
            frame[j++] = ESC;
            frame[j++] = ESC;
        }
        else
        {
            frame[j++] = data[i];
        }
    }

    // Add ending FLAG
    frame[j++] = FLAG;

    frame[j] = '\0';

    printf("\nOriginal Data: %s\n", data);
    printf("Frame Sent: %s\n", frame);

    // Send frame
    send(senderSocket, frame, j, 0);

    printf("Frame sent successfully.\n");

    // Tell receiver that sending is complete
    shutdown(senderSocket, SHUT_WR);

    close(senderSocket);

    return 0;
}
