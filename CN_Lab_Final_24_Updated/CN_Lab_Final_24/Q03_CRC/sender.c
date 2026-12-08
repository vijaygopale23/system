#include <stdio.h>
int length(const char *s){int n=0;while(s[n])n++;return n;}
int binary(const char *s){for(int i=0;s[i];i++)if(s[i]!='0'&&s[i]!='1')return 0;return 1;}
void copy(char *a,const char *b){int i=0;while((a[i]=b[i])!=0)i++;}
#include <unistd.h>
#include <arpa/inet.h>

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
    struct { char frame[32], key[17]; } p = {0};
    char data[17], temp[32];
    int n, k, pos;
    printf("===== CRC SENDER =====\nEnter data bits (7/8/16): ");
    if (scanf("%16s", data) != 1) return 1;
    printf("Enter generator key: ");
    if (scanf("%16s", p.key) != 1) return 1;
    n = length(data); k = length(p.key);
    if ((n!=7 && n!=8 && n!=16) || k<2 ||
        !binary(data) || !binary(p.key) ||
        p.key[0]!='1' || p.key[k-1]!='1') return 1;

    copy(temp, data);
    for(int i=0;i<k-1;i++)temp[n+i]='0';
    temp[n+k-1] = '\0';
    printf("Original data: %s\nGenerator key: %s\nExtended data: %s\n", data,p.key,temp);
    printf("\n--- MODULO-2 DIVISION ---\n");
    divide(temp, p.key, 1);
    copy(p.frame, data);
    copy(p.frame+n, temp+n);
    printf("CRC remainder: %s\nCodeword: %s\nCodeword length: %d bits\n",temp+n,p.frame,n+k-1);
    char yn; printf("Manipulate bit? (y/n): ");
    if(scanf(" %c",&yn)!=1)return 1;pos=0;
    if(yn=='y'){printf("Bit position from left: ");
    if (scanf("%d", &pos)!=1 || pos<0 || pos>n+k-1) return 1;
    }
    if (pos > 0) {printf("Bit %d: %c -> %c\n",pos,p.frame[pos-1],p.frame[pos-1]^1);p.frame[pos-1]^=1;}
    printf("Transmitted codeword: %s\n", p.frame);

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9101);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (s<0 || sendto(s, &p, sizeof(p), 0,
        (struct sockaddr *)&addr, sizeof(addr))<0) {
        perror("UDP send"); return 1;
    }
    printf("UDP datagram sent\n");
    close(s);
    return 0;
}
