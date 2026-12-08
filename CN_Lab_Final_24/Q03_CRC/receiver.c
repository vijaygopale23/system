#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int is_binary(const char *bits)
{
    return strspn(bits, "01") == strlen(bits);
}

int is_zero(const char *bits)
{
    return strchr(bits, '1') == NULL;
}

void crc_division(char bits[], char key[], int show_steps)
{
    int data_length = strlen(bits), key_length = strlen(key);
    for (int i = 0; i <= data_length - key_length; i++)
    {
        if (bits[i] == '1')
        {
            if (show_steps)
            {
                printf("XOR at %d: %s -> ", i, bits);
            }
            for (int j = 0; j < key_length; j++)
            {
                bits[i + j] = '0' + (bits[i + j] != key[j]);
            }
            if (show_steps)
            {
                puts(bits);
            }
        }
    }
}

int main(void)
{
    struct CRC_Packet
    {
        char frame[32];
        char key[17];
    } packet;
    char remainder[32];
    int data_length, key_length, matching_corrections = 0, error_position = 0;

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9101);
    address.sin_addr.s_addr = INADDR_ANY;
    if (sockfd < 0 || bind(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("UDP bind");
        return 1;
    }
    printf("===== CRC RECEIVER =====\nWaiting on UDP port 9101...\n");
    if (recvfrom(sockfd, &packet, sizeof(packet), 0, NULL, NULL) != sizeof(packet))
    {
        close(sockfd);
        return 1;
    }

    close(sockfd);
    packet.frame[31] = packet.key[16] = '\0';
    data_length = strlen(packet.frame);
    key_length = strlen(packet.key);
    if (key_length < 2 || data_length < key_length || !is_binary(packet.frame) || !is_binary(packet.key) ||
        packet.key[0] != '1' || packet.key[key_length - 1] != '1')
        return 1;
    printf("Received codeword: %s\nGenerator key: %s\n", packet.frame, packet.key);
    printf("\n--- MODULO-2 DIVISION ---\n");
    strcpy(remainder, packet.frame);
    crc_division(remainder, packet.key, 1);
    printf("Received remainder: %s\n", remainder + data_length - key_length + 1);
    if (is_zero(remainder))
    {
        printf("NO ERROR\n");
    }
    else
    {
        printf("ERROR DETECTED\n");
        for (int i = 0; i < data_length; i++)
        {
            strcpy(remainder, packet.frame);
            remainder[i] ^= 1;
            crc_division(remainder, packet.key, 0);
            if (is_zero(remainder))
            {
                matching_corrections++;
                error_position = i;
            }
        }
        if (matching_corrections != 1)
        {
            printf("DATA REJECTED: no unique correction\n");
            return 0;
        }
        packet.frame[error_position] ^= 1;
        printf("Corrected bit: %d\nCorrected codeword: %s\n", error_position + 1, packet.frame);
        strcpy(remainder, packet.frame);
        crc_division(remainder, packet.key, 0);
        printf("New remainder: %s\n", remainder + data_length - key_length + 1);
    }
    printf("DATA ACCEPTED\nOriginal data: %.*s\n", data_length - key_length + 1, packet.frame);
    if (data_length - key_length + 1 == 16)
    {
        printf("ASCII message: ");
        for (int i = 0; i < 16; i += 8)
        {
            int ascii_value = 0;
            for (int j = i; j < i + 8; j++)
            {
                ascii_value = ascii_value * 2 + packet.frame[j] - '0';
            }
            putchar(ascii_value >= 32 && ascii_value <= 126 ? ascii_value : '.');
        }
        puts("");
    }
    return 0;
}
