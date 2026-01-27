#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 1818
#define GROUP "239.0.0.1"
#define MAX_CHAR 20

typedef struct {
    char key[MAX_CHAR];
    char value[MAX_CHAR];
} key_value;
int parse_message( const char *message, key_value * pairs){
    int count = 0; 
    const char *p = message;

    while(*p){
        while (*p == ' ') p++;

        const char *key_start = p;
        while(*p && *p != ':') p++;
        if (*p != ':') break;

        int key_len = p - key_start;
        if (key_len >= MAX_CHAR) key_len = MAX_CHAR - 1;
        strncpy(pairs[count].key, key_start, key_len);
        pairs[count].key[key_len] = '\0';

        p++;

        if (*p == '"'){
            p++;
            const char *val_start = p;

            while(*p && *p != '"') p++;

            int val_len = p - val_start;
            if (val_len >= MAX_CHAR) val_len = MAX_CHAR -1;
            strncpy(pairs[count].value, val_start, val_len);
            pairs[count].value[val_len] = '\0';

            if (*p == '"') p++;

        }else {
            const char *val_start = p;

            while(*p && *p == ' ') p++;
            int val_len = p - val_start;
            if (val_len >= MAX_CHAR) val_len = MAX_CHAR -1;
            strncpy(pairs[count].value, val_start, val_len);
            pairs[count].value[val_len] = '\0';

        }

        count++;
    }
    return count;
}


void handle_message(const char *buffer) {
    key_value pairs[100];

    int count = parse_message(buffer, pairs);

    if (count == 0) {
        printf("[WARN] Could not parse message\n");
        return;
    }

    // Example: print in formatted way
    printf("---- ---- Parsed Message ---- ----\n");
    for (int i = 0; i < count; i++) {
        printf("  %-12s %s \n",
               pairs[i].key, pairs[i].value);
    }
    printf("\n");
    printf("---- ---- ---- ---- ---- ---- ----\n");
    printf("\n");

}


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
        handle_message(buffer);
    }
    close(sd);
    return 0;

}

