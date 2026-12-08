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

int main(int argc, char **argv)
{
    int choice;
    char filename[100] = { 0 };
    printf("===== TCP FILE TRANSFER =====\n1. Text File\n2. Audio File\n3. Video File\nEnter choice: ");
    if (scanf("%d", &choice) != 1 || choice < 1 || choice > 3)
        return 1;
    printf("Enter filename: ");
    if (scanf("%99s", filename) != 1)
        return 1;
    FILE *file = fopen(filename, "rb");
    if (!file)
    {
        perror("file");
        return 1;
    }
    if (fseek(file, 0, SEEK_END))
        return 1;
    long file_size = ftell(file);
    rewind(file);
    if (file_size < 0 || file_size > 1000000000)
        return 1;
    printf("Filename: %s\nFile Size: %ld bytes\nProtocol: TCP\n", filename, file_size);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9314);
    address.sin_addr.s_addr = inet_addr(argc > 1 ? argv[1] : "127.0.0.1");
    if (sockfd < 0 || connect(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("connect");
        return 1;
    }
    uint32_t header[2] = { htonl(choice), htonl(file_size) };
    char buffer[1024];
    int chunk_size, bytes_sent = 0;
    if (!transfer_bytes(sockfd, header, 8, 1) || !transfer_bytes(sockfd, filename, 100, 1))
        return 1;
    while ((chunk_size = fread(buffer, 1, sizeof(buffer), file)) > 0)
    {
        if (!transfer_bytes(sockfd, buffer, chunk_size, 1))
            return 1;
        bytes_sent += chunk_size;
    }
    if (ferror(file) || bytes_sent != file_size)
        return 1;
    fclose(file);
    if (!transfer_bytes(sockfd, buffer, 1, 0) || buffer[0] != 'K')
        return 1;
    printf("Bytes Sent: %d\nProgress: 100%%\nReceiver Confirmation: SUCCESS\nFile transferred successfully.\n",
        bytes_sent);

    close(sockfd);
    return 0;
}
