#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <pthread.h>

#include "anycopy.h"

user_node * add_user (user_node ** user_list, uint8_t idnum[6], int conn_fd, int mode) 
{
    if (*user_list) {
        for (user_node * i = *user_list ; i->next != NULL ; i = i->next) {
            if (memcmp(i->idnum, idnum, 6) == 0 && (i->mode == mode)) {
                return NULL ;
            }
        }
    }

	user_node * one_node = (user_node *) malloc(sizeof(user_node)) ;
	if (one_node == NULL) return NULL ;

	memcpy(one_node->idnum, idnum, 6) ;
	one_node->conn_fd = conn_fd ;
    one_node->mode = mode;
    one_node->content = NULL;
    one_node->content_len = 0;
    one_node->timestamp = time(NULL);
	one_node->next = NULL ;
	one_node->prev = NULL ;

    pthread_mutex_init(&one_node->lock, NULL);
    pthread_cond_init(&one_node->wait_ready, NULL);


    if (*user_list) {
        one_node->next = *user_list ;
        (*user_list)->prev = one_node ;
    }
    *user_list = one_node ;
	return one_node ;
}

user_node * find_user (user_node ** user_list, uint8_t idnum[6], int mode)
{
    user_node * i = NULL ;
    for (i = *user_list ; i != NULL ; i = i->next) {
        if (memcmp(i->idnum, idnum, 6) == 0 && i->mode == mode) {
            return i ;
        }
    }
    return NULL ;
}


int delete_user (user_node ** user_list, uint8_t idnum[6], int mode){
    if (*user_list == NULL) return 1 ;

	user_node * i = find_user(user_list, idnum, mode) ;
	if (i == NULL) return 1 ;

    if (i->prev != NULL) i->prev->next = i->next ;
    if (i->next != NULL) i->next->prev = i->prev ;

    if (*user_list == i) *user_list = i->next ;
    free(i) ;    

	return 0 ;
}

