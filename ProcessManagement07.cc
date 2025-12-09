/*
一个进程最多创建多少个线程？
*/

//取决于 虚拟内存空间上限和系统参数限制

//每个线程都需要自己的栈 所以看虚拟内存空间大小


//通过ulimit -a可以看到每个线程默认分配的栈大小
// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ ulimit -a
// real-time non-blocking time  (microseconds, -R) unlimited
// core file size              (blocks, -c) 0
// data seg size               (kbytes, -d) unlimited
// scheduling priority                 (-e) 0
// file size                   (blocks, -f) unlimited
// pending signals                     (-i) 11238
// max locked memory           (kbytes, -l) 369980
// max memory size             (kbytes, -m) unlimited
// open files                          (-n) 1048576
// pipe size                (512 bytes, -p) 8
// POSIX message queues         (bytes, -q) 819200
// real-time priority                  (-r) 0
// stack size                  (kbytes, -s) 8192 //8MB
// cpu time                   (seconds, -t) unlimited
// max user processes                  (-u) 11238
// virtual memory              (kbytes, -v) unlimited
// file locks                          (-x) unlimited
// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ 

//一个32位机器 4G虚拟内存空间
//内核分走1G 剩下3G给用户

//假设一个线程需要10MB虚拟内存，3G/10M =300个线程

#include <iostream>
#include <thread>
#include <unistd.h>
#include <vector>
#include <memory>

// 线程函数：持续运行（可根据需求添加退出逻辑）
void fun() {
    while (1) {
        sleep(1);
    }
}

int main() {
    const int MAX_THREADS = 100000; // 限制最大线程数（根据系统配置调整）
    int i = 1;
    std::vector<std::unique_ptr<std::thread>> threads; // 管理线程指针，避免内存泄漏

    std::cout << "按任意键开始创建线程（最大" << MAX_THREADS << "个）..." << std::endl;
    getchar();

    // 有限创建线程，避免资源耗尽
    while (i <= MAX_THREADS) {
        try {
            // 创建线程并分离（分离后线程后台运行，无需主线程等待）
            auto t1 = std::make_unique<std::thread>(fun);
            t1->detach(); // 分离线程，避免析构时抛异常
            threads.push_back(std::move(t1)); // 托管线程指针

            std::cout << "已创建线程数: " << i++ << std::endl;
            usleep(100); // 小幅延迟，避免创建过快
        } catch (const std::system_error& e) {
            // 捕获线程创建失败（如资源不足）
            std::cerr << "创建线程失败: " << e.what() << std::endl;
            break;
        }
    }

    std::cout << "线程创建完成（共" << threads.size() << "个），按任意键退出..." << std::endl;
    getchar();

    // 注：分离的线程无法手动终止，主线程退出后系统会回收线程资源
    return 0;
}


//最多创建7000个就不行了
// thread nums: 7282
// thread nums: 7283
// thread nums: 7284
// terminate called after throwing an instance of 'std::system_error'
//   what():  Resource temporarily unavailable
// 已中止 (核心已转储)
//原因是系统参数限制，我先修改一下再测试
// root@msy-virtual-machine:/sys/fs/cgroup/user.slice/user-1000.slice# cat pids.max 
// 7417
// root@msy-virtual-machine:/sys/fs/cgroup/user.slice/user-1000.slice# echo 100000 > pids.max 
// root@msy-virtual-machine:/sys/fs/cgroup/user.slice/user-1000.slice# 


// 已创建线程数: 21946
// 已创建线程数: 21947
// 创建线程失败: Resource temporarily unavailable
// 线程创建完成（共21947个），按任意键退出...

// 默认8MB 8192KB下 每个线程栈内存下 一共创建了两万个线程
// htop查看 一共占用了虚拟内存171G
//  156907 root      20   0  171.6g 187136   3456 S  15.9   6.3   0:15.81 test

//8MB调成0.5M 再测试
// root@msy-virtual-machine:/home/msy/OS-Knowledge-Notes# ulimit -s 512
// root@msy-virtual-machine:/home/msy/OS-Knowledge-Notes# ulimit -s
// 512
// root@msy-virtual-machine:/home/msy/OS-Knowledge-Notes# 

// 179164 root      20   0   10.8g 187520   3456 S  15.3   6.3   0:11.60 test      

// 还是两万个 但是虚拟内存只有10.8G
// 但是物理内存 
// 42627 msy       20   0   73.4g 853348  24704 S   2.6  28.8   5:54.71 node         
// node占用了七十多G 因为要维护每个线程的一些数据 可能 

//这里两万多个可能还是有限制的问题

// root@msy-virtual-machine:/home/msy/OS-Knowledge-Notes#  echo 100000 >  /proc/sys/kernel/threads-max
// root@msy-virtual-machine:/home/msy/OS-Knowledge-Notes# 
// 已创建线程数: 32742
// 已创建线程数: 32743
// 已创建线程数: 32744
// 创建线程失败: Resource temporarily unavailable
// 线程创建完成（共32744个），按任意键退出...







//stackoverflowError。 栈溢出 ulimit -a查看栈空间 
//函数分配超过就错误
