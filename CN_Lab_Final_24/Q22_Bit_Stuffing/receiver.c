#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buffer[260], data[201], flag[] = "01111110";
    int consecutive_ones = 0, data_index = 0, removed_bits = 0;

    int sockfd = socket(AF_INET, SOCK_STREAM, 0), reuse_address = 1;
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9322);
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
    if (frame_length < 16)
        return 1;
    for (int i = 0; i < 8; i++)
    {
        if (buffer[i] != flag[i] || buffer[frame_length - 8 + i] != flag[i])
            return 1;
    }
    printf("Received Frame: %s\nFlags Removed: %.*s\n", buffer, frame_length - 16, buffer + 8);
    for (int i = 8; i < frame_length - 8; i++)
    {
        if (data_index >= 200 || (buffer[i] != '0' && buffer[i] != '1'))
            return 1;
        data[data_index++] = buffer[i];
        consecutive_ones = buffer[i] == '1' ? consecutive_ones + 1 : 0;
        if (consecutive_ones == 5)
        {
            if (++ i >= frame_length - 8 || buffer[i] != '0')
                return 1;
            consecutive_ones = 0;
            removed_bits++;
        }
    }
    data[data_index] = 0;
    printf("Stuffed Bits Removed: %d\nRecovered Data: %s\n", removed_bits, data);
    return 0;
}
