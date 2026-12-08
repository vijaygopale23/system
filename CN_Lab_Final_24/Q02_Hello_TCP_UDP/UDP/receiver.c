#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buffer[100] = { 0 };

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9302);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("bind");
        return 1;
    }

    puts("Waiting for sender...");
    int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, NULL, NULL);

    close(sockfd);
    if (bytes_received <= 0)
        return 1;
    printf("Message received: %s\n", buffer);
    return 0;
}
