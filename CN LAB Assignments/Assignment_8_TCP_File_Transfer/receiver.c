/* Assignment 8: TCP file transfer receiver (Ubuntu/Linux). */
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9301
#define SIZE 1024
#define NAME_SIZE 32

/* TCP is a stream: keep reading until the required bytes arrive. */
static int receive_all(int sock, void *data, size_t length)
{
    unsigned char *p = data;
    size_t received = 0;
    while (received < length) {
        ssize_t n = recv(sock, p + received, length - received, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return 0;
        received += (size_t)n;
    }
    return 1;
}

static uint32_t checksum(uint32_t hash, const unsigned char *data, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        hash ^= data[i];
        hash *= UINT32_C(16777619);
    }
    return hash;
}

int main(void)
{
    int server_sock = -1, client_sock = -1, opt = 1, result = 1;
    int partial_created = 0;
    struct sockaddr_in server = {0};
    FILE *fp = NULL;
    const char *filename = NULL, *partial = NULL, *original = NULL, *type = NULL;
    unsigned char header[1 + NAME_SIZE + 8], buffer[SIZE], ack = 0, extra;
    uint64_t expected = 0, total = 0, blocks = 0;
    uint32_t hash = UINT32_C(2166136261), wire_hash;
    ssize_t n;

    printf("========== TCP FILE TRANSFER RECEIVER ==========\n");
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) { perror("Socket creation failed"); goto cleanup; }
    if (setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt failed"); goto cleanup;
    }
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(server_sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Bind failed"); goto cleanup;
    }
    if (listen(server_sock, 1) < 0) { perror("Listen failed"); goto cleanup; }
    printf("Receiver waiting for sender on port %d...\n", PORT);
    fflush(stdout);
    do { client_sock = accept(server_sock, NULL, NULL); }
    while (client_sock < 0 && errno == EINTR);
    if (client_sock < 0) { perror("Accept failed"); goto cleanup; }
    printf("Sender connected successfully.\n\n");

    if (!receive_all(client_sock, header, sizeof(header))) {
        fprintf(stderr, "Incomplete file information received.\n"); goto cleanup;
    }
    /* Only accept the three known types; never use a remote path to open files. */
    if (header[0] == 1) {
        type = "Text"; original = "sample.txt"; filename = "received.txt"; partial = "received.txt.part";
    } else if (header[0] == 2) {
        type = "Audio"; original = "audio.mp3"; filename = "received.mp3"; partial = "received.mp3.part";
    } else if (header[0] == 3) {
        type = "Video"; original = "video.mp4"; filename = "received.mp4"; partial = "received.mp4.part";
    } else {
        fprintf(stderr, "Invalid file type received.\n"); goto cleanup;
    }
    /* Verify the transmitted filename manually. */
    int ended = 0;
    for (int i = 0; i < NAME_SIZE; i++) {
        unsigned char c = ended ? 0 : (unsigned char)original[i];
        if (header[1+i] != c) { fprintf(stderr, "Invalid filename in header.\n"); goto cleanup; }
        if (c == 0) ended = 1;
    }
    for (int i = 0; i < 8; i++) expected = (expected << 8) | header[1 + NAME_SIZE + i];
    printf("File Type          : %s\nOriginal Filename  : %s\n", type, original);
    printf("Output Filename    : %s\nExpected File Size : %" PRIu64 " bytes\n", filename, expected);
    /* A partial file is renamed only after all verification checks pass. */
    fp = fopen(partial, "wbx");
    if (!fp) { perror("Output file opening failed (check existing .part file)"); goto cleanup; }
    partial_created = 1;
    printf("\nReceiving file...\n");
    while (total < expected) {
        size_t want = expected - total < SIZE ? (size_t)(expected - total) : SIZE;
        if (!receive_all(client_sock, buffer, want)) {
            fprintf(stderr, "Incomplete file: connection ended before expected size.\n"); goto cleanup;
        }
        if (fwrite(buffer, 1, want, fp) != want) { perror("Writing file failed"); goto cleanup; }
        hash = checksum(hash, buffer, want);
        total += want;
        blocks++;
        if (blocks <= 3 || blocks % 100 == 0 || total == expected)
            printf("Block %" PRIu64 " : %zu bytes received (%.2f%%)\n",
                   blocks, want, 100.0 * (double)total / (double)expected);
    }
    if (!receive_all(client_sock, &wire_hash, sizeof(wire_hash))) {
        fprintf(stderr, "Missing file checksum.\n"); goto cleanup;
    }
    do { n = recv(client_sock, &extra, 1, 0); } while (n < 0 && errno == EINTR);
    if (n != 0) { fprintf(stderr, "Unexpected extra data or socket error.\n"); goto cleanup; }
    printf("\n========== FILE VERIFICATION ==========\n");
    printf("Expected Bytes    : %" PRIu64 "\nReceived Bytes    : %" PRIu64 "\nFile Size Match   : YES\n", expected, total);
    printf("Sender Checksum   : %08" PRIx32 "\nReceiver Checksum : %08" PRIx32 "\n", ntohl(wire_hash), hash);
    if (hash != ntohl(wire_hash)) {
        fprintf(stderr, "Checksum Match    : NO\nFile rejected.\n"); goto cleanup;
    }
    printf("Checksum Match    : YES\n");
    if (fclose(fp) != 0) { fp = NULL; perror("Closing output file failed"); goto cleanup; }
    fp = NULL;
    if (rename(partial, filename) != 0) { perror("Saving verified file failed"); goto cleanup; }
    partial_created = 0;
    printf("File saved successfully: %s\n", filename);
    ack = 1;
    if (send(client_sock, &ack, 1, MSG_NOSIGNAL) != 1) {
        fprintf(stderr, "File saved, but confirmation could not be sent.\n"); goto cleanup;
    }
    printf("Confirmation sent to sender.\n");
    result = 0;
cleanup:
    if (fp) fclose(fp);
    if (partial_created) unlink(partial);
    if (client_sock >= 0) {
        if (result != 0 && ack == 0) (void)send(client_sock, &ack, 1, MSG_NOSIGNAL);
        close(client_sock);
    }
    if (server_sock >= 0) close(server_sock);
    return result;
}
