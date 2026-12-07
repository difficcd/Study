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

	char response_msg[4096] ;
	char * contents = malloc(st.st_size + 1);

	/* [fopen, fread, fclose]
		FILE * fp = fopen(path, "rb");
		ssize_t res = 0;
		while (res < st.st_size) {
			ssize_t n = fread(contents + res, 1, st.st_size - res, fp);
			if (n == 0) break;
			res += n;
		}
		contents[res] = '\0';
		fclose(fp);
	*/

	/* FIXME */
	int fd_file = open(path, O_RDONLY);
	if (fd_file < 0) {
		perror("open");
		free(contents);
		return 1;
	}
	ssize_t res = 0;
	while (res < st.st_size) {
		ssize_t n = read(fd_file, contents + res, (size_t)(st.st_size - res));
		if (n < 0) {
			perror("read");
			close(fd_file);
			free(contents);
			return 1;
		}
		if (n == 0) break;
		res += n;
	}
	contents[res] = '\0';
	close(fd_file);
	// close 안하면 recv 루프로 블로킹됨, 무한 로딩

	sprintf(response_msg, "HTTP/1.1 200 OK\r\nContent-Length: %ld\r\n\r\n", st.st_size);

	ssize_t r ;
        ssize_t	len_s = 0 ;
	ssize_t len = strlen(response_msg) ;
	while (len_s < len) {
		r = send(conn, response_msg+len_s, len-len_s, 0) ;
		if (r <= 0) {
			fprintf(stderr, "Error. send() fails\n") ;
			return 1 ;
		}
		len_s += r ;
	}

	r=0, len_s=0;
	len=st.st_size;
	while (len_s < len) {
		r = send(conn, contents+len_s, len-len_s, 0) ;
		if (r <= 0) {
			fprintf(stderr, "Error. send() fails\n") ;
			return 1 ;
		}
		len_s += r ;
	}
	
	free(contents);
	return 0;
}


// ifndef 부분이 기본 
// -DHELLO=1 로 하면 아님
int main (int argc, char ** argv)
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
        addr.sin_port = htons(atoi(argv[1])) ;
        if (inet_aton("127.0.0.1", &(addr.sin_addr)) == 0) {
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
			ssize_t r ;
			char buf[4096] ; 
			// header가 2000 정도여도 TCP특성상 중간에 끊겼을수도있음
			// 버퍼 읽은다음 새로 읽은만큼 스캐닝 -> 한 문장 을 찾음 : \r\n ~ \r\n\ 여기 패턴
			// begin/end 로 문장 하나씩 받아야함

			memset(buf, 0, sizeof(buf)) ;
			char * p = buf ;
			char * begin = NULL ;
			char * end = NULL ;
			// printf("\n\nindex: [1]\n");

			char path[100] = {0};
			int k = 0;
			int linenum  = 0, flag = 0, header_done=0;
			
			do {
				r = recv(conn, p, sizeof(buf) - (size_t)(p - buf) - 1, 0);
				// size(buf) - (p-buf:현재 쓴 길이) => 오버플로우방지
				if (r < 0) {
					fprintf(stderr, "recv() does not receive all content.\n") ;
					exit(EXIT_FAILURE) ;
				}
				/*
					int i=0, idx=2;
					while(i < r){
						if(buf[i] == '\r' && i+1<r && buf[i+1] == '\n') {
							if(i+2 < r && buf[i+2] == " ") continue;
							printf("\n\nindex: [%d]", idx);
							idx++;
						}
						printf("%c", buf[i]);
						i++;
					}
				*/
				if (r == 0) break ;
				
				/*FIXME*/
				for(int i=0; i<r; i++){
					if(begin == NULL) begin = p + i;
					else {
						if(*(p+i) == '\n' && *(p+i-1) == '\r'){
							end = p + i;
							if(begin + 1 == end) {header_done = 1; break;}
							else{
								linenum += 1;
								printf("%02d: ", linenum);
								for(char * q = begin; q<end; q++) putchar(*q);

								if(flag == 0){
									for(char * q = begin; q<end; q++) {
										if(*q == '/'){
											q++;
											while(*q != ' ' && k < (int)sizeof(path) - 1){
												path[k] = *q;
												q++; k++;
											}

											break;
										}
									}
									flag = 1;
								}
						
								printf("\n");
							}
							begin = NULL;
							end = NULL;
						}
					}
				}

				if (header_done) break;
			} while (r > 0) ;

			path[k] = '\0';
			printf("parsed path: %s\n\n\n", path);
			send_file(conn, path);
			close(conn);
			break;

#endif
#ifdef HELLO			
			char response_msg[1024] = "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nHello" ;
			ssize_t len = strlen(response_msg) ;
		        ssize_t	len_s = 0 ;
			ssize_t r ;
			while (len_s < len) {
				r = send(conn, response_msg+len_s, len-len_s, 0) ;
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
