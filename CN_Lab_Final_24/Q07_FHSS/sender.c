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
    char data[101];
    int packet[2];
    printf("Enter binary data: ");
    if (scanf("%100s", data) != 1)
        return 1;
    for (int i = 0; data[i]; i++)
    {
        if (data[i] != '0' && data[i] != '1')
            return 1;
    }
    printf("FHSS Transmission\nOriginal Data: %s\nPseudorandom Hop Sequence:\n", data);
    print_sequence();

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9307);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0)
        return 1;
    for (int i = 0; data[i]; i++)
    {
        packet[0] = data[i] - '0';
        packet[1] = hop_sequence[i % 8];
        printf("Hop %d | Data = %d | Hop Code = ", i + 1, packet[0]);
        print_hop_code(packet[1]);
        printf(" | Frequency = %d kHz\n", 200 + 100 * packet[1]);
        if (sendto(sockfd, packet, sizeof(packet), 0, (struct sockaddr *) &address, sizeof(address)) < 0)
            return 1;
    }
    sendto(sockfd, "", 0, 0, (struct sockaddr *) &address, sizeof(address));
    puts("All data transmitted successfully.");

    close(sockfd);
    return 0;
}