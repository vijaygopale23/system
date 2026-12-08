/* Assignment 5: SELECTIVE REPEAT ARQ | UDP localhost | logical time simulation */
#define PORT 9005
#define TITLE "SELECTIVE REPEAT ARQ"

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

/* This peer implements the receiving window and ACK generation. The
   absolute ID in a data message is only for logging/controlled loss;
   acceptance and ACK decisions use the modulo sequence number. */
int receive_frames(int sock, Config *c)
{
    int expected = 1, received = 0, lost = 0, discarded = 0, buffered_count = 0, acks = 0;
    int dropped[MAX+1] = {0};
    int buffer[MAX+1] = {0};
    for (;;) {
        Message f, reply = {0};
        if (!get_message(sock,&f)) return 0;
        if (f.type == DONE) {
            if (expected != c->n+1) return 0;
            reply.type = FINISHED;
            if (!put_message(sock,&reply)) return 0;
            break;
        }
        if (f.type != FRAME || f.id < 1 || f.id > c->n ||
            f.seq < 0 || f.seq >= c->range) return 0;
        reply.time = f.time;
        if (c->lose[f.id] && !dropped[f.id]) {
            dropped[f.id] = 1;
            lost++;
            printf("%lld ms\tPacket %d (Seq %d) simulated as LOST\n",f.time,f.id,f.seq);
            printf("\t\tNo ACK sent\n");
            /* A bookkeeping reply lets the logical clock proceed; it is
               NOT a protocol ACK and does not tell the ARQ logic to retry. */
            reply.type = DROPPED;
            if (!put_message(sock,&reply)) return 0;
            continue;
        }
        int expected_seq = (expected-1)%c->range;
        int offset = (f.seq-expected_seq+c->range)%c->range;
        /* Selective Repeat accepts a frame within its receiving window. */
        if (offset < c->w && expected+offset <= c->n) {
            int id = expected+offset;
            if (!buffer[id]) {
                buffer[id] = 1;
                received++;
                if (offset) {
                    buffered_count++;
                    printf("%lld ms\tPacket %d received out of order; buffered\n",f.time,id);
                    printf("\t\tReceiver Buffer: [");
                    int first = 1;
                    for (int i=expected; i<=c->n; i++) if (buffer[i]) {
                        printf("%s%d",first?"":", ",i); first=0;
                    }
                    printf("]\n");
                } else printf("%lld ms\t%sPacket %d (Seq %d) received\n",f.time,
                              f.attempt>1?"Retransmitted ":"",id,f.seq);
            }
            reply.type = ACK;
            reply.seq = f.seq;
            printf("\t\tIndividual ACK %d sent\n",id);
            while (expected<=c->n && buffer[expected]) {
                printf("\t\tPacket %d delivered to upper layer\n",expected);
                buffer[expected++] = 0;
            }
        } else {
            int back = (expected_seq-f.seq+c->range)%c->range;
            if (back>=1 && back<=c->w && expected-back>=1) {
                reply.type = ACK;
                reply.seq = f.seq;
                printf("%lld ms\tDuplicate Packet %d; ACK repeated\n",f.time,expected-back);
            } else {
                discarded++;
                reply.type = NO_ACK;
                printf("%lld ms\tPacket outside receive window; discarded\n",f.time);
            }
        }
        if (reply.type == ACK) acks++;
        if (!put_message(sock,&reply)) return 0;
    }
    printf("\nTotal Successful Packets : %d\n",received);
    printf("Total Simulated Losses   : %d\n",lost);
    printf("Out-of-Order Discards    : %d\n",discarded);
    printf("Out-of-Order Buffered    : %d\n",buffered_count);
    printf("Total ACKs Sent          : %d\n",acks);
    printf("All packets received successfully.\n");
    return 1;
}

int main(void)
{
    int sock = socket(AF_INET,SOCK_DGRAM,0);
    if (sock < 0) { perror("socket"); return 1; }
    struct sockaddr_in addr = {0}, peer = {0};
    socklen_t len = sizeof(peer);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(sock,(struct sockaddr*)&addr,sizeof(addr)) < 0) {
        perror("bind"); close(sock); return 1;
    }
    printf("========== %s RECEIVER ==========\n",TITLE);
    printf("Waiting for sender on UDP port %d...\n",PORT);
    fflush(stdout);
    Config c;
    if (recvfrom(sock,&c,sizeof(c),0,(struct sockaddr*)&peer,&len) != sizeof(c) ||
        c.n < 1 || c.n > MAX || c.w < 1 || c.w > MAX || c.range < 2 ||
        c.range > 256 || c.tt < 1 || c.tp < 0) {
        printf("Invalid configuration.\n"); close(sock); return 1;
    }
    if (connect(sock,(struct sockaddr*)&peer,len) < 0) {
        perror("connect"); close(sock); return 1;
    }
    Message ready = {READY,0,0,0,0};
    if (!put_message(sock,&ready)) { close(sock); return 1; }
    int ok = receive_frames(sock,&c);
    close(sock);
    return ok ? 0 : 1;
}
