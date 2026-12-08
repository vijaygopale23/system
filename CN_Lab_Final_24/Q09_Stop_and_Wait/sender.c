#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>

int main(void)
{
    int total_frames, transmission_time, propagation_time, lost_frame, timeout;
    int current_time = 0, sequence_number = 0, transmissions = 0;
    int ack_number, ack_time;
    char buffer[80];
    int mode;
    printf("Mode (0=Stop & Wait, 1=ARQ): ");
    if (scanf("%d", &mode) != 1 || mode < 0 || mode > 1)
        return 1;
    printf("Enter number of frames: ");
    if (scanf("%d", &total_frames) != 1 || total_frames < 1 || total_frames > 100)
        return 1;
    printf("Enter Tt and Tp (ms): ");
    if (scanf("%d%d", &transmission_time, &propagation_time) != 2 || transmission_time < 1 ||
        transmission_time > 10000 || propagation_time < 0 || propagation_time > 10000)
        return 1;
    printf("Frame to lose (0 for none): ");
    if (scanf("%d", &lost_frame) != 1 || lost_frame < 0 || lost_frame > total_frames)
        return 1;
    printf("Enter timeout (ms): ");
    if (scanf("%d", &timeout) != 1 || timeout <= transmission_time + 2 * propagation_time)
        return 1;

    printf("Sender window size: 1; Receiver window size: 1\nRTT (2Tp): %d ms; ACK cycle (Tt+2Tp): %d ms\n",
        2 * propagation_time, transmission_time + 2 * propagation_time);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    struct timeval socket_timeout = { 0, 300000 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9309);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 || setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &socket_timeout, sizeof(socket_timeout)) < 0)
    {
        perror("socket");
        return 1;
    }
    for (int frame = 1; frame <= total_frames;)
    {
        transmissions++;
        printf("Window [%d]: frame %d (seq %d) at %d ms; timer %d ms\n", frame, frame, sequence_number,
            current_time, current_time + timeout);
        if (frame == lost_frame)
        {
            puts("Frame LOST");
            lost_frame = 0;
        }
        else
        {
            sprintf(buffer, "%d %d %d %d", frame, sequence_number,
                current_time + transmission_time + propagation_time, propagation_time);
            sendto(sockfd, buffer, strlen(buffer) + 1, 0, (struct sockaddr *) &address, sizeof(address));
        }
        int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, NULL, NULL);
        if (bytes_received <= 0)
        {
            current_time += timeout;
            printf("TIMEOUT at %d ms\n", current_time);
            if (!mode)
            {
                puts("No ARQ: transmission stopped");
                break;
            }
            puts("Retransmitting same frame");
            continue;
        }
        buffer[bytes_received] = 0;
        if (sscanf(buffer, "%d%d", &ack_number, &ack_time) != 2 || ack_number != sequence_number)
            continue;
        current_time = ack_time;
        printf("ACK %d at %d ms; timer stopped; sender elapsed %d ms\n", ack_number, current_time, current_time);
        sequence_number ^= 1;
        frame++;
    }

    printf("Total transmissions: %d\nTotal sender time: %d ms\n", transmissions, current_time);
    sendto(sockfd, "END", 4, 0, (struct sockaddr *) &address, sizeof(address));

    close(sockfd);
    return 0;
}
