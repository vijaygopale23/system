#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>

struct Request
{
    unsigned first_octet, second_octet, third_octet, fourth_octet;
    int prefix, subnet_count, host_requirements[20];
};

#define IP(x) (unsigned)((x)>>24),(unsigned)(((x)>>16)&255),(unsigned)(((x)>>8)&255),(unsigned)((x)&255)
#define DOT "%u.%u.%u.%u"

int main(void)
{
    struct Request request;
    char report[8192];
    int report_length = 0;

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 }, peer;
    socklen_t peer_length = sizeof(peer);
    address.sin_family = AF_INET;
    address.sin_port = htons(9324);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
        return 1;

    puts("Waiting for sender...");
    if (recvfrom(sockfd, &request, sizeof(request), 0, (struct sockaddr *) &peer, &peer_length) != sizeof(request))
        return 1;
    if (request.prefix < 0 || request.prefix > 30 || request.subnet_count < 1 ||
        request.subnet_count > 20 || request.first_octet > 255 || request.second_octet > 255 ||
        request.third_octet > 255 || request.fourth_octet > 255)
        return 1;
    uint64_t network_size = 1ULL << (32 - request.prefix), network = ((request.first_octet << 24) | (request.second_octet << 16) | (request.third_octet << 8) | request.fourth_octet) & ~(network_size - 1), base_network = network;
    report_length += sprintf(report + report_length, "Base Network      : " DOT "/%d\nSubnets Requested : %d\n", IP(network), request.prefix, request.subnet_count);
    for (int i = 0; i < request.subnet_count; i++)
    {
        if (request.host_requirements[i] < 1 || request.host_requirements[i] > 1000000000)
            return 1;
        for (int j = i + 1; j < request.subnet_count; j++)
        {
            if (request.host_requirements[j] > request.host_requirements[i])
            {
                int temp = request.host_requirements[i];
                request.host_requirements[i] = request.host_requirements[j];
                request.host_requirements[j] = temp;
            }
        }
    }
    int subnet_count_created = request.subnet_count;
    for (int i = 0; i < subnet_count_created; i++)
    {
        int host_bits = 2;
        while ((1ULL << host_bits) < (uint64_t) request.host_requirements[i] + 2)
        {
            host_bits++;
        }
        uint64_t subnet_size = 1ULL << host_bits;
        int prefix = 32 - host_bits;
        if (network + subnet_size > base_network + network_size)
        {
            report_length += sprintf(report + report_length, "Insufficient address space\n");
            break;
        }
        uint64_t broadcast = network + subnet_size - 1;
        report_length += sprintf(report + report_length, "\nSubnet %d:\n", i + 1);
        report_length += sprintf(report + report_length, "  Required Hosts : %d\n  Allocated Hosts: %llu\n", request.host_requirements[i], (unsigned long long)(subnet_size - 2));
        report_length += sprintf(report + report_length, "  Network ID : " DOT "/%d\n", IP(network), prefix);
        report_length += sprintf(report + report_length, "  Subnet Mask: " DOT "\n", IP(0xffffffffULL ^ (subnet_size - 1)));
        report_length += sprintf(report + report_length, "  First Host : " DOT "\n  Last Host  : " DOT "\n  Broadcast  : " DOT "\n", IP(network + 1), IP(broadcast - 1), IP(broadcast));
        network += subnet_size;
    }
    printf("%s", report);
    sendto(sockfd, report, report_length, 0, (struct sockaddr *) &peer, peer_length);

    close(sockfd);
    return 0;
}
