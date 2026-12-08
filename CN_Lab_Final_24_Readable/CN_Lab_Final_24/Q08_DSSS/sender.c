#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char data[101], pn[] = "10110111000", spread[1101] = { 0 };
    int output_length = 0;
    printf("Enter binary data: ");
    if (scanf("%100s", data) != 1)
        return 1;
    printf("Spreading Code: %s\nSpreading Process:\n", pn);
    for (int i = 0; data[i]; i++)
    {
        if (data[i] != '0' && data[i] != '1')
            return 1;
        printf("%c -> ", data[i]);
        for (int j = 0; j < 11; j++)
        {
            spread[output_length] = '0' + ((pn[j] - '0') ^ (data[i] == '0'));
            putchar(spread[output_length++]);
        }
        puts("");
    }

    printf("Final Spread Data: %s\n", spread);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9308);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 ||
        sendto(sockfd, spread, output_length, 0, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("sendto");
        return 1;
    }

    close(sockfd);
    puts("Complete spread data sent to receiver.");
    return 0;
}
