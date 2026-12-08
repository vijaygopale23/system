#ifndef DSSS_COMMON_H
#define DSSS_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8888
#define MAX_PACKETS 100
#define END -1

// 11-chip Barker sequence
#define PN_CODE "10110111000"

#define CHIP_SIZE 11

typedef struct
{
    int seqNo;
    char data[CHIP_SIZE + 1];
} Packet;

#endif
