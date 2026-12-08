#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int is_binary(const char *bits)
{
    return strspn(bits, "01") == strlen(bits);
}

int main(void)
{
    char data[17], packet[23] = { 0 }, *codeword = packet + 1;
    int data_bits, parity_bits = 0, code_length, data_index = 0, error_position;
    printf("===== HAMMING SENDER =====\n");
    printf("Enter data bits (7/8/16): ");
    if (scanf("%16s", data) != 1)
        return 1;
    data_bits = strlen(data);
    if ((data_bits != 7 && data_bits != 8 && data_bits != 16) || !is_binary(data))
        return 1;
    printf("Choose parity (e/o): ");
    if (scanf(" %c", &packet[0]) != 1 || (packet[0] != 'e' && packet[0] != 'o'))
        return 1;
    while ((1 << parity_bits) < data_bits + parity_bits + 1)
    {
        parity_bits++;
    }
    code_length = data_bits + parity_bits;

    printf("Original data: %s\nParity bits: %d\nCode length: %d\n", data, parity_bits, code_length);
    for (int i = code_length; i >= 1; i--)
    {
        codeword[code_length - i] = (i & (i - 1)) ? data[data_index++] : '0';
    }
    printf("Parity type: %s\n", packet[0] == 'e' ? "Even" : "Odd");
    printf("Position:");
    for (int i = code_length; i; i--)
    {
        printf(" %3d", i);
    }
    printf("\nData:    ");
    for (int i = code_length; i; i--)
    {
        if (i & (i - 1))
        {
            printf(" %3c", codeword[code_length - i]);
        }
        else
        {
            printf("  P%-2d", i);
        }
    }
    puts("");
    printf("\n--- PARITY CALCULATION ---\n");
    for (int parity_position = 1; parity_position <= code_length; parity_position *= 2)
    {
        int parity_value = (packet[0] == 'o');
        printf("P%d checks:", parity_position);
        for (int i = 1; i <= code_length; i++)
        {
            if (i & parity_position)
            {
                printf(" %d", i);
                parity_value ^= codeword[code_length - i] - '0';
            }
        }
        codeword[code_length - parity_position] = '0' + parity_value;
        printf("\nP%d = %d\n", parity_position, parity_value);
    }

    printf("Generated codeword: %s\n", codeword);
    char manipulate;
    printf("Manipulate bit? (y/n): ");
    if (scanf(" %c", &manipulate) != 1)
        return 1;
    error_position = 0;
    if (manipulate == 'y')
    {
        printf("Bit position from right: ");
        if (scanf("%d", &error_position) != 1 || error_position < 0 || error_position > code_length)
            return 1;
    }
    if (error_position)
    {
        printf("Bit %d: %c -> %c\n", error_position, codeword[code_length - error_position],
            codeword[code_length - error_position] ^ 1);
        codeword[code_length - error_position] ^= 1;
    }

    printf("Transmitted codeword: %s\n", codeword);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9102);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 ||
        sendto(sockfd, packet, code_length + 1, 0, (struct sockaddr *) &address, sizeof(address)) != code_length + 1)
    {
        perror("socket/sendto");
        return 1;
    }
    printf("UDP datagram sent\n");

    close(sockfd);
    return 0;
}
