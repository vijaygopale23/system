#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>

uint32_t read_word(unsigned char *header_bytes, int little_endian)
{
    uint32_t value = 0;
    for (int i = 0; i < 4; i++)
    {
        value = (value << 8) | header_bytes[little_endian ? 3 - i : i];
    }
    return value;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        puts("Usage: ./s capture.pcap");
        return 1;
    }
    FILE *capture_file = fopen(argv[1], "rb");
    if (!capture_file)
    {
        perror(argv[1]);
        return 1;
    }
    unsigned char header[24], frame[16384];
    if (fread(header, 1, 24, capture_file) != 24)
        return 1;
    uint32_t magic = read_word(header, 0);
    int little_endian = magic == 0xd4c3b2a1 || magic == 0x4d3cb2a1;
    if (!little_endian && magic != 0xa1b2c3d4 && magic != 0xa1b23c4d)
    {
        puts("Use classic pcap, not pcapng");
        return 1;
    }
    if (read_word(header + 20, little_endian) != 1)
    {
        puts("Ethernet capture required");
        return 1;
    }

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9323);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0)
        return 1;
    int count = 0;
    while (fread(header, 1, 16, capture_file) == 16)
    {
        uint32_t frame_length = read_word(header + 8, little_endian);
        if (frame_length > sizeof(frame) || frame_length < 14 ||
            fread(frame, 1, frame_length, capture_file) != frame_length)
        {
            puts("Invalid or unsupported packet length");
            return 1;
        }
        if (sendto(sockfd, frame, frame_length, 0, (struct sockaddr *) &address, sizeof(address)) != (int) frame_length)
            return 1;
        printf("Sent captured frame %d (%u bytes)\n",++ count, frame_length);
        usleep(10000);
    }
    sendto(sockfd, "", 0, 0, (struct sockaddr *) &address, sizeof(address));
    fclose(capture_file);

    close(sockfd);
    return 0;
}
