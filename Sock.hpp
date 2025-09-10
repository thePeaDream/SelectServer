#pragma once
#include <iostream>
#include <string>
#include <cstring>
#include <cerrno>
#include <memory>
#include <strings.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <ctype.h>
class Sock
{
private:
    const static int gbacklog = 10;
public:
    Sock(){}
    static int Socket()
    {
        int listenSock = socket(AF_INET,SOCK_STREAM,0);
        if(listenSock < 0) exit(2);
        int opt = 1;
        //设置地址复用
        setsockopt(listenSock,SOL_SOCKET,SO_REUSEADDR | SO_REUSEPORT,&opt,sizeof(opt));
        return listenSock;
    }
    static void Bind(int sock,uint16_t port,std::string ip = "0.0.0.0")
    {
        struct sockaddr_in local;
        memset(&local,0,sizeof(local));
        local.sin_family = AF_INET;
        local.sin_port = htons(port);
        inet_pton(AF_INET,ip.c_str(),&local.sin_addr);
        if(bind(sock,(struct sockaddr*)&local,sizeof(local)) < 0)
        {
            exit(3);
        }
    }
    static void Listen(int sock)
    {
        if(listen(sock,gbacklog) < 0)
        {
            exit(4);
        }
    }
    static int Accept(int listenSock,std::string* ip,uint16_t* port)
    {
        struct sockaddr_in peer;
        socklen_t length = sizeof(peer);
        bzero(&peer,sizeof(peer));
        int serviceSock = accept(listenSock,(struct sockaddr*)&peer,&length);
        if(serviceSock < 0) return -1;
        if(port) *port = ntohs(peer.sin_port);
        if(ip) *ip = inet_ntoa(peer.sin_addr);
        return serviceSock;
    }
    static bool Connect(int sock,const std::string &server_ip,const uint16_t& server_port)
    {
        struct sockaddr_in server;
        bzero(&server,sizeof(server));
        server.sin_family = AF_INET;
        server.sin_port = htons(server_port);
        inet_pton(AF_INET,server_ip.c_str(),&server.sin_addr);
        
        if(connect(sock,(struct sockaddr*)&server,sizeof(server)) == 0) return true;
        return false;
    }
    ~Sock(){}
};
