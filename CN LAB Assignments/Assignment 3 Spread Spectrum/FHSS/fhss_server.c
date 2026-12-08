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
    int sock;

    struct sockaddr_in server;
    struct sockaddr_in client;

    socklen_t clientLen = sizeof(client);

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if(sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if(bind(
        sock,
        (struct sockaddr *)&server,
        sizeof(server)) < 0)
    {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    printf(
        "FHSS Server listening on port %d...\n",
        PORT
    );

    int hopSequence[NUM_FREQUENCIES];

    srand(1234);

    generateHopSequence(hopSequence);

    printf("\nReceiver Hop Sequence:\n");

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

    printf("\nWaiting for transmission...\n\n");

    char original[MAX_DATA + 1];

    memset(original, 0, sizeof(original));

    Packet p;

    int count = 0;

    while(1)
    {
        ssize_t received = recvfrom(
            sock,
            &p,
            sizeof(p),
            0,
            (struct sockaddr *)&client,
            &clientLen
        );

        if(received < 0)
        {
            perror("recvfrom failed");
            break;
        }

        if(p.seqNo == END)
        {
            printf("\nEND packet received.\n");
            break;
        }

        if(p.seqNo < 0 || p.seqNo >= MAX_DATA)
        {
            printf("Invalid sequence number.\n");
            continue;
        }

        int expectedHop =
            hopSequence[p.seqNo % NUM_FREQUENCIES];

        int expectedFrequency =
            freqBands[expectedHop];

        char expectedCode[4];

        numberToBits(
            expectedHop,
            expectedCode
        );

        if(p.frequency != expectedFrequency)
        {
            printf(
                "Packet %d rejected: Wrong frequency!\n",
                p.seqNo + 1
            );

            continue;
        }

        if(strcmp(p.hopCode, expectedCode) != 0)
        {
            printf(
                "Packet %d rejected: Wrong hop code!\n",
                p.seqNo + 1
            );

            continue;
        }

        original[p.seqNo] = p.data;

        if(p.seqNo + 1 > count)
            count = p.seqNo + 1;

        printf(
            "Hop %d | Data = %c | Hop Code = %s | Frequency = %d kHz | Accepted\n",
            p.seqNo + 1,
            p.data,
            p.hopCode,
            p.frequency
        );
    }

    original[count] = '\0';

    printf(
        "\nRecovered Original Data: %s\n",
        original
    );

    close(sock);

    return 0;
}
