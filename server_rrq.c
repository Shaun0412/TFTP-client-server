
#include "server.h"
#define MAX_RETRY 5
/*-------------PARSING LAYER------------------------*/
int get_filename_and_mode(const unsigned char *buf,int len,char * filename,int filename_buf_max, char* mode,int modename_buf_max)
{
    if(len < 4)
    {
        printf("Invalid command\n");
        return FAILURE;
    }
    char *filename_start = buf+2;
    char *filename_end = memchr(filename_start,'\0',len-2);

    if(filename_end == NULL)
    {
        printf("Invalid Filename\n");
        return FAILURE;
    }
    unsigned int size_fname = filename_end - filename_start;
    if(size_fname == 0)
    {
        printf("Invalid Filename\n");
        return FAILURE;
    }
    if(size_fname >= filename_buf_max)
    {
        printf("Filename too long\n");
        return FAILURE;
    }
    
    char *mode_start = filename_end + 1;
    /*why memchr-> coz memchr can search in exactly n bytes unlike
     strchr which will trust null terminator, which may or may not be
        present if there is any error*/
    char *mode_end = memchr(mode_start,'\0',(len-2)-(size_fname+1));
    if(mode_end == NULL)
    {
        printf("Invalid mode selection\n");
        return FAILURE;
    }
    unsigned int  size_m = mode_end - mode_start;
    if(size_m == 0)
    {
        printf("Invalid Mode selection\n");
        return FAILURE;
    }
    if(size_m >= modename_buf_max)
    {
        printf("Mode name too long\n");
        return FAILURE;
    }
    
    memcpy(filename,filename_start,size_fname);
    filename[size_fname] = '\0';

    memcpy(mode,mode_start,size_m);
    mode[size_m] = '\0';

    return SUCCESS;

}


/*-------------PARSING LAYER------------------------*/



/*-------------SEND LAYER------------------------*/
//send layer
int send_file(int file_fd,int sock_fd,struct sockaddr_in *client_info)
{
    unsigned int block_number = 1;
    int n;
    unsigned char read_buf[512];
    do
    {
        n = read(file_fd,read_buf,sizeof(read_buf));
        if(n==-1)
        {
            perror("read");
            return FAILURE;
        }
        unsigned char *packet = create_data_packet(read_buf,n,block_number);
        if(packet == NULL)
        {
            return FAILURE;
        }

        //sending the created packets, 4->opcode + n data bytes
        int ret = sendto(sock_fd,packet,4+n,0,(const struct sockaddr*)client_info,sizeof(*client_info));
        if(ret == -1)
        {
            perror("sendto");
            free(packet);
            return FAILURE;
        }
        /* ACK overall structure
            1. Send one datagram
            2. Wait for ACK from client
            3. If in the timeout if ack is not received-> retransmit old packet again
            4. if ack is received and it is the previous block number, ignore that wait for the correct one, if timeout then retransmit
            5.if correct move on
        
        */
        unsigned char ack[5];
        int retry = 0;
        struct sockaddr_in ack_info={0};
        socklen_t acklen = sizeof(ack_info);
        int ack_ret;
        while(1)
        {
            ack_ret = recvfrom(sock_fd,ack,sizeof(ack),0,(struct sockaddr*)&ack_info,&acklen);
            //if an error sending
            if(ack_ret == -1 )
            {
                /*if the error is EAGAIN, EWOULDBLOCK then it is timeout send the packet again*/
                if(errno == EAGAIN || errno == EWOULDBLOCK )
                {
                    //sending the created packets, 4->opcode + n data bytes
                    if(retry >= MAX_RETRY)
                    {
                        free(packet);
                        printf("Communication error\n");
                        return FAILURE;
                    }
                    int ret = sendto(sock_fd,packet,4+n,0,(const struct sockaddr*)client_info,sizeof(*client_info));
                    ++retry;
                    if(ret == -1)
                    {
                        perror("sendto");
                        free(packet);
                         return FAILURE;
                    }
                }
                else//if any other error is happening
                {
                    printf("Communication failed\n");
                    free(packet);
                    perror("ack_ret");
                    return FAILURE;
                }

            }
            else if(ack_ret == 4)
            {
                //4 bytes of acknowledge received, check if received ack is correct
                int ret = check_ack_packet(ack,block_number);
                if(ret == SUCCESS)
                {
                    break;
                }
                else if(ret == PREVIOUS_ACK)
                {
                    continue;
                }
                else if(ret == FAILURE)
                {
                    printf("Communication failed\n");
                    free(packet);
                    return FAILURE;
                }
            }
            else if(ack_ret != 4)
            {
                printf("Invalid ACK packet\n");
                free(packet);
                return FAILURE;
            }


        }
        free(packet);
        
        ++block_number;
    } while(n == 512); //512 is max size of data that can be send at a time. if 512 is send then that means there is another byte waiting to be sent, if there is no other byte atleast EOF will be send 
    return SUCCESS;   
}

unsigned char *create_data_packet(unsigned char* data, int len_buf,unsigned short  block_number)
{
    unsigned char *packet = malloc(516);
    if(packet == NULL)
    {
        perror("malloc");
        return NULL;
    }
    //opcode first 2 bytes, big endian format
    packet[0] = (DATA_OPCODE>>8);
    packet[1] = (DATA_OPCODE & 0XFF);

    //block number 3,4th bytes, big endian
    packet[2] = block_number>>8;
    packet[3] = block_number & 0xFF;

    memcpy(&packet[4],data,len_buf);

    return packet;
        
}



int check_ack_packet(const unsigned char* ack ,int block_number)
{
    unsigned received_opcode = (ack[0]<<8) | ack[1];
    unsigned received_block_number = (ack[2]<<8)|ack[3];

    if(received_opcode == ACK_OPCODE && received_block_number == block_number-1)
    {
        return PREVIOUS_ACK;
    }
    else if(received_opcode != ACK_OPCODE || received_block_number != block_number)
    {
        return FAILURE;
    }
        
    else
    {
        return SUCCESS;
    }

}

/*-------------SEND LAYER------------------------*/