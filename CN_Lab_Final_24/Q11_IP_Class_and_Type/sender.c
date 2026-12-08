#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buffer[64];
    struct in_addr ip;
    printf("Enter IPv4 address: ");
    if (scanf("%63s", buffer) != 1 || inet_pton(AF_INET, buffer, &ip) != 1)
        return 1;
    printf("Sending IP: %s\n", buffer);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9311);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 ||
        sendto(sockfd, buffer, strlen(buffer) + 1, 0, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("sendto");
        return 1;
    }

    close(sockfd);
    return 0;
}
