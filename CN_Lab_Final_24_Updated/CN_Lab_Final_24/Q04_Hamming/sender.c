#include <stdio.h>
int length(const char *s){int n=0;while(s[n])n++;return n;}
int binary(const char *s){for(int i=0;s[i];i++)if(s[i]!='0'&&s[i]!='1')return 0;return 1;}
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    char data[17], packet[23] = {0}, *h = packet+1;
    int m, r=0, n, j=0, pos;

    printf("===== HAMMING SENDER =====\n");
    printf("Enter data bits (7/8/16): ");
    if (scanf("%16s", data)!=1) return 1;
    m = length(data);
    if ((m!=7 && m!=8 && m!=16) || !binary(data))
        return 1;
    printf("Choose parity (e/o): ");
    if (scanf(" %c", &packet[0])!=1 ||
        (packet[0]!='e' && packet[0]!='o')) return 1;

    while ((1<<r) < m+r+1) r++;
    n = m+r;
    printf("Original data: %s\nParity bits: %d\nCode length: %d\n", data,r,n);

    for (int i=n; i>=1; i--)
        h[n-i] = (i & (i-1)) ? data[j++] : '0';
    printf("Parity type: %s\n",packet[0]=='e'?"Even":"Odd");
    printf("Position:");for(int i=n;i;i--)printf(" %3d",i);
    printf("\nData:    ");for(int i=n;i;i--)if(i&(i-1))printf(" %3c",h[n-i]);else printf("  P%-2d",i);puts("");

    printf("\n--- PARITY CALCULATION ---\n");
    for (int p=1; p<=n; p*=2) {
        int v = (packet[0]=='o');
        printf("P%d checks:", p);
        for (int i=1; i<=n; i++)
            if (i & p) {
                printf(" %d", i);
                v ^= h[n-i]-'0';
            }
        h[n-p] = '0'+v;
        printf("\nP%d = %d\n", p,v);
    }
    printf("Generated codeword: %s\n", h);
    char yn;printf("Manipulate bit? (y/n): ");if(scanf(" %c",&yn)!=1)return 1;pos=0;
    if(yn=='y'){printf("Bit position from right: ");
    if (scanf("%d", &pos)!=1 || pos<0 || pos>n) return 1;
    }
    if (pos) {printf("Bit %d: %c -> %c\n",pos,h[n-pos],h[n-pos]^1);h[n-pos] ^= 1;}
    printf("Transmitted codeword: %s\n", h);

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9102);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (s<0 || sendto(s,packet,n+1,0,
        (struct sockaddr *)&addr,sizeof(addr)) != n+1) {
        perror("socket/sendto"); return 1;
    }
    printf("UDP datagram sent\n");
    close(s);
    return 0;
}
