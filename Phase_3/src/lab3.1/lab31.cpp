#include <thread>
#include <iostream>

int six_seven;
int N = 367;

static std::mutex mtx;

void counter(){
    std::lock_guard<std::mutex> lock(mtx);
    for (int i = 0 ; i < N ; i ++) six_seven ++;
}

int main(){
    std::thread a(counter);
    std::thread b(counter);

    a.join(); b.join();

    std::cout << six_seven;
}
