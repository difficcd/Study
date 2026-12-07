#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <endian.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>

		/*

		char response_msg[1024] = "HTTP/1.1. 200 OK\r\nContent-Length: 5\r\n\r\nHello" ;

		size_t len = strlen(response_msg) ;
		p = response_msg ;
		do {
			r = send(conn, p, len - (p - response_msg), 0) ;
			if (r <= 0) break ;
			p += r ;
		} while (p < response_msg + len) ;
		*/


int send_file (int conn, char * path) 
{
	struct stat st ;
	stat(path, &st) ;

	char response_msg[1024] ;
	sprintf(response_msg, "HTTP/1.1. 200 OK\r\nContent-Length: %d\r\n\r\n", st.st_size) ;

	ssize_t r ;
        ssize_t	len_s = 0 ;
	ssize_t len = strlen(response_msg) ;
	while (len_s < len) {
		r = send(conn, p, len - (p - response_msg), 0) ;
		if (r <= 0) {
			fprintf(stderr, "Error. send() fails\n") ;
			return 1 ;
		}
		len_s += r ;
	}
	
	
	/* FIXME */
}


int main ()
{
        int fd = socket(AF_INET, SOCK_STREAM, 0) ;
        if (fd < 0) {
                fprintf(stderr, "socket() fails" ) ;
                exit(EXIT_FAILURE) ;
        }

        if (getenv("NODELAY")) {
                printf("nodelay\n") ;
                int flag = 1 ;
                if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag)) == -1) {
                        fprintf(stderr, "setsockopt() fails") ;
                        exit(EXIT_FAILURE) ;
                }
        }

        struct sockaddr_in addr ;
        addr.sin_family = AF_INET ;
        addr.sin_port = htons(8080) ;
        if (inet_aton("0.0.0.0", &(addr.sin_addr)) == 0) {
                fprintf(stderr, "inet_aton(127.0.0.1, addr.sin_addr) returns zero\n") ;
                exit(EXIT_FAILURE) ;
        }
        if (bind(fd, (struct sockaddr *) &addr, sizeof(addr)) == -1) {
                perror("bind() fails") ;
                exit(EXIT_FAILURE) ;
        }

        socklen_t addrlen ;
        if (getsockname(fd, (struct sockaddr *)&addr, &addrlen) != 0) {
                perror("getsockname() fails") ;
                return EXIT_FAILURE ;
        }
        printf("bound to port %d\n", ntohs(addr.sin_port)) ;
        if (listen(fd, 16) == -1) {
                perror("listen(fd,16) fails") ;
                exit(EXIT_FAILURE) ;
        }

        while (1) {
                struct sockaddr_in peer ;
                socklen_t peer_len ;
                int conn ;
                conn = accept(fd, (struct sockaddr *) &peer, &peer_len) ;

		do {
#ifndef HELLO
			size_t r ;
			char buf[4096] ;
			memset(buf, 0, sizeof(buf)) ;
			char * p = buf ;
			char * begin = NULL ;
			char * end = NULL ;
			do {
				r = recv(conn, p, sizeof(buf), 0) ;
				if (r < 0) {
					fprintf(stderr, "recv() does not receive all content.\n") ;
					exit(EXIT_FAILURE) ;
				}
				if (r == 0) break ;

				/*FIXME*/

			} while (r > 0) ;
#endif
#ifdef HELLO			
			char response_msg[1024] = "HTTP/1.1. 200 OK\r\nContent-Length: 5\r\n\r\nHello" ;
			ssize_t len = strlen(response_msg) ;
		        ssize_t	len_s = 0 ;
			ssize_t r ;
			while (len_s < len) {
				r = send(conn, p, len - (p - response_msg), 0) ;
				if (r <= 0) {
					fprintf(stderr, "Error. send() fails\n") ;
					return 1 ;
				}
				len_s += r ;
			}
			break ;
#endif
		} while (1) ;
        }

        close(fd) ;
        return EXIT_SUCCESS ;
}
