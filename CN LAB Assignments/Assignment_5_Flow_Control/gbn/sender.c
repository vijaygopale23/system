/* Assignment 5: GO-BACK-N ARQ | UDP localhost | logical time simulation */
#define PORT 9004
#define TITLE "GO-BACK-N ARQ"

#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>

#define MAX 100
#define EVENTS 10201
#define READY 1
#define FRAME 2
#define ACK 3
#define DROPPED 4
#define DONE 5
#define FINISHED 6
#define NO_ACK 7

/* Native C structures: both programs run on the same Ubuntu machine. */
typedef struct {
    int n, tt, tp, w, bits, range, timeout;
    int lose[MAX + 1];
} Config;

typedef struct {
    int type, id, seq, attempt;
    long long time;
} Message;

/* Only essential C/POSIX input, output and socket functions are used. */
int put_message(int sock, Message *msg)
{
    if (send(sock, msg, sizeof(*msg), 0) != sizeof(*msg)) {
        perror("send");
        return 0;
    }
    return 1;
}

/* Wall-clock guard for a failed peer, NOT a simulated ARQ timer. */
int get_message(int sock, Message *msg)
{
    struct pollfd p = {sock, POLLIN, 0};
    int r = poll(&p, 1, 5000);
    if (r <= 0 || recv(sock, msg, sizeof(*msg), 0) != sizeof(*msg)) {
        printf("Socket error or peer not responding. Restart both programs.\n");
        return 0;
    }
    return 1;
}
/* Input validation; invalid input terminates with a clear message. */
int read_int(const char *prompt, int *v, int min, int max)
{
    printf("%s", prompt);
    fflush(stdout);
    if (scanf("%d", v) != 1 || *v < min || *v > max) {
        printf("Invalid input. Allowed range: %d to %d.\n", min, max);
        return 0;
    }
    return 1;
}

int read_config(Config *c)
{
    int i;
    if (!read_int("Enter total number of packets: ", &c->n, 1, MAX) ||
        !read_int("Enter transmission time (Tt) in ms: ", &c->tt, 1, 10000) ||
        !read_int("Enter propagation time (Tp) in ms: ", &c->tp, 0, 10000))
        return 0;
    c->w = 1;
    c->bits = 1;
    if (!read_int("Enter sender window size: ", &c->w, 1, MAX) ||
        !read_int("Enter number of sequence bits: ", &c->bits, 1, 8))
        return 0;
    c->range = 1;
    for (i = 0; i < c->bits; i++) c->range *= 2;
    int limit = c->range - 1;
    if (c->w > limit) {
        printf("Invalid window: maximum for %d bits is %d.\n", c->bits, limit);
        return 0;
    }
    c->timeout = 0;
    for (i = 0; i <= MAX; i++) c->lose[i] = 0;
    int count, id;
    if (!read_int("Enter timeout duration in ms: ", &c->timeout,
                  2 * c->tp + 1, 1000000) ||
        !read_int("Enter number of packets to lose: ", &count, 0, c->n))
        return 0;
    if (count) printf("Enter packet numbers to lose: ");
    for (i = 0; i < count; i++) {
        if (scanf("%d", &id) != 1 || id < 1 || id > c->n || c->lose[id]) {
            printf("Invalid or duplicate packet number.\n");
            return 0;
        }
        c->lose[id] = 1;
    }
    return 1;
}

void show_config(Config *c)
{
    printf("\n========== %s ==========\n", TITLE);
    printf("Total Packets         : %d\n", c->n);
    printf("Transmission Time     : %d ms\n", c->tt);
    printf("Propagation Time      : %d ms\n", c->tp);
    printf("RTT (2Tp)             : %d ms\n", 2 * c->tp);
    printf("Alpha                 : %.2f\n", (double)c->tp / c->tt);
    printf("Window for Full Efficiency: %d\n", 1 + (2*c->tp+c->tt-1)/c->tt);
    printf("Sender Window Size    : %d\n", c->w);
    printf("Receiver Window Size  : %d\n", 1);
    printf("Sequence Bits         : %d\n", c->bits);
    printf("Sequence Number Range : 0 to %d\n", c->range-1);
    printf("Timeout               : %d ms\n", c->timeout);
    printf("Packets to Lose       :");
    int count = 0;
    for (int i = 1; i <= c->n; i++) if (c->lose[i]) {
        printf(" %d", i); count++;
    }
    if (!count) printf(" None");
    printf("\n");
    printf("\nTIME             EVENT\n-----------------------------------------------\n");
}

/* ACK events are appended in arrival order because Tp is constant. */
static Message events[EVENTS];
static int head = 0, tail = 0;

/* Show the actual UDP frame at its modeled arrival time. The reply is
   either an ACK or a simulation-only notice. A loss notice never advances
   the sender window and never stops its ARQ timer. */
int transmit(int sock, Config *c, int id, int attempt, long long end)
{
    Message f = {FRAME, id, (id-1)%c->range, attempt, end+c->tp};
    Message reply;
    if (!put_message(sock, &f) || !get_message(sock, &reply)) return 0;
    if (reply.type == DROPPED || reply.type == NO_ACK) return 1;
    if (reply.type != ACK || tail >= EVENTS) return 0;
    /* Model ACK propagation, instead of using real sleep(). */
    reply.time += c->tp;
    events[tail++] = reply;
    return 1;
}

void show_window(Config *c, int base, int next, int acked[])
{
    (void)c;
    printf("                 Outstanding: [");
    int first = 1;
    for (int i = base; i < next; i++) {
        if (!acked[i]) {
            printf("%s%d", first ? "" : ", ", i);
            first = 0;
        }
    }
    printf("]\n");
}

/* This loop is a discrete-event simulation. The sender can transmit a
   new frame while earlier frames and their ACKs are in propagation.
   time jumps to the next event, not to the next real CPU clock tick. */
int simulate(int sock, Config *c)
{
    int base = 1, next = 1, tx = 0, sent = 0, losses = 0;
    int attempts[MAX+1] = {0}, acked[MAX+1] = {0};
    long long time = 0, end = 0;
    long long timer = -1;
    int retry = 0, retry_end = 0;
    while (base <= c->n) {
        /* Finish the current transmission before handling same-time ACKs. */
        if (tx && end == time) {
            if (!transmit(sock, c, tx, attempts[tx], time)) return 0;
            if (tx == base && timer < 0) timer = time + c->timeout;
            tx = 0;
        }

        /* An ACK carries a modulo sequence number, not an absolute frame ID.
           Map it to the unique matching frame in the current sender window. */
        while (head < tail && events[head].time <= time) {
            int seq = events[head++].seq, id = 0;
            for (int i = base; i < next; i++)
                if ((i-1)%c->range == seq && attempts[i]) { id = i; break; }
            if (!id || acked[id]) {
                printf("%lld ms\t\tDuplicate ACK (Seq %d) ignored\n", time, seq);
                continue;
            }
            printf("%lld ms\t\t%sACK %d (Seq %d) received\n",time,
                   "Cumulative ",id,seq);
            for (int i = base; i <= id; i++) acked[i] = 1;
            base = id + 1;
            /* Restart the one oldest-frame timer on a cumulative advance.
               If the new base is still being sent, start it at completion. */
            timer = (base < next && base != tx) ? time+c->timeout : -1;
            show_window(c, base, next, acked);
        }
        if (base > c->n) break;

        /* Select retransmissions before new frames. */
        int chosen = 0;
        if (timer >= 0 && time >= timer) {
            printf("%lld ms\t\tTIMEOUT for Packet %d!\n",time,base);
            retry = base;
            retry_end = next-1;
            timer = -1;
            printf("                 Retransmit Window: [%d..%d]\n",retry,retry_end);
        }
        if (!tx && retry) {
            while (retry <= retry_end && acked[retry]) retry++;
            if (retry <= retry_end) chosen = retry++;
            if (retry > retry_end) retry = 0;
        }
        if (!tx && !chosen && next <= c->n && next < base+c->w)
            chosen = next++;
        if (chosen) {
            tx = chosen;
            end = time + c->tt;
            attempts[tx]++;
            sent++;
            if (attempts[tx] == 1 && c->lose[tx]) losses++;
            printf("%lld-%lld ms\t%s Packet %d (Seq %d)\n",time,end,
                   attempts[tx] == 1 ? "Transmitting" : "Retransmitting",
                   tx,(tx-1)%c->range);
        }

        /* Advance to the earliest future event: transmission completion,
           ACK arrival, or a timer expiry. A busy link finishes its current
           frame before a Selective Repeat retransmission can begin. */
        long long future = -1;
        if (tx) future = end;
        if (head < tail && (future < 0 || events[head].time < future))
            future = events[head].time;
        if (timer >= 0 && (future < 0 || timer < future)) future = timer;
        if (future <= time || sent > EVENTS-1) {
            printf("Simulation cannot make progress.\n");
            return 0;
        }
        if (!tx && future > time)
            printf("%lld-%lld ms\tWaiting for ACK or timeout\n",time,future);
        time = future;
    }
    Message done = {DONE,0,0,0,time}, reply;
    if (!put_message(sock,&done) || !get_message(sock,&reply) || reply.type != FINISHED)
        return 0;
    printf("-----------------------------------------------\n");
    printf("Total Original Packets : %d\n",c->n);
    printf("Lost Packets           : %d\n",losses);
    printf("Successful Packets     : %d\n",c->n);
    printf("Retransmissions        : %d\n",sent-c->n);
    printf("Total Transmissions    : %d\n",sent);
    printf("Total Time Required    : %lld ms\n",time);
    printf("Useful Link Utilization: %.2f%%\n",100.0*c->n*c->tt/time);
    printf("All packets transmitted successfully.\n");
    return 1;
}

int main(void)
{
    Config c = {0};
    if (!read_config(&c)) return 1;
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return 1; }
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (connect(sock,(struct sockaddr*)&addr,sizeof(addr)) < 0) {
        perror("connect"); close(sock); return 1;
    }
    Message reply;
    if (send(sock,&c,sizeof(c),0) != sizeof(c) ||
        !get_message(sock,&reply) || reply.type != READY) {
        printf("Start the matching receiver first.\n"); close(sock); return 1;
    }
    show_config(&c);
    int ok = simulate(sock,&c);
    close(sock);
    return ok ? 0 : 1;
}
