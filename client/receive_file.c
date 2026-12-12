#include "client.h"



/*
1. recv from the server
2. after a packet is received, decode the block number save it, decode the data and save it in a file
3. acknowledge the current block number, iterate the next loop until recvfrom gets nothing


*/

int receive_file(int sock_fd,char filename[])
{


    int file_fd = open(filename,O_CREAT|O_WRONLY|O_TRUNC,0666);
    if(file_fd == -1)
    {
        perror("file creation in receive file");
        return FAILURE;
    }

    struct sockaddr_in serverinfo = {0};
    socklen_t serverinfo_len = sizeof(serverinfo);
    int ret;
    char *ack_packet;

    int expected_block_number = 1;
    unsigned char packet[516];
    int retry = 0;
    while(1)
    {
        serverinfo_len = sizeof(serverinfo);
        ret = recvfrom(sock_fd,packet,sizeof(packet),0,(struct sockaddr*)&serverinfo,&serverinfo_len);
        
        if(ret == -1)
        {
            if(errno == EAGAIN || errno == EWOULDBLOCK)
            {
                //retransmit the packet
                if(retry == MAX_RETRY)
                {
                    printf("Retry threshold exhausted...Terminating communication\n");
                    close(file_fd);
                    return FAILURE;
                }
                ++retry;
                if(expected_block_number > 1)
                {
                    char *ack = create_ack_packet(expected_block_number-1);
                    if(ack == NULL)
                    {
                        printf("retry failed\n");
                        close(file_fd);
                        return FAILURE;
                    }
                    if((sendto(sock_fd,ack,4,0,(struct sockaddr*)&serverinfo,serverinfo_len))==-1)
                    {
                        close(file_fd);
                        return FAILURE;
                    }
                    free(ack);

                }
                continue;
            }
            else
            {
                //server had some problem i guess
                printf("Server error\n");
                close(file_fd);
                return FAILURE;
            }
        }
        else if(ret < 4)
        {
            printf("Error package received... Terminating Connection\n");
            return FAILURE;
        }
        else
        {
            int opcode = (packet[0]&0x00FF)<<8 | packet[1];
            if(opcode != DATA_OPCODE)
            {
                close(file_fd);
                return FAILURE;
            }
            retry = 0;
            int block_number;
            char data[512];
            extract_packet(packet,&block_number,data,ret);


            if(expected_block_number>1 && block_number == expected_block_number-1)
            {
                //resend the old ack
                ack_packet = create_ack_packet(block_number);
                sendto(sock_fd,ack_packet,4,0,(struct sockaddr*)&serverinfo,serverinfo_len);
                ++retry;
                continue;
            }
            else if(block_number != expected_block_number)
            {
                printf("Communication failed\n");
                close(file_fd);
                return FAILURE;
            }
            if((write(file_fd,data,ret-4))!=ret-4)
            {
                close(file_fd);
                return FAILURE;
            }


            ack_packet = create_ack_packet(block_number);
            if(ack_packet == NULL)
            {
                close(file_fd);
                return FAILURE;   
            }

            if((sendto(sock_fd,ack_packet,4,0,(struct sockaddr*)&serverinfo,serverinfo_len))==-1)
            {
                close(file_fd);
                free(ack_packet);
                return FAILURE;
            }

            free(ack_packet);
            ++expected_block_number;
            if(ret!=516 && ret!=-1)
                break;
        }

    }
    close(file_fd);
    return SUCCESS;
}

void extract_packet(unsigned char *packet, int *block_number, char *data,int n)
{

    *block_number = (packet[2]<<8) | packet[3];

    memcpy(data,packet+4,n-4);
    return;

}


char * create_ack_packet(int block_number)
{
    char * ack_packet = malloc(4);

    if(ack_packet == NULL)
    {
        return NULL;
    }
    ack_packet[0] = (ACK_OPCODE >> 8) & 0xFF;
    ack_packet[1] = ACK_OPCODE & 0xFF;

    ack_packet[2] = (block_number & 0xFF00)>>8;
    ack_packet[3] = (block_number & 0x00FF);

    return ack_packet;
}




