#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define MAX_DATA 8
#define MAX_KEY 32
#define MAX_CODE (MAX_DATA + MAX_KEY - 1)

#define PORT 9102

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

/* Parity positions are 1, 2, 4, 8. Position 1 is the rightmost bit. */
int isParity(int p)
{
    return p > 0 && (p & (p-1)) == 0;
}

void toCodeword(const int code[], int n, char s[])
{
    for (int p = n; p >= 1; p--) s[n-p] = (char)('0' + code[p]);
    s[n] = '\0';
}

/* XOR all positions whose binary position contains bit p. */
int groupXor(const int code[], int n, int p)
{
    int x = 0;
    for (int i = 1; i <= n; i++) if (i & p) x ^= code[i];
    return x;
}

int main(void)
{
    char data[MAX_DATA+1], word[13];
    int code[13] = {0};
    unsigned char packet[14];
    printf("============= HAMMING CODE SENDER =============\n\n");
    int m = readBits(data, sizeof(data), 0);
    if (m < 0) return 1;
    int odd = readChoice("Choose parity (e/o): ", 'e', 'o');
    if (odd < 0) return 1;
    printf("\nOriginal Data      : %s\nData Length (m)    : %d\nParity Type        : %s\n", data, m, odd ? "Odd" : "Even");
    printf("\n---------- PARITY BIT CALCULATION ----------\n\n");
    int r = 1, power = 2;
    while (power < m+r+1) {
        printf("r = %d : 2^%d = %d < %d\n", r, r, power, m+r+1);
        r++;
        power *= 2;
    }
    printf("r = %d : 2^%d = %d >= %d\n", r, r, power, m+r+1);
    int n = m+r, j = 0;
    printf("\nRequired Parity Bits (r) : %d\nTotal Code Length (n)   : %d\nParity Positions : 1, 2, 4, 8\n", r, n);
    for (int p = n; p >= 1; p--) if (!isParity(p)) code[p] = data[j++] - '0';
    printf("\n---------- DATA BIT PLACEMENT ----------\n\nPosition : ");
    for (int p = n; p >= 1; p--) printf("%-4d", p);
    printf("\nData     : ");
    for (int p = n; p >= 1; p--) {
        if (isParity(p)) printf("P%-3d", p);
        else printf("%-4d", code[p]);
    }
    printf("\n\n---------- PARITY CALCULATION ----------\n");
    for (int p = 1; p <= n; p *= 2) {
        printf("\nP%d checks: ", p);
        int first = 1;
        for (int i = 1; i <= n; i++) if (i & p) {
            printf("%s%d", first ? "" : ", ", i);
            first = 0;
        }
        code[p] = groupXor(code, n, p) ^ odd;
        printf("\nP%d = %d\n", p, code[p]);
    }
    toCodeword(code, n, word);
    printf("\nGenerated Hamming Code : %s\nCodeword Length        : %d bits\n\n", word, n);
    int flip = readChoice("Manipulate bit? (y/n): ", 'n', 'y');
    if (flip < 0) return 1;
    if (flip) {
        int p = readPosition(n, "right");
        if (p < 0) return 1;
        printf("\n---------- ERROR MANIPULATION ----------\n");
        printf("Selected Position : %d\nOriginal Bit      : %d\nBefore Manipulation : %s\n", p, code[p], word);
        code[p] ^= 1;
        toCodeword(code, n, word);
        printf("Modified Bit      : %d\nAfter Manipulation  : %s\n", code[p], word);
    } else printf("Bit Manipulation       : No\n");
    printf("Transmitted Codeword   : %s\n", word);
    /* Wire format: parity byte (0 even, 1 odd), length byte, codeword bits. */
    packet[0] = (unsigned char)odd;
    packet[1] = (unsigned char)n;
    for (int i = 0; i < n; i++) packet[2+i] = word[i];
    return sendPacket(packet, n+2) ? 0 : 1;
}
