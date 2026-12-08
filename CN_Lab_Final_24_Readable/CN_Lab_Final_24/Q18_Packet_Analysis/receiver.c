#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

unsigned read_uint16(const unsigned char *header_bytes)
{
    return (header_bytes[0] << 8) | header_bytes[1];
}

unsigned read_uint32(const unsigned char *header_bytes)
{
    return ((unsigned) header_bytes[0] << 24) | ((unsigned) header_bytes[1] << 16) | (header_bytes[2] << 8) | header_bytes[3];
}

void print_mac(const unsigned char *header_bytes)
{
    for (int i = 0; i < 6; i++)
    {
        printf("%s%02X", i ? ":" : "", header_bytes[i]);
    }
}

void print_ip(const unsigned char *header_bytes)
{
    printf("%u.%u.%u.%u", header_bytes[0], header_bytes[1], header_bytes[2], header_bytes[3]);
}

void analyse_frame(unsigned char *frame, int frame_length)
{
    if (frame_length < 14)
    {
        puts("Truncated Ethernet");
        return;
    }
    printf("Ethernet destination: ");
    print_mac(frame);
    printf("\nEthernet source: ");
    print_mac(frame + 6);
    unsigned type = read_uint16(frame + 12);
    int ip_offset = 14;
    printf("\nEtherType: 0x%04X\n", type);
    while ((type == 0x8100 || type == 0x88a8) && frame_length >= ip_offset + 4)
    {
        printf("VLAN ID: %u\n", read_uint16(frame + ip_offset) &4095);
        type = read_uint16(frame + ip_offset + 2);
        ip_offset += 4;
    }
    if (type != 0x0800)
    {
        puts("Not IPv4");
        return;
    }
    unsigned char *header_bytes = frame + ip_offset;
    int captured_length = frame_length - ip_offset;
    if (captured_length < 20 || header_bytes[0] >> 4 != 4)
    {
        puts("Truncated/invalid IPv4");
        return;
    }
    int ip_header_length = (header_bytes[0] & 15) * 4, total = read_uint16(header_bytes + 2), protocol = header_bytes[9];
    if (ip_header_length < 20 || ip_header_length > captured_length || total < ip_header_length)
    {
        puts("Invalid IPv4 length");
        return;
    }
    printf("IPv4 source: ");
    print_ip(header_bytes + 12);
    printf("\nIPv4 destination: ");
    print_ip(header_bytes + 16);
    printf("\nIHL: %d bytes, Total length: %d, TTL: %u, Protocol: %d, Checksum: 0x%04X\n", ip_header_length,
        total, header_bytes[8], protocol, read_uint16(header_bytes + 10));
    if (read_uint16(header_bytes + 6) &0x1fff)
    {
        puts("Noninitial IPv4 fragment");
        return;
    }
    int transport_length = (total < captured_length ? total : captured_length) - ip_header_length;
    header_bytes += ip_header_length;
    if (protocol == 6 && transport_length >= 20)
    {
        int tcp_header_length = (header_bytes[12] >> 4) * 4;
        if (tcp_header_length < 20 || tcp_header_length > transport_length)
        {
            puts("Truncated/invalid TCP header");
            return;
        }
        printf("TCP source port: %u, destination port: %u\n", read_uint16(header_bytes),
            read_uint16(header_bytes + 2));
        printf("TCP sequence: %u, ACK number: %u, header: %d bytes, flags: 0x%02X, window: %u, checksum: 0x%04X\n",
            read_uint32(header_bytes + 4), read_uint32(header_bytes + 8), tcp_header_length,
            header_bytes[13], read_uint16(header_bytes + 14), read_uint16(header_bytes + 16));
    }
    else if (protocol == 17 && transport_length >= 8)
    {
        printf("UDP source port: %u, destination port: %u, length: %u, checksum: 0x%04X\n",
            read_uint16(header_bytes), read_uint16(header_bytes + 2), read_uint16(header_bytes + 4),
            read_uint16(header_bytes + 6));
    }
    else
    {
        puts("Other transport or truncated header");
    }
}

int main(void)
{
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    unsigned char frame[16384];
    address.sin_family = AF_INET;
    address.sin_port = htons(9318);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("bind");
        return 1;
    }

    puts("Waiting for Ethernet frames...");
    int bytes_received, i = 0;
    while ((bytes_received = recvfrom(sockfd, frame, sizeof(frame), 0, NULL, NULL)) > 0)
    {
        printf("\n--- Frame %d (%d bytes) ---\n",++ i, bytes_received);
        analyse_frame(frame, bytes_received);
    }
    printf("Analysed %d frames\n", i);

    close(sockfd);
    return bytes_received < 0;
}
