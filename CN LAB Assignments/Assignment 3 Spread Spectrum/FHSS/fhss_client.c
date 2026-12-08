#include "fhss_common.h"

void numberToBits(int number, char bits[])
{
    bits[0] = ((number >> 2) & 1) + '0';
    bits[1] = ((number >> 1) & 1) + '0';
    bits[2] = (number & 1) + '0';
    bits[3] = '\0';
}

void generateHopSequence(int sequence[])
{
    for(int i = 0; i < NUM_FREQUENCIES; i++)
        sequence[i] = i;

    for(int i = NUM_FREQUENCIES - 1; i > 0; i--)
    {
        int j = rand() % (i + 1);

        int temp = sequence[i];
        sequence[i] = sequence[j];
        sequence[j] = temp;
    }
}

int main()
{
    char bits[MAX_DATA + 1];

    printf("Enter binary data: ");
    scanf("%100s", bits);

    for(int i = 0; bits[i] != '\0'; i++)
    {
        if(bits[i] != '0' && bits[i] != '1')
        {
            printf("Invalid input. Enter only 0 and 1.\n");
            return 1;
        }
    }

    int sock = socket(AF_INET, SOCK_DGRAM, 0);

    if(sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    struct sockaddr_in server;

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    if(inet_pton(AF_INET, "127.0.0.1", &server.sin_addr) <= 0)
    {
        perror("Invalid server address");
        close(sock);
        return 1;
    }

    int hopSequence[NUM_FREQUENCIES];

    srand(1234);

    generateHopSequence(hopSequence);

    printf("\nFHSS Transmission\n");
    printf("-----------------\n");

    printf("Original Data: %s\n", bits);

    printf("\nPseudorandom Hop Sequence:\n");

    for(int i = 0; i < NUM_FREQUENCIES; i++)
    {
        char hopCode[4];

        numberToBits(hopSequence[i], hopCode);

        printf(
            "Hop %d -> %s -> %d kHz\n",
            i + 1,
            hopCode,
            freqBands[hopSequence[i]]
        );
    }

    printf("\nStarting transmission...\n\n");

    int dataLength = strlen(bits);

    for(int i = 0; i < dataLength; i++)
    {
        Packet p;

        memset(&p, 0, sizeof(p));

        p.seqNo = i;

        int hopIndex = hopSequence[i % NUM_FREQUENCIES];

        numberToBits(hopIndex, p.hopCode);

        p.frequency = freqBands[hopIndex];

        p.data = bits[i];

        ssize_t sent = sendto(
            sock,
            &p,
            sizeof(p),
            0,
            (struct sockaddr *)&server,
            sizeof(server)
        );

        if(sent < 0)
        {
            perror("sendto failed");
            close(sock);
            return 1;
        }

        printf(
            "Hop %d | Data = %c | Hop Code = %s | Frequency = %d kHz\n",
            i + 1,
            p.data,
            p.hopCode,
            p.frequency
        );

        sleep(1);
    }

    Packet end;

    memset(&end, 0, sizeof(end));

    end.seqNo = END;
    end.frequency = 0;
    strcpy(end.hopCode, "");
    end.data = '\0';

    sendto(
        sock,
        &end,
        sizeof(end),
        0,
        (struct sockaddr *)&server,
        sizeof(server)
    );

    printf("\nAll data transmitted successfully.\n");

    close(sock);

    return 0;
}
