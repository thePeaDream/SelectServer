#ifndef __SELECT_SERVER_HPP
#define __SELECT_SERVER_HPP
#include <iostream>
#include <string>
#include <vector>
#include <sys/select.h>
#include <sys/time.h>
#include "Sock.hpp"
using namespace std;
#define BITS 8
#define NUM (sizeof(fd_set)*BITS)
#define FD_NONE -1
//select 我们只完成读取，写入和异常不做处理 -- epoll 写完整
class SelectServer
{
private:
    uint16_t _port;
    int _listenSock;
    int _fdArray[NUM];
public:
    SelectServer(const uint16_t & port = 8080):_port(port)
    {
        _listenSock = Sock::Socket();
        Sock::Bind(_listenSock,_port);
        Sock::Listen(_listenSock);
        cerr << "初始化基础套接字完成" << endl;
        for(int i = 0; i < NUM; i++)
            _fdArray[i] = FD_NONE;
        //规定_fdArray[0] = _listenSock
        _fdArray[0] = _listenSock;
    }
    
    void Start()
    {        
        while(true)
        {
            debugPrint();
            fd_set rfds;
            FD_ZERO(&rfds);
            int max_fd = _listenSock;
            // struct timeval timeout = {5,0};
            //FD_SET(_listenSock,&rfds);
            for(int i = 0; i < NUM; i++)
            {
                if(_fdArray[i] == FD_NONE) continue;
                FD_SET(_fdArray[i],&rfds);
                //更新最大fd
                if(max_fd < _fdArray[i]) max_fd = _fdArray[i];
            }
            //rfds未来一定会有2类套接字：listenSock 和 serviceSock
            //同时我们的select中，就绪的fd会越来越多！！！
            int n = select(max_fd + 1,&rfds,nullptr,nullptr,nullptr);
            switch (n)
            {
            case 0:
                cerr << "time out ..." << endl;
                break;
            case -1:
                cerr << "select error:" << errno << " strerror:" << strerror(errno) << endl;
                break;
            default:
                //cerr << "get a new link event..." << endl;//为什么一直打印，因为连接到来，没有把连接取走
                //所以select 会一直通知

                //处理事件，将所有就绪的事件/文件描述符传进去
                HandlerEvent(rfds);
                break;
            }
        }    
    }

    ~SelectServer()
    {
        if(_listenSock >= 0)
            close(_listenSock);
    }
private:
    void HandlerEvent(const fd_set& rfds)
    {
        for(int i = 0; i < NUM; i++)
        {
            //1 去掉不合法的fd
            if(_fdArray[i] == FD_NONE) continue;
            //2 合法的fd就一定就绪了吗？不一定
            if(FD_ISSET(_fdArray[i],&rfds))
            {
                //指定的fd，读事件就绪，可能是listenfd，也可能是普通的文件描述符
                if(_fdArray[i] == _listenSock) Accepter();
                else Reader(_fdArray[i],i); //读事件就绪：INPUT事件到来 - recv read
            }
        } 
    }

    //专门用来获取新连接
    void Accepter()
    {
        //读事件就绪：连接事件到来 accept
        string clientip;
        uint16_t clientport;
        int serviceSock = Sock::Accept(_listenSock,&clientip,&clientport);//此时不会阻塞 
        if(serviceSock < 0)
        {
            cerr << " accept error" << endl;
            return;
        }
        cerr << "get a new line success: [" << clientip << ":" << clientport << "] : " << serviceSock << endl;
        //将serviceSock添加进数组里      
        //要先再数组里找到一个合法的位置
        int pos = 1;
        for(pos = 1; pos < NUM; pos++)
        {
            if(_fdArray[pos] == FD_NONE) break;
        }
        if(pos == NUM)
        {
            cerr << "select server already full,close " << serviceSock << endl;
            close(serviceSock);
        }
        else
        {
            _fdArray[pos] = serviceSock;
        }
    }

    void Reader(int sock,int pos)
    {
        char buffer[1024];
        //本次读取不会阻塞  需要定制协议,解决粘包问题,你怎么保证你读到了一个完整的报文呢?
        ssize_t s = read(sock,buffer,sizeof(buffer)-1);
        if(s > 0)
        {
            buffer[s] = 0;
            cerr << sock << "#: " << buffer << endl;
        }
        else if(s == 0)
        {
            //对端把连接关了
            cerr << sock << " quit.Me too...." << endl;
            close(sock);
            _fdArray[pos] = FD_NONE;
        }
        else
        {
            //读取接收缓冲区发生异常，关闭文件描述符
            close(sock);
            _fdArray[pos] = FD_NONE;
        }
    }

    void debugPrint()
    {
        cout << "fd_array[]:";
        for(int i = 0;i < NUM;i++)
        {
            if(_fdArray[i] != FD_NONE)
                cout << _fdArray[i] << " ";
        }
        cout << endl;
    }
};
#endif