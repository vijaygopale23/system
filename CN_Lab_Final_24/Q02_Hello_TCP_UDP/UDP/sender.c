#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buffer[100];
    int message_length = 0;
    printf("Enter message: ");
    if (!fgets(buffer, sizeof(buffer), stdin))
        return 1;
    message_length = strcspn(buffer, "\n");
    buffer[message_length] = '\0';

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9302);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 ||
        sendto(sockfd, buffer, message_length + 1, 0, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("sendto");
        return 1;
    }

    close(sockfd);
    printf("Message sent: %s\n", buffer);
    return 0;
}
