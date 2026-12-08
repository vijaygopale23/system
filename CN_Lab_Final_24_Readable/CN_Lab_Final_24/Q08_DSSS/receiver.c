#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char spread[1101] = { 0 }, pn[] = "10110111000", data[101] = { 0 };
    int output_length = 0;

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9308);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("bind");
        return 1;
    }

    puts("Waiting for sender...");
    int bytes_received = recvfrom(sockfd, spread, 1100, 0, NULL, NULL);

    close(sockfd);
    if (bytes_received <= 0)
        return 1;
    if (bytes_received % 11)
        return 1;
    printf("Received Spread Data: %s\nDespreading Process:\n", spread);
    for (int i = 0; i < bytes_received; i += 11)
    {
        int ones = 0;
        printf("Received bits: %.*s\nXOR Result: ", 11, spread + i);
        for (int j = 0; j < 11; j++)
        {
            int xor_bit = spread[i + j] != pn[j];
            ones += xor_bit;
            printf("%d", xor_bit);
        }
        data[output_length++] = ones < 6 ? '1' : '0';
        printf("\nRecovered Bit: %c\n", data[output_length - 1]);
    }
    printf("Recovered Original Data: %s\n", data);
    return 0;
}
