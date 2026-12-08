#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buffer[402];

    int sockfd = socket(AF_INET, SOCK_STREAM, 0), reuse_address = 1;
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9320);
    address.sin_addr.s_addr = INADDR_ANY;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &reuse_address, sizeof(reuse_address));
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0 || listen(sockfd, 5) < 0)
    {
        perror("server");
        return 1;
    }

    puts("Waiting for sender...");
    int client_socket = accept(sockfd, NULL, NULL);
    if (client_socket < 0)
        return 1;
    int frame_length = 0, bytes_received;
    while (frame_length < (int) sizeof(buffer) - 1 && (bytes_received = recv(client_socket, buffer + frame_length, sizeof(buffer) - 1 - frame_length, 0)) > 0)
    {
        frame_length += bytes_received;
    }
    close(client_socket);

    close(sockfd);
    buffer[frame_length] = 0;
    printf("Received Frame: ");
    for (int j = 0; j < frame_length;)
    {
        int count = (unsigned char) buffer[j++];
        if (count < 2 || j + count - 1 > frame_length)
            return 1;
        printf("%d%.*s", count, count - 1, buffer + j);
        j += count - 1;
    }
    puts("");
    for (int j = 0; j < frame_length;)
    {
        int count = (unsigned char) buffer[j++];
        printf("Count = %d -> Data = %.*s\n", count, count - 1, buffer + j);
        j += count - 1;
    }

    printf("Recovered Data: ");
    for (int j = 0; j < frame_length;)
    {
        int count = (unsigned char) buffer[j++];
        printf("%.*s%s", count - 1, buffer + j, j + count - 1 < frame_length ? " " : "");
        j += count - 1;
    }
    puts("");
    return 0;
}
