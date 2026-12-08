#include <stdio.h>
int length(const char *s){int n=0;while(s[n])n++;return n;}
int binary(const char *s){for(int i=0;s[i];i++)if(s[i]!='0'&&s[i]!='1')return 0;return 1;}
#include <unistd.h>
#include <arpa/inet.h>

int check(char h[], int n, int odd)
{
    int error=0;
    for (int p=1; p<=n; p*=2) {
        int v=odd;
        for (int i=1; i<=n; i++)
            if (i & p) v ^= h[n-i]-'0';
        printf("P%d check = %d (%s)\n", p,v,v?"Failed":"Passed");
        if (v) error += p;
    }
    printf("Syndrome: ");
    for (int p=1<<(n>=16?4:3); p; p>>=1)
        printf("%d", !!(error & p));
    printf("\nError position: %d\n", error);
    return error;
}

int main()
{
    char packet[23]={0}, *h=packet+1, data[17];
    int n, error, j=0;
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9102);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (s<0 || bind(s,(struct sockaddr *)&addr,sizeof(addr))<0) {
        perror("socket/bind"); return 1;
    }
    printf("===== HAMMING RECEIVER =====\nWaiting for sender...\n");
    n = recvfrom(s,packet,sizeof(packet)-1,0,NULL,NULL)-1;
    close(s);
    if ((n!=11 && n!=12 && n!=21) ||
        (packet[0]!='e' && packet[0]!='o') || !binary(h))
        return 1;

    printf("Received codeword: %s\nParity: %s\n", h,packet[0]=='e'?"Even":"Odd");
    printf("\n--- PARITY VERIFICATION ---\n");
    error = check(h,n,packet[0]=='o');

    if (error>n) { printf("DATA REJECTED\n"); return 1; }
    if (error) {
        printf("ERROR DETECTED\n");
        printf("Bit %d: %c -> %c\n",error,h[n-error],h[n-error]^1);
        h[n-error] ^= 1;
        printf("Corrected codeword: %s\n", h);
        printf("\nRechecking parity...\n");
        check(h,n,packet[0]=='o');
        printf("ERROR CORRECTED\n");
    } else printf("NO ERROR\n");

    for (int i=n; i>=1; i--)
        if (i & (i-1)) data[j++]=h[n-i];
    data[j]='\0';
    printf("Recovered data: %s\n", data);
    for(int i=0;i<j;i+=8){int v=0;for(int k=i;k<j&&k<i+8;k++)v=v*2+data[k]-'0';
        printf("Decimal: %d, ASCII: ",v);if(v>=32&&v<=126)printf("%c\n",v);else puts(v>127?"Outside standard ASCII range":"Non-printable ASCII");}
    puts("DATA ACCEPTED (single-error model)");
    return 0;
}
