#include "frame.hpp"

#include <cstdio>
#include <iostream>

using std::cerr;
using std::cout;
using std::string;

int main(){
    sockaddr_in server_addr = makeServerAddr();
    int listen_fd = socket(server_addr.sin_family , SOCK_STREAM , 0);
    if (listen_fd == -1){
        perror("socket");
        return 1;
    }

    int opt = 1;
    if (setsockopt(listen_fd , SOL_SOCKET , SO_REUSEADDR , &opt , sizeof(opt)) == -1){
        perror("setsockopt");
        close(listen_fd);
        return 1;
    }
    if (bind(listen_fd , reinterpret_cast<sockaddr*>(&server_addr) , sizeof(server_addr)) == -1){
        perror("bind");
        close(listen_fd);
        return 1;
    }
    if (listen(listen_fd , 36) == -1){
        perror("listen");
        close(listen_fd);
        return 1;
    }

    while (true){
        int client_fd = accept(listen_fd , nullptr , nullptr);
        if (client_fd == -1){
            if (errno == EINTR) continue;
            perror("accept");
            continue;
        }

        cout << "[Server] Client connected\n";
        string msg;
        while (true){
            ReadStatus st = recvMsg(client_fd , msg);
            if (st == ReadStatus::OK){
                cout << "[Server] Recv (" << msg.size() << " bytes): \"";
                for (char c : msg){
                    if (c == '\0') cout << "\\0";
                    else cout << c;
                }
                cout << "\"\n";
                continue;
            }
            if (st == ReadStatus::_EOF) cout << "[Server] Client closed cleanly (EOF)\n";
            else if (st == ReadStatus::TRUNCATED) cerr << "[Server] Error: Truncated frame\n";
            else if (st == ReadStatus::TOOLARGE) cerr << "[Server] Error: Payload too large\n";
            else cerr << "[Server] Error: Socket read error\n";
            break;
        }
        close(client_fd);
    }
}
