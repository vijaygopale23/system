#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    char buffer[4096] = { 0 };

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9311);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("bind");
        return 1;
    }

    puts("Waiting for sender...");
    int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, NULL, NULL);

    close(sockfd);
    if (bytes_received <= 0)
    {
        perror("recvfrom");
        return 1;
    }
    struct in_addr ip;
    if (inet_pton(AF_INET, buffer, &ip) != 1)
        return 1;
    unsigned ip_value = ntohl(ip.s_addr), first_octet = ip_value >> 24, second_octet = (ip_value >> 16) &255;
    char ip_class = first_octet < 128 ? 'A' : first_octet < 192 ? 'B' : first_octet < 224 ? 'C' : first_octet < 240 ? 'D' : 'E';
    const char *type = "Ordinary unicast (not RFC1918 private)";
    if (ip_value == 0)
    {
        type = "Unspecified";
    }
    else if (ip_value == 0xffffffffu)
    {
        type = "Limited broadcast";
    }
    else if (first_octet == 0)
    {
        type = "Reserved this-network";
    }
    else if (first_octet == 127)
    {
        type = "Loopback";
    }
    else if (first_octet == 10 || (first_octet == 172 && second_octet >= 16 && second_octet <= 31) || (first_octet == 192 && second_octet == 168))
    {
        type = "Private unicast";
    }
    else if (first_octet == 169 && second_octet == 254)
    {
        type = "Link-local";
    }
    else if (first_octet >= 224 && first_octet < 240)
    {
        type = "Multicast";
    }
    else if (first_octet >= 240)
    {
        type = "Reserved";
    }
    else if (first_octet == 100 && second_octet >= 64 && second_octet <= 127)
    {
        type = "Shared address space (CGNAT)";
    }
    else if ((ip_value >> 8) == 0xc00002 || (ip_value >> 8) == 0xc63364 || (ip_value >> 8) == 0xcb0071)
    {
        type = "Documentation";
    }
    printf("IP address: %s\nClass: %c\nType: %s\n", buffer, ip_class, type);
    if (ip_class == 'A' || ip_class == 'B' || ip_class == 'C')
    {
        int prefix = ip_class == 'A' ? 8 : ip_class == 'B' ? 16 : 24;
        unsigned mask = 0xffffffffu << (32 - prefix), network = ip_value & mask, broadcast = network | ~mask;
        printf("Network ID bits: %d\nHost ID bits: %d\n", prefix, 32 - prefix);
        unsigned addresses[5] = { mask, network, network + 1, broadcast - 1, broadcast };
        char *labels[] = { "Default mask", "Network address", "First usable host", "Last usable host", "Broadcast address" };
        for (int i = 0; i < 5; i++)
        {
            printf("%s: %u.%u.%u.%u\n", labels[i], addresses[i] >> 24, (addresses[i] >> 16) &255,
                (addresses[i] >> 8) &255, addresses[i] & 255);
        }
        printf("Total usable hosts: %u\n", ~mask - 1);
    }
    return 0;
}
