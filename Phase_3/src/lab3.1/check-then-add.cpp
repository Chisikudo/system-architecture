#include <bits/stdc++.h>
using namespace std;

const int K = 367;
mutex mtx;
condition_variable checker_pro , checker_cus;
string msg;
char buffer[K + 1];
int buffer_size;

void produce(){
    unique_lock<mutex> lock(mtx);
    while (!buffer_size) checker_pro.wait(lock);
    while (buffer_size < K){
        for (auto c : msg){
            buffer[buffer_size ++] = c;
            if (buffer_size == K) break;        
        }
    }
    lock.unlock();
    checker_cus.notify_one();
}

void custom(){
    unique_lock<mutex> lock(mtx);
    while (buffer_size != K) checker_cus.wait(lock);
    string info(buffer , buffer_size);
    buffer_size = 0;
    lock.unlock();
    checker_pro.notify_one();
}

int main(){
    msg = "Tôi tên Triệu , tôi yêu ai ? Ai biết được , người con gái năm ấy chuyên sinh";

    thread Producer(produce);
    thread Customer(custom);

    Producer.join();
    Customer.join();
}

