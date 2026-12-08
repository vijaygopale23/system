#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/time.h>

int send_with_ack(int sockfd, struct sockaddr_in address, void *buffer, int byte_count, unsigned sequence_number)
{
    uint32_t ack;
    for (int tries = 0; tries < 8; tries++)
    {
        if (sendto(sockfd, buffer, byte_count, 0, (struct sockaddr *) &address, sizeof(address)) < 0)
            return 0;
        if (recvfrom(sockfd, &ack, 4, 0, NULL, NULL) == 4 && ntohl(ack) == sequence_number)
            return 1;
        printf("Timeout: retry packet %u\n", sequence_number);
    }
    return 0;
}

int main(int argc, char **argv)
{
    int choice;
    char filename[100] = { 0 };
    printf("===== UDP FILE TRANSFER =====\n1. Script File\n2. Text File\n3. Audio File\n4. Video File\nEnter choice: ");
    if (scanf("%d", &choice) != 1 || choice < 1 || choice > 4)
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
    printf("Filename: %s\nFile Size: %ld bytes\nProtocol: UDP\n", filename, file_size);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    struct timeval socket_timeout = { 0, 300000 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9315);
    address.sin_addr.s_addr = inet_addr(argc > 1 ? argv[1] : "127.0.0.1");
    if (sockfd < 0 || setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &socket_timeout, sizeof(socket_timeout)) < 0)
        return 1;
    struct { uint32_t sequence_number, choice, file_size; char filename[100]; } header = { 0, htonl(choice), htonl(file_size), { 0 } };
    strcpy(header.filename, filename);
    if (!send_with_ack(sockfd, address, &header, sizeof(header), 0))
        return 1;
    struct { uint32_t sequence_number; char data[1024]; } data_packet;
    unsigned sequence_number = 1;
    int chunk_size, total_bytes = 0;
    do
    {
        chunk_size = fread(data_packet.data, 1, sizeof(data_packet.data), file);
        if (ferror(file))
            return 1;
        data_packet.sequence_number = htonl(sequence_number);
        if (!send_with_ack(sockfd, address, &data_packet, chunk_size + 4, sequence_number))
            return 1;
        printf("Packet %u sent (%d bytes), ACK %u received\n", sequence_number, chunk_size, sequence_number);
        sequence_number++;
        total_bytes += chunk_size;
    }
    while (chunk_size);
    fclose(file);
    printf("Total Bytes Sent: %d\nTransfer Completed\n", total_bytes);

    close(sockfd);
    return total_bytes != file_size;
}
