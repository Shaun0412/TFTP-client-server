#include "client.h"


int main()
{
    int sock_fd = socket(AF_INET,SOCK_DGRAM,0);
    if(sock_fd == -1)
    {
        perror("socket");
        return FAILURE;
    }
    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;

    //setting 5 second timeout for the socket
    if((setsockopt(sock_fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv)))==-1)
    {
        perror("server set sockopt: ");
        _exit(1);
    }
    char command_input[MAX_COMMAND_SIZE];
    struct sockaddr_in server_info = {0};
    while (1)
    {
        /* code */
        //commands get,put, connect, bye
        printf("tftp>");
        scanf("%127[^\n]",command_input);
        getchar();//consume the newline
        if((strncmp(command_input,"get",3)) == 0)
        {
            char filename[MAX_FILENAME_SIZE];
            strcpy(filename,command_input+4);

            int packet_len = 0;
            char *packet = create_rrq_wrq_request_packet(filename,READ_OPCODE,"octet",&packet_len);
            if(packet == NULL)
            {
                printf("packet creation failed\n");
                continue;
            }

            int ret = sendto(sock_fd,packet,packet_len,0,(struct sockaddr*)&server_info,sizeof(server_info));

            if(ret == -1)
            {
                perror("sendto");
                free(packet);
                continue;
            }

            if(receive_file(sock_fd,filename)== SUCCESS)
            {
                printf("File downloaded successfully\n");
            }

        }
        else if((strncmp(command_input,"put",3)) == 0)
        {

        }
        else if((strncmp(command_input,"connect",7)) == 0)
        {
            char server_ip[20];
            strcpy(server_ip,command_input+8);
            

            server_info.sin_addr.s_addr = inet_addr(server_ip);
            server_info.sin_port = htons(SERVER_PORT);
            server_info.sin_family = AF_INET;
            
            printf("Enter get for downloading file, put for uploading file , or bye to quit\n");


        }
        else if((strncmp(command_input,"mode",4))==0)
        {

        }
        else if((strncmp(command_input,"bye",3))==0)
        {

        }
        else if((strncmp(command_input,"help",4))==0)
        {
            printf("1.Connect IP-address,to establish connection to an ip\n");
            printf("2.get filename.ext, to download file from the server\n");
            printf("3.put filename.ext, to upload file to the server\n");
            printf("4.bye, to exit the connection");

        }
        else
        {
            //invalid command
            printf("Wrong command\n");
            printf("Select the right command for communication\n");
            printf("1.Connect IP-address,to connect to an ip\n");
            printf("2.get, to download file from the server\n");
            printf("3.put, to upload file to the server\n");
            printf("4.bye, to exit the connection");


        }
        

        

    }
    
}

char *create_rrq_wrq_request_packet(char filename[],int req,char mode[],int * packet_len)
{
    if(req!=READ_OPCODE && req!= WRITE_OPCODE)
    {
        printf("Wrong request\n");
        return NULL;

    }
        
    int f_len = strlen(filename);
    int m_len = strlen(mode);


    /*<--2bytes opcode- f_len bytes + 1 - m_len bytes+1 -   */
    char *packet = malloc((6+f_len+m_len)*sizeof(char));

    if(packet == NULL)
    {
        printf("Allocation failed\n");
        return NULL;
    }

    packet[0] = (req & 0xFF00)>>8;
    packet[1] = req & 0x00FF;

    int filename_offst = 2;
    int mode_offst = filename_offst + f_len+ 1;
    
    strcpy(packet+filename_offst,filename);
    strcpy(packet + mode_offst,mode);

    *packet_len = f_len + m_len + 4;;
    return packet;
}