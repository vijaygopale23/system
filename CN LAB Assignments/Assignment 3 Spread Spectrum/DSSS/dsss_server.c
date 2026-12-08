#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t clientSize;

    char receivedData[1000];
    char originalData[100];

    char spreadingCode[] = "10110111000";

    // Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    // Server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(serverSocket,
             (struct sockaddr *)&serverAddr,
             sizeof(serverAddr)) < 0)
    {
        printf("Bind failed\n");
        return 1;
    }

    // Listen
    listen(serverSocket, 5);

    printf("Server is waiting for client...\n");

    // Accept client
    clientSize = sizeof(clientAddr);

    clientSocket = accept(serverSocket,
                          (struct sockaddr *)&clientAddr,
                          &clientSize);

    if (clientSocket < 0)
    {
        printf("Accept failed\n");
        return 1;
    }

    // Receive complete spread data
    int bytesReceived = recv(clientSocket,
                             receivedData,
                             sizeof(receivedData) - 1,
                             0);

    receivedData[bytesReceived] = '\0';

    printf("\nReceived Spread Data: %s\n", receivedData);

    int codeLength = strlen(spreadingCode);
    int dataLength = strlen(receivedData);

    int originalIndex = 0;

    printf("\nDespreading Process:\n");

    // Process every 11 bits
    for (int i = 0; i < dataLength; i += codeLength)
    {
        char xorResult[20];

        int allZero = 1;
        int allOne = 1;

        printf("\nReceived bits: ");

        for (int j = 0; j < codeLength; j++)
        {
            printf("%c", receivedData[i + j]);

            // XOR operation
            int a = receivedData[i + j] - '0';
            int b = spreadingCode[j] - '0';

            int result = a ^ b;

            xorResult[j] = result + '0';

            if (result != 0)
                allZero = 0;

            if (result != 1)
                allOne = 0;
        }

        xorResult[codeLength] = '\0';

        printf("\nXOR Result: %s\n", xorResult);

        // Decode original bit
        if (allZero)
        {
            originalData[originalIndex++] = '1';
            printf("Recovered Bit: 1\n");
        }
        else if (allOne)
        {
            originalData[originalIndex++] = '0';
            printf("Recovered Bit: 0\n");
        }
        else
        {
            printf("Error: Invalid spreading sequence\n");
        }
    }

    originalData[originalIndex] = '\0';

    printf("\nRecovered Original Data: %s\n", originalData);

    close(clientSocket);
    close(serverSocket);

    return 0;
}