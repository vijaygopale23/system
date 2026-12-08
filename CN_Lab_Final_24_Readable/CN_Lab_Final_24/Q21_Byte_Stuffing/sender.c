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
    char data[201], buffer[403];
    int frame_length = 0;
    printf("Enter data: ");
    if (!fgets(data, sizeof(data), stdin))
        return 1;
    buffer[frame_length++] = 'F';
    for (int i = 0; data[i] && data[i] != '\n'; i++)
    {
        if (data[i] == 'F' || data[i] == 'E')
        {
            buffer[frame_length++] = 'E';
        }
        buffer[frame_length++] = data[i];
    }
    buffer[frame_length++] = 'F';
    buffer[frame_length] = 0;
    printf("Flag: F, Escape: E\nStuffed Data: %.*s\nFinal Frame: %s\n", frame_length - 2, buffer + 1, buffer);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in address = { 0 };
    address.sin_family = AF_INET;
    address.sin_port = htons(9321);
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
