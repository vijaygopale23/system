#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX 100
#define PORT 9505

int send_ack(int sock, int ack)
{
    if (send(sock, &ack, sizeof(ack), 0) != sizeof(ack)) {
        perror("send ACK");
        return 0;
    }
    printf("ACK %d\n", ack);
    return 1;
}

int main(void)
{
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr = {0}, peer = {0};
    socklen_t len = sizeof(peer);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (sock < 0 || bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("socket/bind");
        return 1;
    }
    printf("Waiting...\n");
    int config[3];
    if (recvfrom(sock, config, sizeof(config), 0,
                 (struct sockaddr *)&peer, &len) != sizeof(config)) {
        close(sock);
        return 1;
    }
    if (connect(sock, (struct sockaddr *)&peer, len) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }
    int n = config[0], w = config[1], loss = config[2];
    if (n < 1 || n > MAX || w < 1 || w > n || loss < 0 || loss > n) {
        printf("Invalid parameters\n");
        close(sock);
        return 1;
    }
    int expected = 1;
    int dropped = 0;
    int buffered[MAX + 1] = {0};
    while (expected <= n) {
        int frame;
        if (recv(sock, &frame, sizeof(frame), 0) != sizeof(frame)) {
            perror("receive");
            close(sock);
            return 1;
        }
        if (frame < 1 || frame > n) continue;
        if (frame == loss && !dropped) {
            printf("Lost %d\n", frame);
            dropped = 1;
            continue;
        }
        if (frame < expected) {
            if (!send_ack(sock, frame)) { close(sock); return 1; }
        } else if (frame < expected + w) {
            if (!buffered[frame]) {
                buffered[frame] = 1;
                if (frame != expected) printf("Buffer %d\n", frame);
                else printf("Receive %d\n", frame);
            }
            if (!send_ack(sock, frame)) { close(sock); return 1; }
            while (expected <= n && buffered[expected]) {
                printf("Deliver %d\n", expected);
                buffered[expected] = 0;
                expected++;
            }
        } else {
            printf("Discard %d\n", frame);
        }
    }

    printf("All %d frames delivered\n", n);
    close(sock);
    return 0;
}
