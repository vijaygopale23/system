/* Assignment 8: TCP file transfer sender (Ubuntu/Linux). */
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

/* TCP can accept fewer bytes than requested. */
static int send_all(int sock, const void *data, size_t length)
{
    const unsigned char *p = data;
    size_t sent = 0;
    while (sent < length) {
        ssize_t n = send(sock, p + sent, length - sent, MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return 0;
        sent += (size_t)n;
    }
    return 1;
}

/* FNV-1a: simple non-cryptographic checksum, updated byte by byte. */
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
    int choice, ch, sock = -1, result = 1;
    FILE *fp = NULL;
    const char *filename;
    unsigned char buffer[SIZE], header[1 + NAME_SIZE + 8] = {0};
    uint64_t total = 0, chunks = 0, size;
    uint32_t hash = UINT32_C(2166136261), wire_hash;
    unsigned char ack;
    ssize_t n;
    struct sockaddr_in server = {0};

    printf("========== TCP FILE TRANSFER SENDER ==========\n");
    printf("1. Text file\n2. Audio file (MP3)\n3. Video file (MP4)\n");
    printf("Enter choice: ");
    fflush(stdout);
    /* Read exactly one menu digit, allowing surrounding spaces. */
    do { ch = getchar(); } while (ch == ' ' || ch == '\t');
    if (ch < '1' || ch > '3') {
        fprintf(stderr, "Invalid choice: enter 1, 2 or 3.\n");
        return 1;
    }
    choice = ch - '0';
    do { ch = getchar(); } while (ch == ' ' || ch == '\t' || ch == '\r');
    if (ch != '\n' && ch != EOF) {
        fprintf(stderr, "Invalid choice: enter one number only.\n");
        return 1;
    }
    if (choice == 1) filename = "sample.txt";
    else if (choice == 2) filename = "audio.mp3";
    else filename = "video.mp4";

    /* Check the source file before connecting. */
    fp = fopen(filename, "rb");
    if (!fp) { perror("File opening failed"); goto cleanup; }
    if (fseek(fp, 0, SEEK_END) != 0) { perror("fseek"); goto cleanup; }
    long end = ftell(fp);
    if (end < 0 || fseek(fp, 0, SEEK_SET) != 0) {
        perror("Cannot determine file size"); goto cleanup;
    }
    size = (uint64_t)end;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("Socket creation failed"); goto cleanup; }
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Connection failed (start receiver first)"); goto cleanup;
    }
    printf("Connected to receiver successfully.\n\n");
    printf("Filename       : %s\nFile Size      : %" PRIu64 " bytes\n", filename, size);
    printf("Buffer Size    : %d bytes\nProtocol       : TCP\n", SIZE);

    /* Header: type (1 byte), zero-padded filename (32 bytes),
       unsigned file size (8 bytes, most significant byte first). */
    header[0] = (unsigned char)choice;
    for (int i = 0; filename[i] != '\0' && i < NAME_SIZE - 1; i++)
        header[1 + i] = (unsigned char)filename[i];
    for (int i = 0; i < 8; i++)
        header[1 + NAME_SIZE + i] = (unsigned char)(size >> (56 - 8*i));
    printf("\nSending file information...\n");
    if (!send_all(sock, header, sizeof(header))) {
        perror("Sending header failed"); goto cleanup;
    }
    printf("Transfer started...\n");
    /* Read exactly the advertised file size. */
    while (total < size) {
        size_t want = size - total < SIZE ? (size_t)(size - total) : SIZE;
        size_t count = fread(buffer, 1, want, fp);
        if (count != want) {
            fprintf(stderr, "File read failed or source file became shorter.\n");
            goto cleanup;
        }
        if (!send_all(sock, buffer, count)) {
            perror("Sending file failed"); goto cleanup;
        }
        hash = checksum(hash, buffer, count);
        total += count;
        chunks++;
        if (chunks <= 3 || chunks % 100 == 0 || total == size)
            printf("Chunk %" PRIu64 " : %zu bytes sent (%.2f%%)\n",
                   chunks, count, 100.0 * (double)total / (double)size);
    }
    if (fgetc(fp) != EOF || ferror(fp)) {
        fprintf(stderr, "Source file changed or could not be read completely.\n");
        goto cleanup;
    }
    if (fclose(fp) != 0) { fp = NULL; perror("Closing source file"); goto cleanup; }
    fp = NULL;
    /* Send a four-byte checksum, then signal end of the byte stream. */
    wire_hash = htonl(hash);
    if (!send_all(sock, &wire_hash, sizeof(wire_hash)) || shutdown(sock, SHUT_WR) < 0) {
        perror("Sending final checksum or shutdown failed"); goto cleanup;
    }
    printf("\n========== TRANSFER SUMMARY ==========\n");
    printf("Original File Size : %" PRIu64 " bytes\nTotal Bytes Sent   : %" PRIu64 " bytes\n", size, total);
    printf("Total Chunks       : %" PRIu64 "\nTransfer Progress  : 100%%\n", chunks);
    printf("Checksum (FNV-1a)  : %08" PRIx32 "\n", hash);
    printf("\nWaiting for receiver confirmation...\n");
    do { n = recv(sock, &ack, 1, 0); } while (n < 0 && errno == EINTR);
    if (n != 1 || ack != 1) {
        fprintf(stderr, "Receiver Confirmation: FAILED or missing\n"); goto cleanup;
    }
    printf("Receiver Confirmation: SUCCESS\nFile transferred successfully.\n");
    result = 0;
cleanup:
    if (fp) fclose(fp);
    if (sock >= 0) close(sock);
    return result;
}
