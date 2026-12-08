#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

int main()
{
    int senderSocket;
    struct sockaddr_in server;

    char sentence[200];
    char word[50];
    char frame[300];

    int i, j;
    int count;
    int k = 0;

    // Create socket
    senderSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (senderSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    // Server details
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to receiver
    if (connect(senderSocket,
                (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        printf("Connection failed\n");
        return 1;
    }

    printf("Connected to receiver.\n");

    // Enter sentence
    printf("Enter sentence: ");
    fgets(sentence, sizeof(sentence), stdin);

    // Remove newline
    sentence[strcspn(sentence, "\n")] = '\0';

    i = 0;

    while (sentence[i] != '\0')
    {
        // Skip spaces
        while (sentence[i] == ' ')
        {
            i++;
        }

        if (sentence[i] == '\0')
            break;

        j = 0;

        // Extract word
        while (sentence[i] != ' ' && sentence[i] != '\0')
        {
            word[j] = sentence[i];
            j++;
            i++;
        }

        word[j] = '\0';

        // Mam's convention:
        // Actual length + 1
        count = strlen(word) + 1;

        // Add count before word
        frame[k++] = count + '0';

        // Add the actual word
        for (j = 0; word[j] != '\0'; j++)
        {
            frame[k++] = word[j];
        }
    }

    frame[k] = '\0';

    printf("\nOriginal sentence: %s\n", sentence);
    printf("Frame sent: %s\n", frame);

    // Send frame
    send(senderSocket, frame, strlen(frame), 0);

    printf("Frame sent successfully.\n");

    shutdown(senderSocket, SHUT_WR);
    close(senderSocket);

    return 0;
}