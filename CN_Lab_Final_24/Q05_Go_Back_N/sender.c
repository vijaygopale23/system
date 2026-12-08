#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <errno.h>

int main(void)
{
    int total_frames, window_size, transmission_time, propagation_time, lost_frame;
    int window_start = 1, next_frame = 1;
    int current_time = 0, next_send_time = 0, timer = 0;
    int ack_number, ack_time, timeout, sequence_bits, transmissions = 0;
    char buffer[80];
    printf("===== GO BACK N SENDER =====\n");
    printf("Enter frames, window size: ");
    if (scanf("%d%d", &total_frames, &window_size) != 2 || total_frames < 1 || total_frames > 100 ||
        window_size < 1 || window_size > total_frames)
        return 1;
    printf("Enter Tt and Tp (ms): ");
    if (scanf("%d%d", &transmission_time, &propagation_time) != 2 || transmission_time < 1 ||
        transmission_time > 10000 || propagation_time < 0 || propagation_time > 10000)
        return 1;
    printf("Frame to lose (0 for none): ");
    if (scanf("%d", &lost_frame) != 1 || lost_frame < 0 || lost_frame > total_frames)
        return 1;
    printf("Enter sequence bits: ");
    if (scanf("%d", &sequence_bits) != 1 || sequence_bits < 1 || sequence_bits > 16 ||
        window_size >= (1 << sequence_bits))
        return 1;
    printf("Enter timeout (ms): ");
    if (scanf("%d", &timeout) != 1 || timeout < window_size * transmission_time + 2 * propagation_time)
        return 1;

    printf("RTT (2Tp): %d ms; ACK cycle (Tt+2Tp): %d ms\n", 2 * propagation_time,
        transmission_time + 2 * propagation_time);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    struct timeval socket_timeout = { 0, 300000 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9103);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 || setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &socket_timeout, sizeof(socket_timeout)) < 0)
    {
        perror("socket/timeout");
        return 1;
    }
    while (window_start <= total_frames)
    {
        while (next_frame <= total_frames && next_frame < window_start + window_size)
        {
            if (next_send_time < current_time)
            {
                next_send_time = current_time;
            }
            if (next_frame == window_start)
            {
                timer = next_send_time + timeout;
            }
            printf("Frame %d (Seq %d) sent at %d ms", next_frame, (next_frame - 1) % (1 << sequence_bits),
                next_send_time);
            if (next_frame == lost_frame)
            {
                printf(" (LOST)\n");
                lost_frame = 0;
            }
            else
            {
                sprintf(buffer, "%d %d %d %d", next_frame, total_frames,
                    next_send_time + transmission_time + propagation_time, propagation_time);
                if (sendto(sockfd, buffer, strlen(buffer) + 1, 0, (struct sockaddr *) &address, sizeof(address)) < 0)
                {
                    perror("sendto");
                    close(sockfd);
                    return 1;
                }
                printf("\n");
            }
            next_send_time += transmission_time;
            next_frame++;
            transmissions++;
        }
        printf("Window [%d-%d], timer expires at %d ms\n", window_start,
            window_start + window_size - 1 < total_frames ? window_start + window_size - 1 : total_frames,
            timer);
        int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, NULL, NULL);
        if (bytes_received < 0)
        {
            if (errno != EAGAIN && errno != EWOULDBLOCK)
            {
                perror("recvfrom");
                close(sockfd);
                return 1;
            }
            current_time = timer > next_send_time ? timer : next_send_time;
            printf("TIMEOUT at %d ms: Go back to frame %d\n", current_time, window_start);
            next_frame = window_start;
        }
        else
        {
            buffer[bytes_received] = '\0';
            if (sscanf(buffer, "%d%d", &ack_number, &ack_time) != 2)
                continue;
            if (ack_time > current_time)
            {
                current_time = ack_time;
            }
            printf("ACK %d at %d ms\n", ack_number, current_time);
            if (ack_number >= window_start && ack_number < next_frame)
            {
                window_start = ack_number + 1;
                timer = current_time + timeout;
            }
        }
        printf("Sender elapsed time: %d ms\n\n", current_time);
    }

    printf("All frames acknowledged\nTotal transmissions: %d\nRetransmissions: %d\nTotal sender time: %d ms\nUseful link utilization: %.2f%%\n",
        transmissions, transmissions - total_frames, current_time,
        100.0 * total_frames * transmission_time / current_time);

    close(sockfd);
    return 0;
}
