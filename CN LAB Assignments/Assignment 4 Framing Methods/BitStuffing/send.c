#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

int main()
{
    int senderSocket;
    struct sockaddr_in server;

    char data[300];
    char frame[700];

    char FLAG[] = "01111110";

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

    // Get binary data
    printf("Enter binary data: ");
    scanf("%s", data);

    // Add starting FLAG
    for(i = 0; i < 8; i++)
    {
        frame[j++] = FLAG[i];
    }

    // Bit stuffing
    for(i = 0; data[i] != '\0'; i++)
    {
        if(data[i] == '1')
        {
            frame[j++] = '1';

            count++;

            // After five consecutive 1s
            if(count == 5)
            {
                frame[j++] = '0';

                // Reset count
                count = 0;
            }
        }
        else
        {
            frame[j++] = '0';

            count = 0;
        }
    }

    // Add ending FLAG
    for(i = 0; i < 8; i++)
    {
        frame[j++] = FLAG[i];
    }

    frame[j] = '\0';

    printf("\nOriginal Data: %s\n", data);
    printf("Frame Sent: %s\n", frame);

    // Send frame
    send(senderSocket, frame, j, 0);

    printf("Frame sent successfully.\n");

    shutdown(senderSocket, SHUT_WR);

    close(senderSocket);

    return 0;
}
