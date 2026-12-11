#include "pre.hpp"

#include <csignal>
#include <functional>
#include <thread>

using std::cout;
using std::string;
using std::thread;

volatile sig_atomic_t stop_server = 0;
BoundedQueue Q;

void signalHandler(int){
    stop_server = 1;
}

void worker(int& count){
    string msg;
    while (Q.custom(msg)){
        count ++;
    }
}

int handlerConnect(int fd){
    int pushed = 0;
    string msg;
    while (!stop_server){
        ReadStatus status = recvMsg(fd , msg);
        if (status != ReadStatus::OK){
            if (status == ReadStatus::_EOF) cout << "[Server] Client closed (EOF)\n";
            else if (status == ReadStatus::TRUNCATED) cout << "[Server] Truncated frame\n";
            else if (status == ReadStatus::TOOLARGE) cout << "[Server] Payload too large\n";
            else cout << "[Server] Read error\n";
            return pushed;
        }
        Q.produce(msg);
        pushed ++;
    }
    return pushed;
}

int main(){
    struct sigaction sa{};
    sa.sa_handler = signalHandler;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT , &sa , nullptr);
    sigaction(SIGTERM , &sa , nullptr);

    sockaddr_in server_addr = makeServerAddr();
    int fd = socket(server_addr.sin_family , SOCK_STREAM , 0);
    if (fd == -1){
        perror("socket");
        return 1;
    }
    int opt = 1;
    if (setsockopt(fd , SOL_SOCKET , SO_REUSEADDR , &opt , sizeof(opt)) == -1){
        perror("setsockopt");
        close(fd);
        return 1;
    }
    if (bind(fd , reinterpret_cast<sockaddr*>(&server_addr) , sizeof(server_addr)) == -1){
        perror("bind");
        close(fd);
        return 1;
    }
    if (listen(fd , 36) == -1){
        perror("listen");
        close(fd);
        return 1;
    }

    int count1 = 0 , count2 = 0;
    thread w1(worker , std::ref(count1));
    thread w2(worker , std::ref(count2));

    int total_pushed = 0;
    while (!stop_server){
        int new_fd = accept(fd , nullptr , nullptr);
        if (new_fd == -1){
            if (errno == EINTR) continue;
            perror("accept");
            continue;
        }
        cout << "[Server] Client connected\n";
        total_pushed += handlerConnect(new_fd);
        close(new_fd);
    }

    close(fd);
    Q.close();
    w1.join();
    w2.join();
    cout << "[Server] Pushed: " << total_pushed << " | Processed: " << (count1 + count2) << '\n';
}
