#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define MAX_DATA 8
#define MAX_KEY 32
#define MAX_CODE (MAX_DATA + MAX_KEY - 1)

#define PORT 9101

/* Read one complete token without strlen(), strcpy() or scanf().
   Return its length, -1 for EOF, -2 if it exceeds the buffer. */
int readToken(char s[], int capacity)
{
    int c, n = 0, tooLong = 0;
    do {
        c = getchar();
        if (c == EOF) return -1;
    } while (c == ' ' || c == '\n' || c == '\t' || c == '\r');
    while (c != EOF && c != ' ' && c != '\n' && c != '\t' && c != '\r') {
        if (n < capacity - 1) s[n++] = (char)c;
        else tooLong = 1;
        c = getchar();
    }
    s[n] = '\0';
    return tooLong ? -2 : n;
}

int readBits(char s[], int capacity, int generator)
{
    int n, valid;
    while (1) {
        printf("%s", generator ? "Enter generator key: " : "Enter data bits (7 or 8 bits): ");
        fflush(stdout);
        n = readToken(s, capacity);
        if (n == -1) return -1;
        if (n == -2) { printf("ERROR: Input too long.\n"); continue; }
        valid = 1;
        for (int i = 0; i < n; i++)
            if (s[i] != '0' && s[i] != '1') valid = 0;
        if (!valid) { printf("ERROR: Data must contain only 0 and 1.\n"); continue; }
        if (!generator && n != 7 && n != 8) {
            printf("ERROR: Enter exactly 7 or 8 data bits.\n"); continue;
        }
        if (generator && (n < 2 || s[0] != '1' || s[n-1] != '1')) {
            printf("ERROR: Generator must have 2-32 bits, starting and ending with 1.\n"); continue;
        }
        return n;
    }
}

int readChoice(const char *prompt, char a, char b)
{
    char s[16];
    int n;
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        n = readToken(s, sizeof(s));
        if (n == -1) return -1;
        if (n == 1) {
            if (s[0] >= 'A' && s[0] <= 'Z') s[0] += 'a' - 'A';
            if (s[0] == a) return 0;
            if (s[0] == b) return 1;
        }
        printf("ERROR: Enter %c or %c.\n", a, b);
    }
}

int readPosition(int max, const char *direction)
{
    char s[16];
    int n, value, valid;
    while (1) {
        printf("Enter bit position to flip (from %s): ", direction);
        fflush(stdout);
        n = readToken(s, sizeof(s));
        if (n == -1) return -1;
        value = 0;
        valid = n > 0;
        for (int i = 0; i < n && valid; i++) {
            if (s[i] < '0' || s[i] > '9') valid = 0;
            else {
                value = value * 10 + s[i] - '0';
                if (value > max) valid = 0;
            }
        }
        if (valid && value >= 1 && value <= max) return value;
        printf("ERROR: Bit position must be between 1 and %d.\n", max);
    }
}

/* Send a single UDP datagram to the receiver on this computer. */
int sendPacket(const unsigned char packet[], int length)
{
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return 0; }
    struct sockaddr_in receiver = {0};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(PORT);
    receiver.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    ssize_t sent = sendto(sock, packet, length, 0,
                          (struct sockaddr *)&receiver, sizeof(receiver));
    if (sent != length) { perror("sendto"); close(sock); return 0; }
    close(sock);
    printf("\nData sent successfully to receiver (UDP datagram sent).\n");
    return 1;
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
    char data[MAX_DATA+1], key[MAX_KEY+1];
    char work[MAX_CODE+1], code[MAX_CODE+1], remainder[MAX_KEY];
    unsigned char packet[2+MAX_KEY+MAX_CODE];
    printf("=============== CRC SENDER ===============\n\n");
    int m = readBits(data, sizeof(data), 0);
    if (m < 0) return 1;
    int k = readBits(key, sizeof(key), 1);
    if (k < 0) return 1;
    int degree = k-1, n = m+degree;
    printf("\nOriginal Data        : %s\nData Length          : %d bits\n", data, m);
    printf("Generator Key        : %s\nGenerator Length     : %d bits\nGenerator Degree     : %d\n", key, k, degree);
    for (int i = 0; i < m; i++) work[i] = data[i];
    for (int i = m; i < n; i++) work[i] = '0';
    work[n] = '\0';
    printf("\nAppending %d zeros...\nExtended Data        : %s\n", degree, work);
    divide(work, n, key, k);
    for (int i = 0; i < degree; i++) remainder[i] = work[m+i];
    remainder[degree] = '\0';
    for (int i = 0; i < m; i++) code[i] = data[i];
    for (int i = 0; i < degree; i++) code[m+i] = remainder[i];
    code[n] = '\0';
    printf("\nCRC Remainder        : %s\nOriginal Data        : %s\nGenerated Codeword   : %s\nCodeword Length      : %d bits\n\n", remainder, data, code, n);
    int flip = readChoice("Manipulate bit? (y/n): ", 'n', 'y');
    if (flip < 0) return 1;
    if (flip) {
        int p = readPosition(n, "left");
        if (p < 0) return 1;
        printf("\n---------- ERROR MANIPULATION ----------\n");
        printf("Selected Bit Position : %d\nOriginal Bit          : %c\nCodeword Before Error : %s\n", p, code[p-1], code);
        code[p-1] = code[p-1] == '0' ? '1' : '0';
        printf("Modified Bit          : %c\nCodeword After Error  : %s\n", code[p-1], code);
    } else printf("Bit Manipulation     : No\n");
    printf("Transmitted Codeword : %s\n", code);
    /* Wire format: data length byte, key length byte, key bits, codeword bits. */
    packet[0] = (unsigned char)m;
    packet[1] = (unsigned char)k;
    for (int i = 0; i < k; i++) packet[2+i] = key[i];
    for (int i = 0; i < n; i++) packet[2+k+i] = code[i];
    return sendPacket(packet, 2+k+n) ? 0 : 1;
}
