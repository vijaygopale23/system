#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

struct Request
{
    unsigned first_octet, second_octet, third_octet, fourth_octet;
    int prefix, subnet_count, host_requirements[20];
};

int main(void)
{
    struct Request request = { 0 };
    char report[8192];
    printf("Enter network address: ");
    if (scanf("%u.%u.%u.%u", &request.first_octet, &request.second_octet, &request.third_octet, &request.fourth_octet) != 4 ||
        request.first_octet > 255 || request.second_octet > 255 || request.third_octet > 255 ||
        request.fourth_octet > 255)
        return 1;
    printf("Enter prefix (0-30): ");
    if (scanf("%d", &request.prefix) != 1 || request.prefix < 0 || request.prefix > 30)
        return 1;
    printf("Enter number of subnets (1-20): ");
    if (scanf("%d", &request.subnet_count) != 1 || request.subnet_count < 1 || request.subnet_count > 20)
        return 1;
    for (int i = 0; i < request.subnet_count; i++)
    {
        printf("Hosts needed for subnet %d: ", i + 1);
        if (scanf("%d", &request.host_requirements[i]) != 1 || request.host_requirements[i] < 1 ||
            request.host_requirements[i] > 1000000000)
            return 1;
    }

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9324);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 ||
        sendto(sockfd, &request, sizeof(request), 0, (struct sockaddr *) &address, sizeof(address)) < 0)
        return 1;
    int bytes_received = recvfrom(sockfd, report, sizeof(report) - 1, 0, NULL, NULL);
    if (bytes_received < 0)
        return 1;
    report[bytes_received] = 0;
    printf("%s", report);

    close(sockfd);
    return 0;
}
