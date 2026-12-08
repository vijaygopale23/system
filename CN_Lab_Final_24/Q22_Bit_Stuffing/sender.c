#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int send_all(int sockfd, char *cursor, int bytes_remaining)
{
    int bytes_sent;
    while (bytes_remaining)
    {
        bytes_sent = send(sockfd, cursor, bytes_remaining, 0);
        if (bytes_sent <= 0)
            return 0;
        cursor += bytes_sent;
        bytes_remaining -= bytes_sent;
    }
    return 1;
}

int main(void)
{
    char data[201], buffer[260] = "01111110", flag[] = "01111110";
    int frame_length = 8, consecutive_ones = 0, inserted_bits = 0;
    printf("Enter binary data: ");
    if (scanf("%200s", data) != 1)
        return 1;
    for (int i = 0; data[i]; i++)
    {
        if (data[i] != '0' && data[i] != '1')
            return 1;
        buffer[frame_length++] = data[i];
        consecutive_ones = data[i] == '1' ? consecutive_ones + 1 : 0;
        if (consecutive_ones == 5)
        {
            buffer[frame_length++] = '0';
            consecutive_ones = 0;
            inserted_bits++;
        }
    }

    printf("Original Data: %s\nStuffed Data: %.*s\nInserted Bits: %d\n", data, frame_length - 8, buffer + 8,
        inserted_bits);
    for (int i = 0; i < 8; i++)
    {
        buffer[frame_length++] = flag[i];
    }
    buffer[frame_length] = 0;

    printf("Final Frame: %s\n", buffer);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9322);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (sockfd < 0 || connect(sockfd, (struct sockaddr *) &address, sizeof(address)) < 0)
    {
        perror("connect");
        return 1;
    }
    if (!send_all(sockfd, buffer, frame_length))
        return 1;

    close(sockfd);
    return 0;
}
