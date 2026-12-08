#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

int main()
{
    int serverSocket;
    int clientSocket;

    struct sockaddr_in server;
    struct sockaddr_in client;

    char frame[300];
    char word[50];
    char sentence[200];

    int bytesReceived;
    int count;
    int actualLength;
    int i, j;

    int pos = 0;
    int sentencePos = 0;

    // Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    // Server details
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(serverSocket,
             (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        printf("Bind failed\n");
        return 1;
    }

    // Listen
    listen(serverSocket, 5);

    printf("Waiting for sender...\n");

    socklen_t clientSize = sizeof(client);

    // Accept connection
    clientSocket = accept(serverSocket,
                          (struct sockaddr *)&client,
                          &clientSize);

    if (clientSocket < 0)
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

    if (bytesReceived <= 0)
    {
        printf("No data received.\n");
        return 1;
    }

    frame[bytesReceived] = '\0';

    printf("\nReceived framed data: %s\n", frame);

    printf("\nDecoded frames:\n");

    while (frame[pos] != '\0')
    {
        // Read the number
        count = frame[pos] - '0';

        pos++;

        // Actual word length = count - 1
        actualLength = count - 1;

        // Read the word
        for (i = 0; i < actualLength; i++)
        {
            word[i] = frame[pos];
            pos++;
        }

        word[actualLength] = '\0';

        printf("Count = %d -> Frame = %s\n", count, word);

        // Add space between words
        if (sentencePos > 0)
        {
            sentence[sentencePos++] = ' ';
        }

        // Add word to original sentence
        for (j = 0; j < actualLength; j++)
        {
            sentence[sentencePos++] = word[j];
        }
    }

    sentence[sentencePos] = '\0';

    printf("\nOriginal sentence: %s\n", sentence);

    close(clientSocket);
    close(serverSocket);

    return 0;
}