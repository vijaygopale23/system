#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int clientSocket;
    struct sockaddr_in serverAddr;

    char originalData[100];
    char spreadData[1000] = "";
    char spreadingCode[] = "10110111000";

    printf("Enter binary data: ");
    scanf("%s", originalData);

    int codeLength = strlen(spreadingCode);

    printf("\nSpreading Code: %s\n", spreadingCode);
    printf("\nSpreading Process:\n");

    for (int i = 0; i < strlen(originalData); i++)
    {
        char spreadBits[20];

        for (int j = 0; j < codeLength; j++)
        {
            if (originalData[i] == '1')
            {
                // 1 XOR spreading code
                spreadBits[j] = spreadingCode[j];
            }
            else
            {
                // 0 XOR spreading code = inverted code
                spreadBits[j] =
                    (spreadingCode[j] == '1') ? '0' : '1';
            }
        }

        spreadBits[codeLength] = '\0';

        strcat(spreadData, spreadBits);

        printf("%c -> %s\n", originalData[i], spreadBits);
    }

    printf("\nFinal Spread Data: %s\n", spreadData);

    // Create socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket,
                (struct sockaddr *)&serverAddr,
                sizeof(serverAddr)) < 0)
    {
        printf("Connection failed\n");
        return 1;
    }

    // Send COMPLETE spread data
    send(clientSocket,
         spreadData,
         strlen(spreadData),
         0);

    printf("\nComplete spread data sent to server.\n");

    close(clientSocket);

    return 0;
}