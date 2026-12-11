#include "server.h"


int main()
{
    int sock_fd = socket(AF_INET,SOCK_DGRAM,0);
    if(sock_fd == -1)
    {
        perror("server socket");
        return -1;
    }
    struct sockaddr_in server_info={0};

    server_info.sin_family = AF_INET;
    server_info.sin_addr.s_addr = inet_addr(SERVER_IP);
    server_info.sin_port = htons(SERVER_PORT);
    if(bind(sock_fd,(const struct sockaddr*)&server_info,sizeof(server_info))==-1)
    {
        close(sock_fd);
        perror("server socket bind:");
        return -1;
    }
    unsigned char buf[520]={0};
    struct sockaddr_in client_info={0};

    unsigned short int transfer_port = 20000;
    
    while(1)
    {
        
        socklen_t len = sizeof(client_info);
        int n = recvfrom(sock_fd,buf,sizeof(buf)-1,0,(struct sockaddr*)&client_info,&len);
        if(n>0)
        {
            pid_t pid;
            pid = fork();
            if(pid == -1)
            {
                perror("fork");

            }
            else if(pid == 0)
            {
                //close the current sock_fd
                close(sock_fd);
                //create new socket
                //bind new port send the data
                int transfer_fd = socket(AF_INET,SOCK_DGRAM,0);
                if(transfer_fd == -1)
                {
                    perror("transfer fd");
                    _exit(1);
                }

                /*setting up sock option for socket receive timeout*/
                struct timeval tv;
                tv.tv_sec = 5;
                tv.tv_usec = 0;

                //setting 5 second timeout for the socket
                if((setsockopt(transfer_fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv)))==-1)
                {
                    perror("server set sockopt: ");
                    _exit(1);
                }


                if(transfer_fd == -1)
                {
                    perror("transfer fd");
                    _exit(1);
                }
                struct sockaddr_in transfer_struct={0};
                transfer_struct.sin_addr.s_addr = inet_addr(SERVER_IP);
                transfer_struct.sin_port = htons(transfer_port);
                transfer_struct.sin_family = AF_INET;
                if(bind(transfer_fd,(const struct sockaddr*)&transfer_struct,sizeof(transfer_struct)) == -1)
                {
                    perror("child bind");
                    _exit(1);

                }
                
                //use the newly binded socket to communicate to client
                
                unsigned short opcode = 0;
                /*network byte order MSB LSB - host byte order LSB MSB, buf[0] = MSB, buf[1] = LSB*/
                opcode = buf[0]<<8 | buf[1];

                /*Opcode option
                1. RRQ - download from server
                2. WRQ - receive a file from client
                3. DATA
                4. Ack
                5. ERROR
                */

                if(opcode == READ_OPCODE)
                {
                    //client wants to download a file from server, find the file send it
                    //getting pathname and mode
                    char filename[100];
                    char mode[50];

                    if(get_filename_and_mode(buf,n,filename,sizeof(filename),mode,sizeof(mode)) == FAILURE)
                    {
                        _exit(1);
                    }
                    
                    if((strcmp("octet",mode)) != 0 && (strcmp("netascii",mode)) != 0)
                    {
                        printf("Please select octet or netascii mode\n");
                        _exit(1);
                    }

                    //open the file
                    int file_fd = open(filename,O_RDONLY);
                    if(file_fd == -1)
                    {
                        perror("file opening");
                        _exit(1);
                    }


                    if((send_file(file_fd,transfer_fd,&client_info))==FAILURE)
                    {
                        close(transfer_fd);
                        close(file_fd);
                        printf("File send error\n");
                        _exit(1);
                    }
                    close(transfer_fd);
                    close(file_fd);

                }
                //check if it is WRQ req 
                else if(opcode == WRITE_OPCODE)
                {


                }
                
                //child
                _exit(0);
                
            }
            else
            {
                int status;
                ++transfer_port; // increment transfer port for each child.
                waitpid(pid,&status,WNOHANG);

            }

        }
    }



}


