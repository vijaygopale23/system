#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buffer[403], data[201];
    int data_index = 0;

    int sockfd = socket(AF_INET, SOCK_STREAM, 0), reuse_address = 1;
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9321);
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
    if (frame_length < 2 || buffer[0] != 'F' || buffer[frame_length - 1] != 'F')
        return 1;
    printf("Received Frame: %s\n", buffer);
    for (int i = 1; i < frame_length - 1; i++)
    {
        if (buffer[i] == 'E')
        {
            if (++ i >= frame_length - 1)
                return 1;
        }
        else if (buffer[i] == 'F')
        {
            return 1;
        }
        if (data_index >= 200)
            return 1;
        data[data_index++] = buffer[i];
    }
    data[data_index] = 0;

    printf("Recovered Data: %s\n", data);
    return 0;
}
