#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define MAX_DATA 8
#define MAX_KEY 32
#define MAX_CODE (MAX_DATA + MAX_KEY - 1)

#define PORT 9101

/* Receive one UDP datagram. Bind only to localhost for the lab. */
int receivePacket(unsigned char packet[], int capacity)
{
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return -1; }
    struct sockaddr_in local = {0};
    local.sin_family = AF_INET;
    local.sin_port = htons(PORT);
    local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(sock, (struct sockaddr *)&local, sizeof(local)) < 0) {
        perror("bind"); close(sock); return -1;
    }
    printf("Waiting for sender on UDP port %d...\n\n", PORT);
    fflush(stdout);
    ssize_t n = recvfrom(sock, packet, capacity, 0, NULL, NULL);
    if (n < 0) perror("recvfrom");
    close(sock);
    return (int)n;
}

/* ASCII is a 7-bit character set, even when stored in 8 bits. */
void printASCII(const char data[], int n)
{
    int value = 0;
    for (int i = 0; i < n; i++) value = value * 2 + (data[i] - '0');
    if (value >= 32 && value <= 126) printf("ASCII Character    : %c\n", value);
    else if (value <= 127) printf("ASCII Character    : Non-printable ASCII\n");
    else printf("ASCII Character    : Outside standard ASCII range\n");
    printf("Decimal Value      : %d\n", value);
}

/* Modulo-2 division: XOR only when the leading bit is 1. */
void divide(char work[], int length, const char key[], int k)
{
    printf("\n---------- MODULO-2 DIVISION ----------\n");
    for (int i = 0; i <= length - k; i++) {
        if (work[i] == '1') {
            printf("\nXOR at Position %d (zero-based):\n", i);
            printf("Before XOR : %s\n", work);
            for (int j = 0; j < k; j++)
                work[i+j] = (work[i+j] == key[j]) ? '0' : '1';
            printf("After XOR  : %s\n", work);
        }
    }
    printf("\n---------------------------------------\n");
}

int main(void)
{
    unsigned char packet[256];
    char key[MAX_KEY+1], code[MAX_CODE+1], work[MAX_CODE+1], data[MAX_DATA+1];
    printf("=============== CRC RECEIVER ===============\n\n");
    int size = receivePacket(packet, sizeof(packet));
    if (size < 0) return 1;
    if (size < 2) { printf("ERROR: Invalid datagram.\n"); return 1; }
    int m = packet[0], k = packet[1], n = m+k-1;
    if ((m != 7 && m != 8) || k < 2 || k > MAX_KEY || size != 2+k+n) {
        printf("ERROR: Invalid datagram lengths.\n"); return 1;
    }
    for (int i = 2; i < size; i++) {
        if (packet[i] != '0' && packet[i] != '1') {
            printf("ERROR: Invalid binary data.\n"); return 1;
        }
    }
    for (int i = 0; i < k; i++) key[i] = (char)packet[2+i];
    key[k] = '\0';
    if (key[0] != '1' || key[k-1] != '1') {
        printf("ERROR: Invalid generator.\n"); return 1;
    }
    for (int i = 0; i < n; i++) code[i] = work[i] = (char)packet[2+k+i];
    code[n] = work[n] = '\0';
    printf("Received Codeword : %s\nGenerator Key     : %s\nCodeword Length   : %d bits\n", code, key, n);
    divide(work, n, key, k);
    printf("Received Remainder : %s\n", work+m);
    int error = 0;
    for (int i = m; i < n; i++) if (work[i] == '1') error = 1;
    if (error) {
        printf("\nResult             : ERROR DETECTED\nStatus             : DATA REJECTED\n");
        printf("CRC cannot locate or correct the erroneous bit in this implementation.\n");
    } else {
        for (int i = 0; i < m; i++) data[i] = code[i];
        data[m] = '\0';
        printf("\nResult             : NO ERROR DETECTED\nStatus             : DATA ACCEPTED\nRecovered Data     : %s\n", data);
        printASCII(data, m);
    }
    return 0;
}
