#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "anycopy.h"

#define BACKLOG 2
#define MAXUSER 10

user_node ** user_list;

int send_bytes(int conn_fd, char * buf, int bytes){
    ssize_t current = 0, temp = 0;
    while(current < bytes){
        temp = send(conn_fd, buf+current, bytes-current, 0);
        if(temp <  0) {perror("send"); return -1;}
        if(temp == 0) return 1;
        current += temp;
    }
    return 0;
}

int recv_bytes(int conn_fd, char * buf, int bytes){
    ssize_t current = 0, temp = 0;
    while(current < bytes){
        temp = recv(conn_fd, buf+current, bytes-current, 0);
        if(temp <  0) {perror("recv"); return -1;}
        if(temp == 0) return 1;
        current += temp;
    }
    return 0;
}


int recv_header(int conn_fd, uint8_t idnum[6], msg_header * request){

    if(recv_bytes(conn_fd, (char *) &request->type,   1) < 0) return 1;
    if(recv_bytes(conn_fd, (char *) &request->length, 4) < 0) return 1;
    uint32_t request_length = ntohl(request->length);

    if(recv_bytes(conn_fd, idnum, request_length) < 0) return 1;

    //printf("request.type: %d, request.len: %d, idnum: %s\n", 
    //        request->type, request->length, idnum );

    return 0;
}

int send_header(int conn_fd, int state){
    msg_header response;
    response.type = state;
    send_bytes(conn_fd, (char *) &response.type, 1);
}

// 여기서 탈출할 때 conn_fd close 해야함 (생명주기맞춰서)
void * thread_routine(void * args) {

    int conn_fd = *((int *)args);

    // SEND, RECV => 받고 OK 혹은 ERROR 
    msg_header request;
    uint8_t idnum[6] = {0};
    if (recv_header(conn_fd, idnum, &request) == 1){
        send_header(conn_fd, ERROR);
        printf("connection error - fd: %d\n", conn_fd);
        close(conn_fd);
        return NULL; // close connection
    }

    // todo : waiting (cond var)
    // 리스트순회하면서 같은 id 있는지 보고 없으면 기다림
    user_node * i;
    if((i = add_user(user_list, idnum, conn_fd, request.type)) != NULL) {
        send_header(conn_fd, OK);
        user_node * j = find_user(user_list, idnum, !request.type);
        // SEND 0,  RECV 1  => opposite mode = !type

        if(j != NULL) {
            pthread_cond_signal(&j->wait_ready);
            // printf("%d %s full\n", i->mode, i->idnum);
        }
        else {
            pthread_mutex_lock(&i->lock);
            // printf("%d %s waiting\n", i->mode, i->idnum);
            while(j == NULL) {
                pthread_cond_wait(&i->wait_ready, &i->lock);
                j = find_user(user_list, idnum, !request.type);
            }
            printf("%s: sender, receiver coupled!\n", idnum);
            pthread_mutex_unlock(&i->lock);
        }
    }
    else {
        printf("same idnum already exists\n");
        send_header(conn_fd, ERROR);
        close(conn_fd);
        return NULL;
    }

    // todo : send READY msg
    send_header(conn_fd, READY);

    // todo : recv DATA msg : file len, contents

    // todo : send DATA msg + payload to receiver

}

void signal_handler(int signum){
    // 파일을 전송중이면 그게 끝날때까지 기다렸다가 닫아야 함
    // volatile sig_atomic_t 
    exit(1);
}


int main(int argc, char * argv[]){

    if(argc != 3){
        printf("Usage: anycopyd -p <portnum>\n");
        exit(EXIT_FAILURE);
    }

    int port;
    int opt;
    while ((opt = getopt(argc, argv, "p:")) != -1) {
        switch (opt) {
            case 'p':
                port = atoi(optarg);
                break;
            default:
                fprintf(stderr, "invalid operation");
                exit(EXIT_FAILURE);
        }
    }

    printf("port : %d\n", port);
    signal(SIGINT, signal_handler);

    // connection
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (inet_aton("127.0.0.1", &addr.sin_addr) == 0){
        fprintf(stderr, "inet_aton():Invalid address\n");
        exit(EXIT_FAILURE);
    }
    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1){
        perror("bind");
        exit(EXIT_FAILURE);
    }
    if (listen(listen_fd, BACKLOG) == -1){
        perror("listen");
        exit(EXIT_FAILURE);
    }

    user_list = malloc(sizeof(user_node_t *) * MAXUSER);
    for(int i=0; i<MAXUSER; i++){
        user_list[i] = malloc(sizeof(user_node_t));
    }

    do {
        int conn_fd = accept(listen_fd, NULL, NULL);
        int * fd = malloc(sizeof(int));
        *fd = conn_fd;

        pthread_t conn_thread;
        pthread_create(&conn_thread, NULL, thread_routine, (void *)fd);
    } while(1);

}