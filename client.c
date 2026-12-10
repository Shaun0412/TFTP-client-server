#include "main.h"

void client()
{
    struct sockaddr_in server_info;
    server_info.sin_addr.s_addr = inet_addr(SERVER_IP);
    server_info.sin_port = htons(SERVER_PORT);
    server_info.sin_family = AF_INET;

    int sock_fd = socket(AF_INET,SOCK_DGRAM,0);
    if(sock_fd == -1)
    {
        perror("client socket");
        return -1;
    }
    if(connect(sock_fd,(const struct sockaddr*)&server_info,sizeof(server_info))== -1)
    {
        perror("connect");
        return -1;
    }
}