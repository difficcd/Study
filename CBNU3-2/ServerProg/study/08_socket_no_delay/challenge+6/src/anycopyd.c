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
#define MAXSEC 100


user_node ** user_list;
volatile sig_atomic_t end = 0;
pthread_mutex_t user_lock = PTHREAD_MUTEX_INITIALIZER;


int send_bytes(int conn_fd, char * buf, int bytes){
    ssize_t current = 0, temp = 0;
    while(current < bytes){
        temp = send(conn_fd, buf+current, bytes-current, 0);
        if(temp <  0) {
            printf("conn_fd : %d, buf: %s, bytes: %d\n",
                    conn_fd, buf, bytes);
            perror("send"); return -1;}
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

    //printf("request.type: %d, request.len: %d, idnum: %s\n", 
    //        request->type, request->length, idnum );
    return 0;
}

int send_header(int conn_fd, int state){
    msg_header response;
    response.type = state;
    send_bytes(conn_fd, (char *) &response.type, 1);
}


void * thread_routine(void * args) {

    int conn_fd = *((int *)args);

    // SEND, RECV => 받고 OK 혹은 ERROR (sign-in)
    msg_header request;
    uint8_t idnum[6] = {0};
    if (recv_header(conn_fd, idnum, &request) == 1) {
        send_header(conn_fd, ERROR);
        printf("connection error - fd: %d\n", conn_fd);
        close(conn_fd);
        return NULL; 
    }
    uint32_t request_len = ntohl(request.length);
    if(request.type != RECV && request.type != SEND || 
       recv_bytes(conn_fd, idnum, request_len) < 0 ) 
    {
        send_header(conn_fd, ERROR);
        printf("sign in error - fd: %d\n", conn_fd);
        close(conn_fd);
        return NULL; 
    } // signin payload == idnum[6]

    // todo : waiting (cond var)
    // 리스트순회하면서 같은 id 있는지 보고 없으면 기다림
    pthread_mutex_lock(&user_lock);
    user_node * i;
    user_node * j;
    int timeout = 0;

    if((i = add_user(user_list, idnum, conn_fd, request.type)) != NULL) {
        send_header(conn_fd, OK);
        j = find_user(user_list, idnum, !request.type);
        // SEND 0,  RECV 1  => opposite mode = !type

        if(j != NULL) {
            if((time(NULL) - j->timestamp) > MAXSEC) timeout = 1;
            pthread_mutex_lock(&j->lock);
            pthread_cond_signal(&j->wait_ready);
            pthread_mutex_unlock(&j->lock);
            // printf("%d %s full\n", i->mode, i->idnum);
        }
        else {
            pthread_mutex_lock(&i->lock);
            pthread_mutex_unlock(&user_lock);
            // printf("%d %s waiting\n", i->mode, i->idnum);
            while(j == NULL) {
                pthread_cond_wait(&i->wait_ready, &i->lock);
                j = find_user(user_list, idnum, !request.type);
            }
            if((time(NULL) - i->timestamp) > MAXSEC) timeout = 1;
            else printf("%s: sender, receiver coupled!\n", idnum);
            pthread_mutex_unlock(&i->lock);
            pthread_mutex_lock(&user_lock);
        }
    }
    else {
        pthread_mutex_unlock(&user_lock);
        printf("\n[server] same idnum already exists\n");
        send_header(conn_fd, ERROR);
        close(conn_fd);
        return NULL;
    }
    pthread_mutex_unlock(&user_lock);

    if(timeout) {
        printf("%s: timeout - fd: %d\n", idnum, conn_fd);
        send_header(conn_fd, ERROR);
        close(conn_fd);
        free(args);
        return NULL;
    }

    // todo : send READY msg
    send_header(conn_fd, READY);

    // forwading : DATA msg (sender -> receiver)

    // todo : recv DATA msg : file len, contents
    msg_header data_req;
    data_req.type = DATA;

    // todo : recv DATA msg + payload to receiver
    if(request.type == SEND) {
        if (recv_header(conn_fd, idnum, &data_req) == 1) {
            send_header(conn_fd, ERROR);
            printf("connection error - fd: %d\n", conn_fd);
            close(conn_fd);
            return NULL; 
        }

        uint32_t content_len = ntohl(data_req.length);
        i->content_len = content_len;
        i->content = malloc(content_len + 1);
        if(recv_bytes(conn_fd, i->content, content_len) < 0) 
        {
            send_header(conn_fd, ERROR);
            printf("file receive error - fd: %d\n", conn_fd);
            close(conn_fd);
            return NULL; 
        } // recv data payload == file contents
        i->content[content_len] = '\0';

        pthread_cond_signal(&j->wait_ready);
        printf("[log] sender's content_len : %d\n", i->content_len);
    }

    // todo : send DATA msg + payload to receiver
    if(request.type == RECV){
        
        if(j->content == NULL){
            pthread_mutex_lock(&i->lock);
            while(j->content == NULL){
                pthread_cond_wait(&i->wait_ready, &i->lock);
            }
            pthread_mutex_unlock(&i->lock);
        }

        send_bytes(conn_fd, (char *) &data_req.type, 1);
        uint32_t send_len = htonl(j->content_len);
        send_bytes(conn_fd, (char *) &send_len     , 4);
        send_bytes(conn_fd, j->content, j->content_len);

        printf("[log] receiver's content_len : %d\n", j->content_len);
    }

    close(conn_fd);
    free(args);
    return NULL;
}

void signal_handler(int signum){

    if(signum != SIGINT) return;
    end = 1;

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
    
    // (signal) SA_RESTART ON => (sigaction) SA_RESTART OFF
    struct sigaction act;
    memset(&act, 0, sizeof(act));
    act.sa_handler = signal_handler;
    act.sa_flags = 0;
    sigaction(SIGINT, &act, NULL);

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

    while(end == 0) {
        int conn_fd = accept(listen_fd, NULL, NULL);
        if (conn_fd < 0) {
            if (end == 1) break;
            continue;
        }

        int * fd = malloc(sizeof(int));
        *fd = conn_fd;

        pthread_t conn_thread;
        pthread_create(&conn_thread, NULL, thread_routine, (void *)fd);
        pthread_detach(conn_thread);

    }

    close(listen_fd);
    exit(EXIT_SUCCESS);
}