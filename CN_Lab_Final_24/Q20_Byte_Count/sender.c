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
    char data[201], buffer[402];
    int frame_length = 0, i = 0;
    printf("Enter sentence: ");
    if (!fgets(data, sizeof(data), stdin))
        return 1;
    while (data[i] && data[i] != '\n')
    {
        while (data[i] == ' ')
        {
            i++;
        }
        int start = i;
        while (data[i] && data[i] != ' ' && data[i] != '\n')
        {
            i++;
        }
        if (i == start)
            break;
        int count = i - start + 1;
        buffer[frame_length++] = count;
        printf("Frame: %.*s, Byte Count: %d\n", count - 1, data + start, count);
        for (int j = start; j < i; j++)
        {
            buffer[frame_length++] = data[j];
        }
    }

    printf("Final Frame: ");
    for (int j = 0; j < frame_length;)
    {
        int count = (unsigned char) buffer[j++];
        printf("%d%.*s", count, count - 1, buffer + j);
        j += count - 1;
    }
    puts("");

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9320);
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
