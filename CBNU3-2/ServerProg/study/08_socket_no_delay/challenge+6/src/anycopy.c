#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>

#include "anycopy.h"

int conn_fd;


int send_bytes(char * buf, int bytes){
    ssize_t current = 0, temp = 0;
    while(current < bytes){
        temp = send(conn_fd, buf+current, bytes-current, 0);
        if(temp <  0) {perror("send"); return -1;}
        if(temp == 0) return 1;
        current += temp;
    }
    return 0;
}

int recv_bytes(char * buf, int bytes){
    ssize_t current = 0, temp = 0;
    while(current < bytes){
        temp = recv(conn_fd, buf+current, bytes-current, 0);
        if(temp <  0) {perror("recv"); return -1;}
        if(temp == 0) return 1;
        current += temp;
    }
    return 0;
}


void sign_in(uint8_t idnum[6], int type){
    msg_header recv_msg;
    recv_msg.type   = type;
    recv_msg.length = htonl(6); 

    send_bytes((char *) &recv_msg.type,    1);
    send_bytes((char *) &recv_msg.length,  4);

    // send payload (6-digit idnum)
    send_bytes(idnum, 6);

    // recv server response (empty payload)
    msg_header response;
    int res = recv_bytes((char *) &response.type, 1);
    if(res != 0 || response.type != OK) {
        printf("connection refused\n");
        exit(EXIT_FAILURE);
    }

    msg_header ready_res;
    res = recv_bytes((char *) &ready_res.type, 1);
    if(res != 0 || ready_res.type != READY) {
        printf("connection refused\n");
        exit(EXIT_FAILURE);
    }
    
    if(type == 0) printf("ready for file send!\n");
    if(type == 1) printf("ready for file recv!\n");
}

void recv_routine(uint8_t idnum[6], char * filepath){
    // send RECV msg (sign)
   sign_in(idnum, RECV);

   // todo : recv file contents (DATA message + payload)




}

void send_routine(uint8_t idnum[6], char * filepath){

    if(fopen(filepath, "rb") == NULL){
        perror("opendir");
        exit(EXIT_FAILURE);
    }
    sign_in(idnum, SEND);


    // todo : send file contents (DATA message + payload)

    struct stat s;
    if(stat(filepath, &s) == -1){
        perror("stat");
        exit(EXIT_FAILURE);
    }
    uint32_t len = s.st_size;
    printf("stat: %d\n", len);

}

void signal_handler(int signum){
    exit(0);
}


int main(int argc, char * argv[]){

    signal(SIGINT, signal_handler);

    char * host;
    char * mode;
    char * filepath;
    int port;
    uint8_t idnum[6]; // digit (6B)
    int idlen;

    if(argc != 10){
        printf("Usage: anycopy -h <ipaddr> -p <portnum> -i <idnum> -m <mode> <filepath>\n");
        exit(EXIT_FAILURE);
    }

    filepath = strdup(argv[9]);
    int opt;    
    while ((opt = getopt(argc, argv, "h:p:i:m:")) != -1) {
        switch (opt) {
            case 'h':
                host = strdup(optarg);
                break;
            case 'p':
                port = atoi(optarg);
                break;
            case 'i':
                strncpy(idnum, optarg, 6);
                idlen = strlen(optarg);
                break;
            case 'm':
                mode = strdup(optarg);
                break;
            default:
                fprintf(stderr, "invalid operation");
                exit(EXIT_FAILURE);
        }
    }

    if(idlen != 6) { // 6글자 이내면 idlen > 6  
        printf("id - 000000 (6-digit-number) \n");
        exit(EXIT_FAILURE);
    }
    if(strcmp(mode, "send") != 0 && strcmp(mode, "recv") != 0){
        printf("invalid mode - mode: send, recv\n");
        exit(EXIT_FAILURE);
    }
    // dir 확인 : send 에서 (recv는 없으면 생성)


    //printf("\nhost: %s,  mode: %s,  filepath: %s,  port: %d,  idnum: %s\n\n", 
    //          host, mode, filepath, port, idnum);

    // connection
    conn_fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if(inet_aton(host, &addr.sin_addr) == 0){
        fprintf(stderr, "inet_aton():Invalid address\n");
        exit(EXIT_FAILURE);
    }
    if(connect(conn_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1){
        perror("connect");
        exit(EXIT_FAILURE);
    }


    if(strcmp(mode, "send") == 0){
        send_routine(idnum, filepath);
    }
    else if(strcmp(mode, "recv") == 0){
        recv_routine(idnum, filepath);
    }

    exit(EXIT_SUCCESS);
}