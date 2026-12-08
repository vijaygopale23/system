#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    int expected = 0, frame, sequence_number, arrival, propagation_time, receiver_time = 0, last_frame = 0;
    char buffer[80];

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 }, peer;
    socklen_t address_length = sizeof(peer);
    address.sin_family = AF_INET;
    address.sin_port = htons(9310);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("bind");
        return 1;
    }

    puts("Waiting for sender...");
    while (1)
    {
        int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *) &peer, &address_length);
        if (bytes_received <= 0)
            break;
        buffer[bytes_received] = 0;
        if (!strcmp(buffer, "END"))
            break;
        if (sscanf(buffer, "%d%d%d%d", &frame, &sequence_number, &arrival, &propagation_time) != 4)
            continue;
        printf("Receiver window [%d]: frame %d (seq %d) at %d ms", last_frame + 1, frame, sequence_number,
            arrival);
        if (sequence_number == expected)
        {
            puts(" ACCEPTED");
            expected ^= 1;
            last_frame = frame;
        }
        else
        {
            puts(" DUPLICATE");
        }
        receiver_time = arrival;
        printf("ACK %d sent; receiver elapsed %d ms\n", expected ^ 1, receiver_time);
        sprintf(buffer, "%d %d", expected ^ 1, arrival + propagation_time);
        sendto(sockfd, buffer, strlen(buffer) + 1, 0, (struct sockaddr *) &peer, address_length);
    }
    printf("Total receiver time: %d ms\n", receiver_time);

    close(sockfd);
    return 0;
}
