#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <errno.h>

void send_frame(int sockfd, struct sockaddr_in peer, int frame, int total_frames, int window_size, int arrival, int propagation_time)
{
    char buffer[80];
    sprintf(buffer, "%d %d %d %d %d", frame, total_frames, window_size, arrival, propagation_time);
    if (sendto(sockfd, buffer, strlen(buffer) + 1, 0, (struct sockaddr *) &peer, sizeof(peer)) < 0)
    {
        perror("sendto");
        exit(1);
    }
}

void send_frames(int sockfd, struct sockaddr_in peer)
{
    int total_frames, window_size, transmission_time, propagation_time, lost_frame;
    int window_start = 1, next_frame = 1;
    int current_time = 0, next_send_time = 0, ack_number, ack_time;
    int acknowledged[101] = { 0 }, timer[101] = { 0 };
    char buffer[80];
    printf("Enter frames, window size: ");
    if (scanf("%d%d", &total_frames, &window_size) != 2 || total_frames < 1 || total_frames > 100 ||
        window_size < 1 || window_size > total_frames)
    {
        exit(1);
    }
    printf("Enter Tt and Tp (ms): ");
    if (scanf("%d%d", &transmission_time, &propagation_time) != 2 || transmission_time < 1 ||
        transmission_time > 10000 || propagation_time < 0 || propagation_time > 10000)
    {
        exit(1);
    }
    printf("Frame to lose (0 for none): ");
    if (scanf("%d", &lost_frame) != 1 || lost_frame < 0 || lost_frame > total_frames)
    {
        exit(1);
    }
    int timeout, sequence_bits, transmissions = 0;
    printf("Enter sequence bits: ");
    if (scanf("%d", &sequence_bits) != 1 || sequence_bits < 1 || sequence_bits > 16 ||
        window_size > (1 << (sequence_bits - 1)))
    {
        exit(1);
    }
    printf("Enter timeout (ms): ");
    if (scanf("%d", &timeout) != 1 || timeout < window_size * transmission_time + 2 * propagation_time)
    {
        exit(1);
    }

    printf("RTT (2Tp): %d ms; ACK cycle (Tt+2Tp): %d ms\n", 2 * propagation_time,
        transmission_time + 2 * propagation_time);
    struct timeval socket_timeout = { 0, 300000 };
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &socket_timeout, sizeof(socket_timeout));
    while (window_start <= total_frames)
    {
        while (next_frame <= total_frames && next_frame < window_start + window_size)
        {
            if (next_send_time < current_time)
            {
                next_send_time = current_time;
            }
            timer[next_frame] = next_send_time + timeout;
            printf("Frame %d (Seq %d) sent at %d ms, timer expires %d ms", next_frame,
                (next_frame - 1) % (1 << sequence_bits), next_send_time, timer[next_frame]);
            if (next_frame == lost_frame)
            {
                puts(" (LOST)");
                lost_frame = 0;
            }
            else
            {
                puts("");
                send_frame(sockfd, peer, next_frame, total_frames, window_size,
                    next_send_time + transmission_time + propagation_time, propagation_time);
            }
            next_send_time += transmission_time;
            next_frame++;
            transmissions++;
        }
        printf("Sender window [%d-%d], elapsed %d ms; active timers:", window_start,
            window_start + window_size - 1 < total_frames ? window_start + window_size - 1 : total_frames,
            current_time);
        for (int i = window_start; i < next_frame; i++)
        {
            if (!acknowledged[i])
            {
                printf(" P%d=%d", i, timer[i]);
            }
        }
        puts("");
        int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, NULL, NULL);
        if (bytes_received < 0)
        {
            if (errno != EAGAIN && errno != EWOULDBLOCK)
            {
                perror("recvfrom");
                exit(1);
            }
            int frame = 0;
            for (int i = window_start; i < next_frame; i++)
            {
                if (!acknowledged[i] && (!frame || timer[i] < timer[frame]))
                {
                    frame = i;
                }
            }
            if (!frame)
            {
                exit(1);
            }
            if (current_time < timer[frame])
            {
                current_time = timer[frame];
            }
            if (next_send_time < current_time)
            {
                next_send_time = current_time;
            }
            printf("TIMEOUT %d ms: retransmit ONLY frame %d at %d ms\n", current_time, frame, next_send_time);
            send_frame(sockfd, peer, frame, total_frames, window_size,
                next_send_time + transmission_time + propagation_time, propagation_time);
            timer[frame] = next_send_time + timeout;
            printf("New timer P%d: %d ms\n", frame, timer[frame]);
            next_send_time += transmission_time;
            transmissions++;
        }
        else
        {
            buffer[bytes_received] = 0;
            if (sscanf(buffer, "%d%d", &ack_number, &ack_time) != 2 || ack_number < window_start ||
                ack_number >= next_frame)
                continue;
            if (ack_time > current_time)
            {
                current_time = ack_time;
            }
            acknowledged[ack_number] = 1;
            printf("ACK %d at %d ms; timer stopped\n", ack_number, current_time);
            while (window_start <= total_frames && acknowledged[window_start])
            {
                window_start++;
            }
        }
    }

    printf("Total transmissions: %d\nRetransmissions: %d\nTotal sender time: %d ms\nUseful link utilization: %.2f%%\n",
        transmissions, transmissions - total_frames, current_time,
        100.0 * total_frames * transmission_time / current_time);
    socket_timeout = (struct timeval){ 0, 0 };
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &socket_timeout, sizeof(socket_timeout));
    sendto(sockfd, "END", 4, 0, (struct sockaddr *) &peer, sizeof(peer));
}

void receive_frames(int sockfd)
{
    int window_start = 1, receiver_time = 0;
    int received[101] = { 0 };
    int frame, total_frames, window_size, arrival, propagation_time;
    char buffer[80];
    struct sockaddr_in peer;
    socklen_t address_length = sizeof(peer);

    puts("Waiting for peer...");
    while (1)
    {
        int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *) &peer, &address_length);
        if (bytes_received <= 0)
        {
            exit(1);
        }
        buffer[bytes_received] = 0;
        if (!strcmp(buffer, "END"))
            break;
        if (sscanf(buffer, "%d%d%d%d%d", &frame, &total_frames, &window_size, &arrival, &propagation_time) != 5 ||
            total_frames < 1 || total_frames > 100 || frame < 1 || frame > total_frames ||
            window_size < 1 || window_size > total_frames)
        {
            exit(1);
        }
        printf("Receiver window [%d-%d]: frame %d at %d ms", window_start,
            window_start + window_size - 1 < total_frames ? window_start + window_size - 1 : total_frames,
            frame, arrival);
        if (frame >= window_start && frame < window_start + window_size)
        {
            received[frame] = 1;
            puts(frame == window_start ? " ACCEPTED" : " BUFFERED");
        }
        else if (frame < window_start)
        {
            puts(" DUPLICATE");
        }
        else
        {
            puts(" OUTSIDE WINDOW");
            continue;
        }
        while (window_start <= total_frames && received[window_start])
        {
            printf("Delivered frame %d\n", window_start);
            window_start++;
        }
        if (arrival > receiver_time)
        {
            receiver_time = arrival;
        }
        printf("ACK %d sent, receiver elapsed %d ms\n", frame, receiver_time);
        sprintf(buffer, "%d %d", frame, arrival + propagation_time);
        sendto(sockfd, buffer, strlen(buffer) + 1, 0, (struct sockaddr *) &peer, address_length);
    }
    printf("Total receiver time: %d ms\n", receiver_time);
}

int main(void)
{
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 }, peer = { 0 };
    address.sin_family = peer.sin_family = AF_INET;
    address.sin_port = htons(9406);
    peer.sin_port = htons(9306);
    address.sin_addr.s_addr = peer.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("bind");
        return 1;
    }
    receive_frames(sockfd);
    send_frames(sockfd, peer);

    close(sockfd);
    return 0;
}
