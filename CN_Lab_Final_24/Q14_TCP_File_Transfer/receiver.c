#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>

int transfer_bytes(int sockfd, void *buffer, int byte_count, int sending)
{
    char *cursor = buffer;
    while (byte_count)
    {
        int chunk_size = sending ? send(sockfd, cursor, byte_count, 0) : recv(sockfd, cursor, byte_count, 0);
        if (chunk_size <= 0)
            return 0;
        cursor += chunk_size;
        byte_count -= chunk_size;
    }
    return 1;
}

int main(void)
{
    int sockfd = socket(AF_INET, SOCK_STREAM, 0), reuse_address = 1;
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9314);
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
    uint32_t header[2];
    char filename[100], buffer[1024];
    char *output_names[] = { "received.txt", "received.mp3", "received.mp4" };
    if (!transfer_bytes(client_socket, header, 8, 0) || !transfer_bytes(client_socket, filename, 100, 0))
        return 1;
    filename[99] = 0;
    unsigned choice = ntohl(header[0]), file_size = ntohl(header[1]), bytes_remaining = file_size;
    if (choice < 1 || choice > 3 || file_size > 1000000000)
        return 1;
    FILE *file = fopen(output_names[choice - 1], "wb");
    if (!file)
        return 1;
    while (bytes_remaining)
    {
        unsigned chunk_size = bytes_remaining > sizeof(buffer) ? sizeof(buffer) : bytes_remaining;
        if (!transfer_bytes(client_socket, buffer, chunk_size, 0) ||
            fwrite(buffer, 1, chunk_size, file) != chunk_size)
            return 1;
        bytes_remaining -= chunk_size;
    }
    if (fclose(file) || !transfer_bytes(client_socket, "K", 1, 1))
        return 1;
    printf("Original File: %s\nReceived File: %s\nExpected Bytes: %u\nReceived Bytes: %u\nFile Size Match: YES\nFile saved successfully.\n",
        filename, output_names[choice - 1], file_size, file_size - bytes_remaining);
    close(client_socket);

    close(sockfd);
    return 0;
}
