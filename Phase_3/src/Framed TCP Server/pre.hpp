#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <mutex>
#include <queue>
#include <string>

class BoundedQueue {
    private :   
        static const int MAX_INQ_DEF = 5;
        std::mutex mtx;
        std::condition_variable not_empty , not_full;
        int closeQueue , notFull , notEmpty;
        int current , maxinum;
        std::queue <std::string> Q;
    public :
        BoundedQueue() : closeQueue(0) , notFull(1) , notEmpty(0) , current(0) , maxinum(MAX_INQ_DEF){};
        BoundedQueue(int maxQueue) : BoundedQueue(){
            maxinum = maxQueue;
        }
        void close(){
            {
                std::lock_guard <std::mutex> lock(mtx);
                closeQueue = 1;
                not_empty.notify_all();
                not_full.notify_all();
            }
        }
        void produce(std::string msg){
            std::unique_lock <std::mutex> lock(mtx);
            while (!notFull && !closeQueue) not_full.wait(lock);
            if (!closeQueue){
                if (notFull){
                    Q.push(msg);
                    if ((++ current) == maxinum) notFull = 0;
                    notEmpty = 1;
                } else std::cout << "Queue is full !!!";
            }
            lock.unlock();
            not_empty.notify_all();
        }
        int custom(std::string& ret){
            std::unique_lock <std::mutex> lock(mtx);
            while (!notEmpty && !closeQueue) not_empty.wait(lock);
            if (!notEmpty) return 0;
            ret = Q.front();
            Q.pop();
            if ((-- current) == 0) notEmpty = 0;
            notFull = 1;
            lock.unlock();
            not_full.notify_all();
            return 1;
        }
};

enum class ReadStatus {
    OK ,
    _EOF ,
    TRUNCATED ,
    TOOLARGE ,
    ERROR
};

constexpr uint32_t MAXLEN = 65536;
constexpr int SERVER_PORT = 9000;

inline sockaddr_in makeServerAddr(){
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET , "127.0.0.1" , &addr.sin_addr);
    return addr;
}

inline int sendall(int fd , const void* buf , size_t n){
    const char* ptr = static_cast<const char*>(buf);
    size_t current = 0;
    while (current < n){
        ssize_t chunk = send(fd , ptr + current , n - current , 0);
        if (chunk == 0) return 0;
        if (chunk == -1){
            if (errno == EINTR) continue;
            return 0;
        }
        current += static_cast<size_t>(chunk);
    }
    return 1;
}

inline int sendMsg(int fd , const std::string& payload){
    size_t n = payload.size();
    if (n > MAXLEN) return 0;
    uint32_t net_len = htonl(static_cast<uint32_t>(n));
    return sendall(fd , &net_len , sizeof(net_len)) && sendall(fd , payload.data() , n);
}

inline ReadStatus read_exact(int fd , void* buf , size_t n){
    char* ptr = static_cast<char*>(buf);
    size_t current = 0;
    while (current < n){
        ssize_t chunk = recv(fd , ptr + current , n - current , 0);
        if (chunk == 0) return current ? ReadStatus::TRUNCATED : ReadStatus::_EOF;
        if (chunk == -1){
            if (errno == EINTR) continue;
            return ReadStatus::ERROR;
        }
        current += static_cast<size_t>(chunk);
    }
    return ReadStatus::OK;
}

inline ReadStatus recvMsg(int fd , std::string& ret){
    uint32_t msg_len = 0;
    ReadStatus st = read_exact(fd , &msg_len , sizeof(msg_len));
    if (st != ReadStatus::OK) return st;

    uint32_t n = ntohl(msg_len);
    if (n > MAXLEN) return ReadStatus::TOOLARGE;
    if (n == 0){
        ret.clear();
        return ReadStatus::OK;
    }

    ret.resize(n);
    st = read_exact(fd , ret.data() , n);
    return st == ReadStatus::_EOF ? ReadStatus::TRUNCATED : st;
}
