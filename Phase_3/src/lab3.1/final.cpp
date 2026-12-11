#include <bits/stdc++.h>
using namespace std;

class BoundedQueue {
    private :   
        static const int MAX_INQ_DEF = 5;
        mutex mtx;
        condition_variable not_empty , not_full;
        int closeQueue , notFull , notEmpty;
        int current , maxinum;
        queue <string> Q;
    public :
        BoundedQueue() : closeQueue(0) , notFull(1) , notEmpty(0) , current(0) , maxinum(MAX_INQ_DEF){};
        BoundedQueue(int maxQueue) : BoundedQueue(){
            maxinum = maxQueue;
        }
        void close(){
            {
                lock_guard <mutex> lock(mtx);
                closeQueue = 1;
                not_empty.notify_all();
                not_full.notify_all();
            }
        }
        void produce(string msg){
            unique_lock <mutex> lock(mtx);
            while (!notFull && !closeQueue) not_full.wait(lock);
            if (!closeQueue){
                if (notFull){
                    Q.push(msg);
                    if ((++ current) == maxinum) notFull = 0;
                    notEmpty = 1;
                } else cout << "Queue is full !!!";
            }
            lock.unlock();
            not_empty.notify_all();
        }
        string custom(){
            string ret = "\0";
            unique_lock <mutex> lock(mtx);
            while (!notEmpty && !closeQueue) not_empty.wait(lock);
            if (notEmpty){
                ret = Q.front();
                Q.pop();
                if ((-- current) == 0) notEmpty = 0;
                notFull = 1;
            } else cout << "Queue is empty !!!";
            lock.unlock();
            not_full.notify_all();
            return ret;
        }
};

const int MAX_NMSG = 10000;
const string MSG = "Toi yeu em co gai chuyen sinh!";

int main(){
    BoundedQueue q(5);
    int count1 = 0 , count2 = 0;

    thread p1([&](){
        for (int i = 0 ; i < MAX_NMSG ; i ++) q.produce(MSG);
    });
    thread p2([&](){
        for (int i = 0 ; i < MAX_NMSG ; i ++) q.produce(MSG);
    });

    thread c1([&](){
        while (true){
            string item = q.custom();
            if (item.empty()) break;
            count1 ++;
        }
    });
    thread c2([&](){
        while (true){
            string item = q.custom();
            if (item.empty()) break;
            count2 ++;
        }
    });

    p1.join();
    p2.join();
    q.close();
    c1.join();
    c2.join();

    cout << "Processed: " << (count1 + count2)
         << " / " << (2 * MAX_NMSG) << '\n';
}