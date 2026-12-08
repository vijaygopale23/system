#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    int expected = 1, sequence_number, total_frames, arrival, propagation_time, discarded_frames = 0;
    char buffer[80];

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 }, sender;
    socklen_t address_length = sizeof(sender);
    address.sin_family = AF_INET;
    address.sin_port = htons(9103);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("socket/bind");
        return 1;
    }
    printf("===== GO BACK N RECEIVER =====\nWaiting for sender...\n");
    while (1)
    {
        int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *) &sender, &address_length);
        if (bytes_received < 0)
        {
            perror("recvfrom");
            close(sockfd);
            return 1;
        }
        buffer[bytes_received] = '\0';
        if (sscanf(buffer, "%d%d%d%d", &sequence_number, &total_frames, &arrival, &propagation_time) != 4)
            continue;
        printf("Window [%d], frame %d at %d ms: ", expected, sequence_number, arrival);
        if (sequence_number == expected)
        {
            printf("ACCEPTED\n");
            expected++;
        }
        else
        {
            puts("DISCARDED");
            discarded_frames++;
        }
        printf("ACK %d sent at %d ms\n", expected - 1, arrival);
        sprintf(buffer, "%d %d", expected - 1, arrival + propagation_time);
        if (sendto(sockfd, buffer, strlen(buffer) + 1, 0, (struct sockaddr *) &sender, address_length) < 0)
        {
            perror("sendto");
            close(sockfd);
            return 1;
        }
        printf("Receiver elapsed time: %d ms\n\n", arrival);
        if (expected > total_frames)
            break;
    }
    printf("All frames received\nReceived: %d\nDiscarded: %d\nTotal receiver time: %d ms\n", expected - 1,
        discarded_frames, arrival);

    close(sockfd);
    return 0;
}
