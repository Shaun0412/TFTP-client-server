#ifndef CLIENT_H
#define CLIENT_H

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


#define MAX_RETRY 5

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 6969


#define MAX_COMMAND_SIZE 128
#define MAX_FILENAME_SIZE 40





#define READ_OPCODE 0x0001
#define WRITE_OPCODE 0X0002
#define DATA_OPCODE 0X0003
#define ACK_OPCODE 0X0004
#define ERR_OPCODE 0X0005

#define SUCCESS 1
#define FAILURE -1
#define PREVIOUS_ACK 5


char *create_rrq_wrq_request_packet(char filename[],int req,char mode[],int * packet_len);



int receive_file(int sock_fd,char filename[]);
void extract_packet(unsigned char *packet, int *block_number, char *data,int n);
char * create_ack_packet(int block_number);
#endif