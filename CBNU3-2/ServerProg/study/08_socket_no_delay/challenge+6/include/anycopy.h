
#include <stdint.h>
#include <pthread.h>

typedef enum { SEND, RECV, READY, DATA, ERROR, OK } header_type ;

// state:  WAIT, COUPLED, TIMEOUT 

typedef struct {
    uint8_t  type;
    uint32_t length;
} msg_header;

typedef struct user_node_t{
    int conn_fd;
    int mode;
    uint8_t idnum[6];

    uint8_t * content;
    uint32_t content_len;
    time_t timestamp;

    pthread_mutex_t lock;
    pthread_cond_t wait_ready;

    struct user_node_t * next ;
	struct user_node_t * prev ;
} user_node_t;


typedef struct user_node_t user_node ;

user_node * add_user (user_node ** user_list, uint8_t idnum[6], int conn_fd, int mode) ;
user_node * find_user (user_node ** user_list, uint8_t idnum[6], int mode) ;
int delete_user (user_node ** user_list, uint8_t idnum[6], int mode) ;

