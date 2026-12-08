#ifndef FHSS_COMMON_H
#define FHSS_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>

#define PORT 9999
#define MAX_DATA 100
#define MAX_PACKETS 100
#define K 3
#define NUM_FREQUENCIES 8
#define END -1

int freqBands[NUM_FREQUENCIES] = {
    200, 300, 400, 500,
    600, 700, 800, 900
};

typedef struct
{
    int seqNo;
    char hopCode[4];
    int frequency;
    char data;
} Packet;

#endif
