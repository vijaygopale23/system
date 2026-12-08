#include <stdio.h>
int length(const char *s){int n=0;while(s[n])n++;return n;}
int binary(const char *s){for(int i=0;s[i];i++)if(s[i]!='0'&&s[i]!='1')return 0;return 1;}
void copy(char *a,const char *b){int i=0;while((a[i]=b[i])!=0)i++;}
#include <unistd.h>
#include <arpa/inet.h>

int zero(char *s){for(int i=0;s[i];i++)if(s[i]=='1')return 0;return 1;}
void divide(char s[], char key[], int show)
{
    int n = length(s), k = length(key);
    for (int i = 0; i <= n-k; i++)
        if (s[i] == '1') {
            if (show) printf("XOR at %d: %s -> ", i, s);
            for (int j = 0; j < k; j++)
                s[i+j] = '0' + (s[i+j] != key[j]);
            if (show) puts(s);
        }
}

int main()
{
    struct { char frame[32], key[17]; } p;
    char temp[32];
    int n, k, count=0, pos=0;
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9101);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (s<0 || bind(s, (struct sockaddr *)&addr, sizeof(addr))<0) {
        perror("UDP bind"); return 1;
    }
    printf("===== CRC RECEIVER =====\nWaiting on UDP port 9101...\n");
    if (recvfrom(s, &p, sizeof(p), 0, NULL, NULL)!=sizeof(p)) {
        close(s); return 1;
    }
    close(s);
    p.frame[31] = p.key[16] = '\0';
    n = length(p.frame); k = length(p.key);
    if (k<2 || n<k || !binary(p.frame) ||
        !binary(p.key) || p.key[0]!='1' || p.key[k-1]!='1') return 1;
    printf("Received codeword: %s\nGenerator key: %s\n", p.frame, p.key);
    printf("\n--- MODULO-2 DIVISION ---\n");
    copy(temp, p.frame);
    divide(temp, p.key, 1);
    printf("Received remainder: %s\n", temp+n-k+1);
    if (zero(temp)) printf("NO ERROR\n");
    else {
        printf("ERROR DETECTED\n");
        for (int i = 0; i < n; i++) {
            copy(temp, p.frame);
            temp[i] ^= 1;
            divide(temp, p.key, 0);
            if (zero(temp)) { count++; pos=i; }
        }
        if (count != 1) { printf("DATA REJECTED: no unique correction\n"); return 0; }
        p.frame[pos] ^= 1;
        printf("Corrected bit: %d\nCorrected codeword: %s\n", pos+1, p.frame);
        copy(temp,p.frame);divide(temp,p.key,0);printf("New remainder: %s\n",temp+n-k+1);
    }
    printf("DATA ACCEPTED\nOriginal data: %.*s\n", n-k+1, p.frame);
    if(n-k+1==16){printf("ASCII message: ");for(int i=0;i<16;i+=8){int v=0;for(int j=i;j<i+8;j++)v=v*2+p.frame[j]-'0';putchar(v>=32&&v<=126?v:'.');}puts("");}
    return 0;
}
