#ifndef SERVER_H
#define SERVER_H

#include <sys/types.h>          
#include <sys/socket.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/time.h>
#include <string.h>
#include <netinet/in.h>
#include <netinet/ip.h> 
#include <stdlib.h>
#include <arpa/inet.h>

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 6969

#define READ_OPCODE 0x0001
#define WRITE_OPCODE 0X0002
#define DATA_OPCODE 0X0003
#define ACK_OPCODE 0X0004
#define ERR_OPCODE 0X0005

#define SUCCESS 1
#define FAILURE -1
#define PREVIOUS_ACK 5

unsigned char *create_data_packet(unsigned char* data, int len_buf,unsigned short  block_number);
int send_file(int file_fd,int sock_fd,struct sockaddr_in *client_info);
int get_filename_and_mode(const unsigned char *buf,int len,char * filename,int filename_buf_max, char* mode,int modename_buf_max);
int check_ack_packet(const unsigned char* ack ,int block_number);

#endif