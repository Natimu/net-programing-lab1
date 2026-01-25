#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 1818
#define GROUP "239.0.0.1"

int main(){
    int sd;
    char buffer[100];
    struct sockaddr_in local;
    struct ip_mreq mreq;

    sd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sd <0) {perror("socket creation error"); return 1;}

    int reuse = 1;
    setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    #ifdef SO_REUSEPORT
        setsockopt(sd, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse));

    #endif

    memset(&local,0 ,sizeof(local));

    local.sin_family =AF_INET;
    local.sin_port = htons(PORT);
    local.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sd, (struct sockaddr*)&local, sizeof(local)) < 0 ){
        perror("binding issue");
        return 1;
    }

    mreq.imr_multiaddr.s_addr = inet_addr(GROUP);
    mreq.imr_interface.s_addr = htonl(INADDR_ANY);

    if (setsockopt(sd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0){
        perror("setsockopt(IP_ADD_MEMBERSHIP)");
        return 1;
    }

    while(1) {
        int n = recvfrom(sd, buffer, sizeof(buffer) -1 , 0 , NULL, 0);
        if (n < 0 ) {perror("recvfrom error"); break;}
        buffer[n] = '\0';
        puts(buffer);
    }
    close(sd);
    return 0;

}

void format_message(const char *buffer)