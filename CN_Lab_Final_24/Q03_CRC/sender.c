#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int is_binary(const char *bits)
{
    return strspn(bits, "01") == strlen(bits);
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
    } packet = { 0 };
    char data[17], remainder[32];
    int data_length, key_length, error_position;
    printf("===== CRC SENDER =====\nEnter data bits (7/8/16): ");
    if (scanf("%16s", data) != 1)
        return 1;
    printf("Enter generator key: ");
    if (scanf("%16s", packet.key) != 1)
        return 1;
    data_length = strlen(data);
    key_length = strlen(packet.key);
    if ((data_length != 7 && data_length != 8 && data_length != 16) || key_length < 2 ||
        !is_binary(data) || !is_binary(packet.key) || packet.key[0] != '1' ||
        packet.key[key_length - 1] != '1')
        return 1;
    strcpy(remainder, data);
    memset(remainder + data_length, '0', key_length - 1);
    remainder[data_length + key_length - 1] = '\0';

    printf("Original data: %s\nGenerator key: %s\nExtended data: %s\n", data, packet.key, remainder);
    printf("\n--- MODULO-2 DIVISION ---\n");
    crc_division(remainder, packet.key, 1);
    strcpy(packet.frame, data);
    strcpy(packet.frame + data_length, remainder + data_length);
    printf("CRC remainder: %s\nCodeword: %s\nCodeword length: %d bits\n", remainder + data_length,
        packet.frame, data_length + key_length - 1);
    char manipulate;
    printf("Manipulate bit? (y/n): ");
    if (scanf(" %c", &manipulate) != 1)
        return 1;
    error_position = 0;
    if (manipulate == 'y')
    {
        printf("Bit position from left: ");
        if (scanf("%d", &error_position) != 1 || error_position < 0 ||
            error_position > data_length + key_length - 1)
            return 1;
    }
    if (error_position > 0)
    {
        printf("Bit %d: %c -> %c\n", error_position, packet.frame[error_position - 1],
            packet.frame[error_position - 1] ^ 1);
        packet.frame[error_position - 1] ^= 1;
    }

    printf("Transmitted codeword: %s\n", packet.frame);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9101);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 ||
        sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("UDP send");
        return 1;
    }
    printf("UDP datagram sent\n");

    close(sockfd);
    return 0;
}
