#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <time.h>

#define MAX 100
#define PORT 9505

long long now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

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
    int timeout;
    printf("Frame to lose (0 for none): ");
    if (scanf("%d", &loss) != 1 || loss < 0 || loss > n) return 1;
    printf("Timeout (ms): ");
    if (scanf("%d", &timeout) != 1 || timeout < 100 || timeout > 10000) return 1;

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
    int acked[MAX + 1] = {0};
    long long deadline[MAX + 1] = {0};
    while (base <= n) {
        while (next <= n && next < base + w) {
            if (!send_frame(sock, next, 0)) goto fail;
            deadline[next] = now_ms() + timeout;
            next++;
            sent++;
        }

        long long now = now_ms();
        for (int i = base; i < next; i++) {
            if (!acked[i] && now >= deadline[i]) {
                printf("Timeout %d\n", i);
                if (!send_frame(sock, i, 1)) goto fail;
                deadline[i] = now_ms() + timeout;
                sent++;
            }
        }

        long long first = deadline[base];
        for (int i = base; i < next; i++)
            if (!acked[i] && deadline[i] < first) first = deadline[i];

        long long left = first - now_ms();
        int r = get_ack(sock, &ack, left > 0 ? (int)left : 0);
        if (r < 0) goto fail;
        if (r == 1 && ack >= base && ack < next && !acked[ack]) {
            printf("ACK %d\n", ack);
            acked[ack] = 1;
            while (base <= n && acked[base]) base++;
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
