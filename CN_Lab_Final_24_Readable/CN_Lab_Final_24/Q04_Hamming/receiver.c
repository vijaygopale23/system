#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int is_binary(const char *bits)
{
    return strspn(bits, "01") == strlen(bits);
}

int check_parity(char codeword[], int code_length, int odd_parity)
{
    int error = 0;
    for (int parity_position = 1; parity_position <= code_length; parity_position *= 2)
    {
        int parity_value = odd_parity;
        for (int i = 1; i <= code_length; i++)
        {
            if (i & parity_position)
            {
                parity_value ^= codeword[code_length - i] - '0';
            }
        }
        printf("P%d check = %d (%s)\n", parity_position, parity_value, parity_value ? "Failed" : "Passed");
        if (parity_value)
        {
            error += parity_position;
        }
    }
    printf("Syndrome: ");
    for (int parity_position = 1 << (code_length >= 16 ? 4 : 3); parity_position; parity_position >>= 1)
    {
        printf("%d", !!(error & parity_position));
    }
    printf("\nError position: %d\n", error);
    return error;
}

int main(void)
{
    char packet[23] = { 0 }, *codeword = packet + 1, data[17];
    int code_length, error, data_index = 0;

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9102);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("socket/bind");
        return 1;
    }
    printf("===== HAMMING RECEIVER =====\nWaiting for sender...\n");
    code_length = recvfrom(sockfd, packet, sizeof(packet) - 1, 0, NULL, NULL) - 1;

    close(sockfd);
    if ((code_length != 11 && code_length != 12 && code_length != 21) || (packet[0] != 'e' &&
        packet[0] != 'o') || !is_binary(codeword))
        return 1;
    printf("Received codeword: %s\nParity: %s\n", codeword, packet[0] == 'e' ? "Even" : "Odd");
    printf("\n--- PARITY VERIFICATION ---\n");
    error = check_parity(codeword, code_length, packet[0] == 'o');
    if (error > code_length)
    {
        printf("DATA REJECTED\n");
        return 1;
    }
    if (error)
    {
        printf("ERROR DETECTED\n");
        printf("Bit %d: %c -> %c\n", error, codeword[code_length - error], codeword[code_length - error] ^ 1);
        codeword[code_length - error] ^= 1;
        printf("Corrected codeword: %s\n", codeword);
        printf("\nRechecking parity...\n");
        check_parity(codeword, code_length, packet[0] == 'o');
        printf("ERROR CORRECTED\n");
    }
    else
    {
        printf("NO ERROR\n");
    }
    for (int i = code_length; i >= 1; i--)
    {
        if (i & (i - 1))
        {
            data[data_index++] = codeword[code_length - i];
        }
    }
    data[data_index] = '\0';

    printf("Recovered data: %s\n", data);
    for (int i = 0; i < data_index; i += 8)
    {
        int parity_value = 0;
        for (int k = i; k < data_index && k < i + 8; k++)
        {
            parity_value = parity_value * 2 + data[k] - '0';
        }
        printf("Decimal: %d, ASCII: ", parity_value);
        if (parity_value >= 32 && parity_value <= 126)
        {
            printf("%c\n", parity_value);
        }
        else
        {
            puts(parity_value > 127 ? "Outside standard ASCII range" : "Non-printable ASCII");
        }
    }
    puts("DATA ACCEPTED (single-error model)");
    return 0;
}
