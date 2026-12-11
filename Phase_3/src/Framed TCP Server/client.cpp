#include "pre.hpp"

using std::cout;
using std::min;
using std::string;

int connectServer(const sockaddr_in& server_addr){
    int fd = socket(server_addr.sin_family , SOCK_STREAM , 0);
    if (fd == -1){
        perror("socket");
        return -1;
    }
    if (connect(fd , reinterpret_cast<const sockaddr*>(&server_addr) , sizeof(server_addr)) == -1){
        perror("connect");
        close(fd);
        return -1;
    }
    return fd;
}

string packFrame(const string& payload){
    uint32_t len = htonl(static_cast<uint32_t>(payload.size()));
    string raw(reinterpret_cast<char*>(&len) , sizeof(len));
    raw += payload;
    return raw;
}

int main(){
    sockaddr_in server_addr = makeServerAddr();

    int fd = connectServer(server_addr);
    if (fd == -1) return 1;

    string frag = packFrame("Hello fragmented TCP!");
    for (size_t i = 0 ; i < frag.size() ; i += 2){
        size_t step = min<size_t>(2 , frag.size() - i);
        if (!sendall(fd , frag.data() + i , step)) break;
        usleep(5000);
    }

    string batch = packFrame("First coalesced") + packFrame("Second coalesced");
    sendall(fd , batch.data() , batch.size());
    sendMsg(fd , "");
    sendMsg(fd , string("ab\0cd" , 5));

    for (int i = 0 ; i < 30 ; i ++){
        sendMsg(fd , "task-" + std::to_string(i));
    }
    close(fd);

    int too_large_fd = connectServer(server_addr);
    if (too_large_fd != -1){
        uint32_t bad_len = htonl(100000);
        sendall(too_large_fd , &bad_len , sizeof(bad_len));
        close(too_large_fd);
    }

    int trunc_fd = connectServer(server_addr);
    if (trunc_fd != -1){
        uint32_t len = htonl(20);
        sendall(trunc_fd , &len , sizeof(len));
        sendall(trunc_fd , "hello" , 5);
        close(trunc_fd);
    }

    cout << "[Client] Done\n";
}
