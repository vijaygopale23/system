#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int send_all(int sockfd, char *cursor, int bytes_remaining)
{
    int bytes_sent;
    while (bytes_remaining)
    {
        bytes_sent = send(sockfd, cursor, bytes_remaining, 0);
        if (bytes_sent <= 0)
            return 0;
        cursor += bytes_sent;
        bytes_remaining -= bytes_sent;
    }
    return 1;
}

int main(void)
{
    char buffer[100] = { 0 }, reply[100] = { 0 };
    int message_length = 0;

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9313);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 || connect(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("connect");
        return 1;
    }
    puts("Connected to server.");
    printf("Enter message: ");
    if (!fgets(buffer, sizeof(buffer), stdin))
        return 1;
    message_length = strcspn(buffer, "\n");
    buffer[message_length] = '\0';
    if (!send_all(sockfd, buffer, message_length + 1))
        return 1;
    printf("Message sent: %s\n", buffer);
    int bytes_received = 0;
    while (bytes_received < 99 && recv(sockfd, reply + bytes_received, 1, 0) == 1 && reply[bytes_received])
    {
        bytes_received++;
    }
    printf("Received: %s\n", reply);

    close(sockfd);
    return 0;
}
