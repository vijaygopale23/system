#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

int main()
{
    int serverSocket;
    int clientSocket;

    struct sockaddr_in server;
    struct sockaddr_in client;

    char frame[400];
    char data[200];

    char FLAG = 'F';
    char ESC = 'E';

    int bytesReceived;
    int i;
    int j = 0;
    int frameLength = 0;

    // Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if(serverSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    // Server details
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if(bind(serverSocket,
            (struct sockaddr *)&server,
            sizeof(server)) < 0)
    {
        printf("Bind failed\n");
        return 1;
    }

    // Listen
    listen(serverSocket, 5);

    printf("Waiting for sender...\n");

    // Accept connection
    socklen_t clientSize = sizeof(client);

    clientSocket = accept(serverSocket,
                           (struct sockaddr *)&client,
                           &clientSize);

    if(clientSocket < 0)
    {
        printf("Accept failed\n");
        return 1;
    }

    printf("Sender connected.\n");

    // Receive frame
    bytesReceived = recv(clientSocket,
                         frame,
                         sizeof(frame) - 1,
                         0);

    if(bytesReceived <= 0)
    {
        printf("No data received.\n");
        return 1;
    }

    frame[bytesReceived] = '\0';

    printf("\nReceived Frame: %s\n", frame);

    // Calculate frame length using for loop
    for(i = 0; frame[i] != '\0'; i++)
    {
        frameLength++;
    }

    // Start from after first FLAG
    i = 1;

    // Stop before last FLAG
    while(i < frameLength - 1)
    {
        if(frame[i] == ESC)
        {
            // ESC means next byte is actual data
            i++;

            data[j++] = frame[i];
        }
        else
        {
            data[j++] = frame[i];
        }

        i++;
    }

    data[j] = '\0';

    printf("Original Data: %s\n", data);

    close(clientSocket);
    close(serverSocket);

    return 0;
}
