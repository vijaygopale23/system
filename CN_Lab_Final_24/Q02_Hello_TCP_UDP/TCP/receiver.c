#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buffer[100] = { 0 };
    int message_length = 0;

    int sockfd = socket(AF_INET, SOCK_STREAM, 0), reuse_address = 1;
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9302);
    address.sin_addr.s_addr = INADDR_ANY;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &reuse_address, sizeof(reuse_address));
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0 || listen(sockfd, 5) < 0)
        return 1;

    puts("Waiting for sender...");
    int client_socket = accept(sockfd, NULL, NULL);
    if (client_socket < 0)
        return 1;
    while (message_length < 99 && recv(client_socket, buffer + message_length, 1, 0) == 1 && buffer[message_length])
    {
        message_length++;
    }
    printf("Message received: %s\n", buffer);
    close(client_socket);

    close(sockfd);
    return 0;
}
