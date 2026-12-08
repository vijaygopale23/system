#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>

#define MAX 100
#define PORT 9503

int send_frame(int sock, int frame, int retry)
{
    if (send(sock, &frame, sizeof(frame), 0) != sizeof(frame)) {
        perror("send");
        return 0;
    }
    printf("%s %d\n", retry ? "Resend" : "Send", frame);
    return 1;
}

/* Returns 1 for an ACK, 0 for timeout, -1 for a socket error. */
int get_ack(int sock, int *ack, int timeout)
{
    struct pollfd p = {sock, POLLIN, 0};
    int r = poll(&p, 1, timeout);
    if (r <= 0) return r;
    if (recv(sock, ack, sizeof(*ack), 0) != sizeof(*ack)) return -1;
    return 1;
}

int main(void)
{
    int n, w = 1, loss = 0;
    printf("Number of frames: ");
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX) return 1;
    printf("Window size: ");
    if (scanf("%d", &w) != 1 || w < 1 || w > n) return 1;

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (sock < 0 || connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("socket/connect");
        return 1;
    }

    int config[3] = {n, w, loss};
    if (send(sock, config, sizeof(config), 0) != sizeof(config)) {
        perror("send config");
        close(sock);
        return 1;
    }
    int sent = 0;

    int base = 1, next = 1, ack;
    while (base <= n) {
        while (next <= n && next < base + w) {
            if (!send_frame(sock, next, 0)) goto fail;
            next++;
            sent++;
        }
        if (get_ack(sock, &ack, 5000) != 1) goto fail;
        if (ack >= base && ack < next) {
            printf("ACK %d\n", ack);
            base = ack + 1;
        }
    }

    printf("Frames: %d, Transmissions: %d\n", n, sent);
    close(sock);
    return 0;

fail:
    printf("Transfer failed\n");
    close(sock);
    return 1;
}
