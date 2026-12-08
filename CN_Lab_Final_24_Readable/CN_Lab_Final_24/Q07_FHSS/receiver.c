#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int hop_sequence[8] = { 4, 1, 5, 7, 2, 3, 0, 6 };

void print_hop_code(int hop_value)
{
    printf("%d%d%d", hop_value / 4, (hop_value / 2) % 2, hop_value % 2);
}

void print_sequence(void)
{
    for (int i = 0; i < 8; i++)
    {
        printf("Hop %d -> ", i + 1);
        print_hop_code(hop_sequence[i]);
        printf(" -> %d kHz\n", 200 + 100 * hop_sequence[i]);
    }
}

int main(void)
{
    int packet[2], bytes_received, i = 0;
    char data[101] = { 0 };

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9307);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("bind");
        return 1;
    }
    puts("FHSS Receiver Hop Sequence:");
    print_sequence();

    puts("Waiting for transmission...");
    while ((bytes_received = recvfrom(sockfd, packet, sizeof(packet), 0, NULL, NULL)) > 0)
    {
        if (bytes_received != sizeof(packet) || i >= 100 || packet[0] < 0 || packet[0] > 1 ||
            packet[1] != hop_sequence[i % 8])
        {
            puts("Hop rejected");
            return 1;
        }
        printf("Hop %d | Data = %d | Hop Code = ", i + 1, packet[0]);
        print_hop_code(packet[1]);
        printf(" | Frequency = %d kHz | Accepted\n", 200 + 100 * packet[1]);
        data[i++] = '0' + packet[0];
    }
    if (bytes_received < 0)
        return 1;
    printf("END packet received.\nRecovered Original Data: %s\n", data);

    close(sockfd);
    return 0;
}
