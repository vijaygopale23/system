#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define MAX_DATA 8
#define MAX_KEY 32
#define MAX_CODE (MAX_DATA + MAX_KEY - 1)

#define PORT 9102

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

/* Return syndrome; each check is 1 exactly when its parity rule fails. */
int verify(const int code[], int n, int odd)
{
    int syndrome = 0;
    for (int p = 1; p <= n; p *= 2) {
        int check = groupXor(code, n, p) ^ odd;
        printf("P%d Check = %d (%s)\n", p, check, check ? "Failed" : "Passed");
        syndrome += check*p;
    }
    return syndrome;
}

void printSyndrome(int s)
{
    for (int p = 8; p >= 1; p /= 2) printf("%d", (s & p) != 0);
}

int main(void)
{
    unsigned char packet[256];
    char received[13], corrected[13], data[MAX_DATA+1];
    int code[13] = {0};
    printf("============= HAMMING CODE RECEIVER =============\n\n");
    int size = receivePacket(packet, sizeof(packet));
    if (size < 0) return 1;
    if (size < 2) { printf("ERROR: Invalid datagram.\n"); return 1; }
    int odd = packet[0], n = packet[1];
    if (odd > 1 || (n != 11 && n != 12) || size != n+2) {
        printf("ERROR: Invalid datagram lengths or parity.\n"); return 1;
    }
    for (int i = 0; i < n; i++) {
        if (packet[2+i] != '0' && packet[2+i] != '1') {
            printf("ERROR: Invalid binary data.\n"); return 1;
        }
        received[i] = (char)packet[2+i];
        code[n-i] = received[i] - '0';
    }
    received[n] = '\0';
    printf("Received Codeword : %s\nParity Type       : %s\nCodeword Length   : %d bits\n", received, odd ? "Odd" : "Even", n);
    printf("\n---------- PARITY VERIFICATION ----------\n\n");
    int syndrome = verify(code, n, odd);
    printf("\n---------- SYNDROME CALCULATION ----------\n\nSyndrome (P8 P4 P2 P1) : ");
    printSyndrome(syndrome);
    printf("\nError Position = (%d x 8) + (%d x 4) + (%d x 2) + (%d x 1)\n", !!(syndrome&8), !!(syndrome&4), !!(syndrome&2), !!(syndrome&1));
    printf("Error Position = %d\n", syndrome);
    if (syndrome > n) {
        printf("\nResult : ERROR DETECTED - syndrome outside codeword.\nStatus : DATA REJECTED\n");
        return 0;
    }
    if (syndrome) {
        printf("\nResult : SINGLE-BIT ERROR DETECTED (assuming at most one error)\n");
        printf("\n---------- ERROR CORRECTION ----------\n");
        printf("Incorrect Bit Position : %d\nReceived Bit           : %d\n", syndrome, code[syndrome]);
        code[syndrome] ^= 1;
        printf("Corrected Bit          : %d\n", code[syndrome]);
    }
    toCodeword(code, n, corrected);
    printf("\nReceived Codeword  : %s\nCorrected Codeword : %s\n", received, corrected);
    if (syndrome) {
        printf("\nRechecking parity...\n");
        int newSyndrome = verify(code, n, odd);
        printf("New Syndrome = ");
        printSyndrome(newSyndrome);
        printf("\n");
        if (newSyndrome) { printf("Result : DATA REJECTED\n"); return 0; }
        printf("\nResult             : ERROR CORRECTED\n");
    } else printf("\nResult             : NO ERROR DETECTED\n");
    int j = 0;
    for (int p = n; p >= 1; p--) if (!isParity(p)) data[j++] = (char)('0'+code[p]);
    data[j] = '\0';
    printf("Recovered Data     : %s\n", data);
    printASCII(data, j);
    printf("\nData accepted successfully (single-error model).\n");
    return 0;
}
