#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/time.h>

int main(void)
{
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 }, peer;
    socklen_t peer_length = sizeof(peer);
    address.sin_family = AF_INET;
    address.sin_port = htons(9315);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("bind");
        return 1;
    }

    puts("Waiting for sender...");
    struct { uint32_t sequence_number, choice, file_size; char filename[100]; } header;
    if (recvfrom(sockfd, &header, sizeof(header), 0, (struct sockaddr *) &peer, &peer_length) != sizeof(header) ||
        header.sequence_number != 0)
        return 1;
    unsigned choice = ntohl(header.choice), file_size = ntohl(header.file_size), expected = 1, total_bytes = 0;
    header.filename[99] = 0;
    char *output_names[] = { "received.sh", "received.txt", "received.mp3", "received.mp4" };
    if (choice < 1 || choice > 4 || file_size > 1000000000)
        return 1;
    FILE *file = fopen(output_names[choice - 1], "wb");
    if (!file)
        return 1;
    printf("Received Filename: %s\nExpected Bytes: %u\n", header.filename, file_size);
    sendto(sockfd, &header.sequence_number, 4, 0, (struct sockaddr *) &peer, peer_length);
    struct { uint32_t sequence_number; char data[1024]; } data_packet;
    int chunk_size;
    while (1)
    {
        chunk_size = recvfrom(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *) &peer, &peer_length);
        if (chunk_size < 4)
            continue;
        unsigned sequence_number = ntohl(data_packet.sequence_number);
        if (sequence_number > expected)
            continue;
        if (sequence_number < expected)
        {
            sendto(sockfd, &data_packet.sequence_number, 4, 0, (struct sockaddr *) &peer, peer_length);
            continue;
        }
        if (total_bytes + chunk_size - 4 > file_size ||
            fwrite(data_packet.data, 1, chunk_size - 4, file) != (unsigned)(chunk_size - 4))
            return 1;
        total_bytes += chunk_size - 4;
        if (chunk_size == 4 && (total_bytes != file_size || fclose(file)))
            return 1;
        sendto(sockfd, &data_packet.sequence_number, 4, 0, (struct sockaddr *) &peer, peer_length);
        expected++;
        printf("Packet %u received (%d bytes), ACK %u sent\n", sequence_number, chunk_size - 4, sequence_number);
        if (chunk_size == 4)
            break;
    }
    printf("Total Bytes Received: %u\nFile saved as: %s\nTransfer Successful\n", total_bytes,
        output_names[choice - 1]);
    struct timeval socket_timeout = { 1, 0 };
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &socket_timeout, sizeof(socket_timeout));
    while (recvfrom(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *) &peer, &peer_length) >= 4)
    {
        if (ntohl(data_packet.sequence_number) < expected)
        {
            sendto(sockfd, &data_packet.sequence_number, 4, 0, (struct sockaddr *) &peer, peer_length);
        }
    }

    close(sockfd);
    return 0;
}
