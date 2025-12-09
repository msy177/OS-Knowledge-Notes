/*
    由于多线程的数据竞争问题，此时就需要互斥 同步 来解决
*/


//互斥：某一时刻只能有一个人操作一段区域 临界区
//同步：按照顺序依次执行，避免永远只有这一个人循环的操作一段区域，其他人得不到机会

//互斥就是只能有一个人进来 同步就是排队按顺序进来

//互斥 需要用到锁

//对门上锁，此时别人就进不来了，然后出门解锁，钥匙挂门口，排队的下一个人继续

//锁的类型---》：

// // 忙等待锁：
// #include <iostream>
// #include <stdio.h>
// struct lock_t{
//     int flag_ = 0;
//     void lock(){
//         while(flag_==1){
//             ;
//         }
//         //循环等待锁 CPU空转 所以忙等待锁也叫自旋锁
//         //单核CPU不能用，因为会永远卡死 CPU空转 
//         flag_ = 1;
//     }
//     void unlock(){
//         flag_ = 0;
//     }
// };
// // 无等待锁：获取不到锁的时候 不用自旋
// #include <iostream>
// #include <stdio.h>
// #include <queue>
// struct lock_t{
//     int flag_ = 0;
//     std::queue<thread> queue_;

//     void lock(){
//         while(flag_==1){
//             //1.保存现在运行线程TCB
//             //2.现在运行线程TCB插入到等待队列
//             //3.设置线程状态为等待状态
//             //4.调度其他线程执行
//             ;
//         }
//         flag_ = 1;
//     }
//     void unlock(){
//         if(!queue_.empty()){
//             //1.移出等待队列的队头元素
//             //把该线程TCB插入就绪队列 从等待队列拿出
//             //设置状态为就绪状态，等待调度执行
//         }
//         flag_ = 0;
//     }
// };



///////信号量/////////////////////////////

// 信号量也是一种协调共享资源的一种方式

//P操作 --
//V操作 ++



//////生产者消费者 问题/////////////////////////////////////

//生产者 -》放入数据--》缓冲区《--取出数据 《--消费者

//同一时刻只能有一方进入

//互斥+同步

//经典问题 哲学家 吃饭 五个人 环形 两个叉子 TODO...................



////////////////////////////////////////////////////////////////

//读者写者问题
//读-读 允许多个读者同时读
//读-写 没有写 读才能读 没有读写才能写
//写-写 互斥 没有其他人写 这里才能写



/////////////死锁问题////////////////////////////////////////////

// 两个人都在等对方开锁 陷入卡死

// 两个人进入了不同的房间，但是钥匙两个人拿反了，导致谁也出不来

//死锁四个必要条件：
// 1.互斥：同一时刻只有一个能访问
// 2.持有并等待：持有一个锁又去访问另一个需要锁的空间 导致拿着锁 然后又陷入了阻塞
// 3.不可剥夺：不可以强行剥夺锁
// 4.环路等待：你等我的 我等你的

//A请求资源1 然后拿着资源1的锁 又去请求资源2 但是资源2被B占用了，所以陷入阻塞
//B请求资源2，又去申请资源1 但此时1的锁在A手上，B也陷入阻塞
//此时双方死循环 谁也无法被唤醒

//写代码来模拟死锁

#include <iostream>
#include <mutex>
#include <thread>
#include <unistd.h>

std::mutex mutex1;
std::mutex mutex2;

void fun1(){
    std::cout<<"thread t1 try to get in mutex1"<<std::endl;
    mutex1.lock();
    std::cout<<"thread t1 successful get the mutex1"<<std::endl;
    sleep(1);//强行挂起 让另一个线程执行
    std::cout<<"thread t1 try to get in mutex2"<<std::endl;
    mutex2.lock();
    std::cout<<"thread t1 successful  get the mutex2"<<std::endl;
    mutex2.unlock();
    mutex1.unlock();
}

void fun2(){
    std::cout<<"thread t2 try to get in mutex2"<<std::endl;
    mutex2.lock();
    std::cout<<"thread t2 successful get the mutex2"<<std::endl;
    sleep(1);//强行挂起 让另一个线程执行
    std::cout<<"thread t2 try to get in mutex1"<<std::endl;
    mutex1.lock();
    std::cout<<"thread t2 successful  get the mutex1"<<std::endl;
    mutex1.unlock();
    mutex2.unlock();
}
int main(){
    std::cout<<getpid()<<std::endl;
    std::thread t1(fun1);
    std::thread t2(fun2);
    t1.join();
    t2.join();
    return 0;
}

// 都在获取自己的锁后 休眠一秒 让对方开始执行 此时陷入死锁
// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ ./test 
// thread t1 try to get in mutex1
// thread t1 successful get the mutex1
// thread t2 try to get in mutex2
// thread t2 successful get the mutex2
// thread t2 try to get in mutex1
// thread t1 try to get in mutex2
// ....
//此时陷入了阻塞  程序卡住了 没有终止

//Linux使用pstack+gdb工具可以定位死锁问题


//gdb -p <pid> 和gdb ./test的区别
//gdb -p <pid>可以调试正在运行的进程 比如死锁 卡顿 线上进程 gdb是直接从头开始
//gdb -p 需要sudo权限 也要确保gdb有对应程序的符号表 编译加-g  开始时程序会暂停，调试结束继续执行或者退出

// ./test 运行起来是SL状态  睡眠 死锁状态
// msy@msy-virtual-machine:~$ ps ajx | grep test
    //   1     935     935     935 ?             -1 Ss     113   0:00 /usr/sbin/kerneloops --test
//   42676   51284   51284   42676 pts/6      51284 Sl+   1000   0:00 ./test
//   51240   51313   51312   51240 pts/8      51312 R+    1000   0:00 grep --color=auto test
// msy@msy-virtual-machine:~$ 

//执行gdp -p 后  变成了暂停状态
// msy@msy-virtual-machine:~$ ps ajx | grep test
//       1     935     935     935 ?             -1 Ss     113   0:00 /usr/sbin/kerneloops --test
//   42676   51284   51284   42676 pts/6      51284 tl+   1000   0:00 ./test
//   51240   51428   51427   51240 pts/8      51427 R+    1000   0:00 grep --color=auto test

//sl+ 可中断睡眠 s是可中断睡眠 不占用CPU l代表是多线程的 +号代表是前台进程，占用中断的
//tl+ t是停止 暂停状态 被跟踪/调试等
//R 运行/就绪
//D 等待磁盘IO不能被唤醒
//T 停止
//t 被跟踪、调试停止
//Z 僵尸进程


//(gdb) info threads
//   Id   Target Id                                Frame 
// * 1    Thread 0x79cd58abd3c0 (LWP 51284) "test" __futex_abstimed_wait_common64 (private=128, 
//     cancel=true, abstime=0x0, op=265, expected=51285, futex_word=0x79cd583ff910)
//     at ./nptl/futex-internal.c:57
//   2    Thread 0x79cd583ff640 (LWP 51285) "test" futex_wait (private=0, expected=2, 
//     futex_word=0x5b3f50efa1a0 <mutex2>) at ../sysdeps/nptl/futex-internal.h:146
//   3    Thread 0x79cd57bfe640 (LWP 51286) "test" futex_wait (private=0, expected=2, 
//     futex_word=0x5b3f50efa160 <mutex1>) at ../sysdeps/nptl/futex-internal.h:146
// (gdb) 


//通过info threads 看每个进程的状态
// (gdb) thread 1
// [Switching to thread 1 (Thread 0x79cd58abd3c0 (LWP 51284))]
// #0  __futex_abstimed_wait_common64 (private=128, cancel=true, abstime=0x0, op=265, 
//     expected=51285, futex_word=0x79cd583ff910) at ./nptl/futex-internal.c:57
// 57      in ./nptl/futex-internal.c
// (gdb) 

//通过thread 1切换到线程1

// (gdb) bt full
// #0  __futex_abstimed_wait_common64 (private=128, cancel=true, abstime=0x0, op=265, 
//     expected=51285, futex_word=0x79cd583ff910) at ./nptl/futex-internal.c:57
//         sc_cancel_oldtype = 0
//         sc_ret = <optimized out>
//         resultvar = <optimized out>
//         __arg6 = <optimized out>
//         __arg5 = <optimized out>
//         __arg4 = <optimized out>
//         __arg3 = <optimized out>
//         __arg2 = <optimized out>
//         __arg1 = <optimized out>
//         _a6 = <optimized out>
//         _a5 = <optimized out>
//         _a4 = <optimized out>
//         _a3 = <optimized out>
// --Type <RET> for more, q to quit, c to continue without paging--
//         _a2 = <optimized out>
//         _a1 = <optimized out>
// #1  __futex_abstimed_wait_common (cancel=true, private=128, abstime=0x0, clockid=0, 
//     expected=51285, futex_word=0x79cd583ff910) at ./nptl/futex-internal.c:87
//         err = <optimized out>
//         clockbit = 256
//         op = 265
//         err = <optimized out>
//         clockbit = <optimized out>
//         op = <optimized out>
// #2  __GI___futex_abstimed_wait_cancelable64 (futex_word=futex_word@entry=0x79cd583ff910, 
//     expected=51285, clockid=clockid@entry=0, abstime=abstime@entry=0x0, 
//     private=private@entry=128) at ./nptl/futex-internal.c:139
// No locals.
// #3  0x000079cd58496624 in __pthread_clockjoin_ex (threadid=133922855843392, 
//     thread_return=0x0, clockid=0, abstime=0x0, block=<optimized out>)
//     at ./nptl/pthread_join_common.c:105
//         ret = <optimized out>
//         _buffer = {__routine = 0x79cd584964d0 <cleanup>, __arg = 0x79cd583ffc68, 
//           __canceltype = -1068380992, __prev = 0x0}
//         tid = <optimized out>
//         pd = 0x79cd583ff640
//         self = <optimized out>
//         result = 0
//         pd_result = <optimized out>
// #4  0x000079cd588dc2c7 in std::thread::join() () from /lib/x86_64-linux-gnu/libstdc++.so.6
// No symbol table info available.
// #5  0x00005b3f50ef75ea in main () at ProcessManagement06.cc:147
//         t1 = {_M_id = {_M_thread = 133922855843392}}
//         t2 = {_M_id = {_M_thread = 133922847450688}}
// (gdb) call

//bt full展开线程的栈

//使用call mutex1.unlock(); //强行修改 来破除掉死锁
// (gdb) call mutex1.unlock()
// [Thread 0x79cd57bfe640 (LWP 51286) exited]
// [Thread 0x79cd583ff640 (LWP 51285) exited]
// (gdb) 

//然后程序正常退出 验证死锁成功




//使用pstack 的话 不行 好像是因为c++11标准库的原因 我没用原生的 我也不清楚
// msy@msy-virtual-machine:~$ sudo pstack 52016  # 注意：PID 是 52016，不是 42676！

// 52016: ./test
// pstack: Input/output error
// failed to read target.
// msy@msy-virtual-machine:~$ 

// 一、为什么 pstack 对死锁进程无效？（再强调一次核心原因）
// pstack 本质是 gdb 的简化脚本，工作原理是：
// 向目标进程的线程发送 SIGSTOP 信号，暂停线程；
// 读取线程的堆栈信息并打印；
// 发送 SIGCONT 信号，恢复线程运行。
// 但死锁时，你的 ./test 中两个线程（t1、t2）都阻塞在 pthread_mutex_lock（互斥锁锁定）上，处于 
// 内核态不可中断阻塞（等待锁资源），会直接忽略 SIGSTOP 信号 —— 导致 pstack 第一步就失败，最终报错「Input/output error」。
// 所以通过gdb -p pid的方式来进行可以了


// 总结
// 死锁场景下，pstack 必然失效，无需浪费时间尝试；
// gdb -p <pid> 是定位死锁的唯一可靠工具，核心用 info threads 和 thread apply all bt；
// 修复死锁的关键是打破循环等待（统一锁顺序）或打破持有并等待（std::lock）；
// 后续调试优先用 gdb，避免再混淆父进程（如 42676 是 bash，不是 test）。



// $ pstack 87746
// Thread 3 (Thread 0x7f60a610a700 (LWP 87747)):
// #0  0x0000003720e0da1d in __lll_lock_wait () from /lib64/libpthread.so.0
// #1  0x0000003720e093ca in _L_lock_829 () from /lib64/libpthread.so.0
// #2  0x0000003720e09298 in pthread_mutex_lock () from /lib64/libpthread.so.0
// #3  0x0000000000400725 in threadA_proc ()
// #4  0x0000003720e07893 in start_thread () from /lib64/libpthread.so.0
// #5  0x00000037206f4bfd in clone () from /lib64/libc.so.6
// Thread 2 (Thread 0x7f60a5709700 (LWP 87748)):
// #0  0x0000003720e0da1d in __lll_lock_wait () from /lib64/libpthread.so.0
// #1  0x0000003720e093ca in _L_lock_829 () from /lib64/libpthread.so.0
// #2  0x0000003720e09298 in pthread_mutex_lock () from /lib64/libpthread.so.0
// #3  0x0000000000400792 in threadB_proc ()
// #4  0x0000003720e07893 in start_thread () from /lib64/libpthread.so.0
// #5  0x00000037206f4bfd in clone () from /lib64/libc.so.6
// Thread 1 (Thread 0x7f60a610c700 (LWP 87746)):
// #0  0x0000003720e080e5 in pthread_join () from /lib64/libpthread.so.0
// #1  0x0000000000400806 in main ()

// ....

// $ pstack 87746
// Thread 3 (Thread 0x7f60a610a700 (LWP 87747)):
// #0  0x0000003720e0da1d in __lll_lock_wait () from /lib64/libpthread.so.0
// #1  0x0000003720e093ca in _L_lock_829 () from /lib64/libpthread.so.0
// #2  0x0000003720e09298 in pthread_mutex_lock () from /lib64/libpthread.so.0
// #3  0x0000000000400725 in threadA_proc ()
// #4  0x0000003720e07893 in start_thread () from /lib64/libpthread.so.0
// #5  0x00000037206f4bfd in clone () from /lib64/libc.so.6
// Thread 2 (Thread 0x7f60a5709700 (LWP 87748)):
// #0  0x0000003720e0da1d in __lll_lock_wait () from /lib64/libpthread.so.0
// #1  0x0000003720e093ca in _L_lock_829 () from /lib64/libpthread.so.0
// #2  0x0000003720e09298 in pthread_mutex_lock () from /lib64/libpthread.so.0
// #3  0x0000000000400792 in threadB_proc ()
// #4  0x0000003720e07893 in start_thread () from /lib64/libpthread.so.0
// #5  0x00000037206f4bfd in clone () from /lib64/libc.so.6
// Thread 1 (Thread 0x7f60a610c700 (LWP 87746)):
// #0  0x0000003720e080e5 in pthread_join () from /lib64/libpthread.so.0
// #1  0x0000000000400806 in main ()

//发现都陷入了wait 死锁了


//破坏掉其中一个条件就可以了 解决死锁

//1.加锁顺序一致 让线程t1和线程t2都按照先加锁mutex1再加锁mutex2的顺序来加锁
//线程 B 函数，同线程 A 一样，先获取互斥锁 A，然后获取互斥锁 B
// void *threadB_proc(void *data)
// {
//     printf("thread B waiting get ResourceA \n");
//     pthread_mutex_lock(&mutex_A);
//     printf("thread B got ResourceA \n");
    
//     sleep(1);
    
//     printf("thread B waiting  get ResourceB \n");
//     pthread_mutex_lock(&mutex_B);
//     printf("thread B got ResourceB \n");
    
//     pthread_mutex_unlock(&mutex_B);
//     pthread_mutex_unlock(&mutex_A);
//     return (void *)0;
// }



//各自锁

//互斥 、 自旋
//互斥加锁失败释放CPU给其他线程
//自旋加锁失败进入忙等待CPU空转等待

//当互斥锁加锁失败释放CPU给其他线程是内核做的，这就涉及到了用户态到内核态的切换，然后切换线程，线程状态变更等，也就切换了上下文，对性能有一定的损耗
//上下文切换的耗时有人统计 大概 几十纳秒到几微妙之间，如果你锁住的代码执行时间比较短，那么可能上下文切换的时候都比你等锁的时间长
//所以如果确定被锁的临界资源 很快就能进入访问 就应该使用自旋锁 而不是互斥锁
//自旋锁是通过CPU提供的CAS函数，在用户态完成加锁解锁操作，不产生线程上下文切换
//一般的加锁步骤：查看锁状态，空闲则下一步-》把锁设置线程私有
//CAS则是合并成了一条硬件指令，形成原子指令

//单核CPU下 自旋锁发现锁没释放就循环检查，一直占用CPU 时间片到了 从运行变就绪
//此时内核调度下一个线程 仍然可能选到他 其他线程得不到执行 无法释放锁 他呢，因为一直得不到锁 一直自旋占用CPU 无法保证其他的线程得到执行
//而互斥 得不到锁就陷入阻塞切换其他线程了 互斥锁内部维护了一个等待队列   锁释放后就唤醒这个队列的线程



//读写锁
//读多写少 TODO...



//悲观锁 认为可能容易冲突 每次访问都上锁

//乐观锁 认为冲突少 修改完共享资源 再验证这段时间有没有冲突，没有其他线程在修改 就操作完成，有就放弃这次操作
//放弃后重试虽然成本大，但是如果冲突概率足够低 总体还是可以的

//乐观锁就是先改完了再说，不管三七二十一 乐观锁全程不加锁 所以也叫无锁编程

//git就是用到了乐观锁思想，先修改完 合并发现冲突再停止 重新修改 提交

//乐观锁和悲观锁可以理解成一种理解，并没有实际的锁载体，是一种编程思维方式 是一种策略

//如果确定冲突概率很低而且如果加锁 成本很大的情况下 才采用乐观锁 无锁编程



//开发中最常见的就是互斥锁了
//互斥 自旋 读写都属于悲观锁

//CAS不是乐观锁吗，为什么基于CAS实现的自旋锁是悲观锁？
//乐观锁先修改同步资源 再验证有没有冲突
//悲观锁是修改共享资源前，都先加锁 防止竞争
//自旋锁基于CAS+while循环 产生自旋效果 但自旋锁需要先拿到锁 所以属于悲观锁


// CAS 是乐观锁的核心实现方式（不是 “是不是”，而是 “乐观锁靠 CAS 落地”）；
// CAS 底层不需要软件锁（比如 std::mutex 那种用户态 / 内核态锁），
// 其原子性由 CPU 硬件指令直接保证—— 底层的 “锁” 是 CPU 硬件机制（总线锁 / 缓存锁），和软件层面的 “锁” 完全不是一个概念，不会造成线程阻塞。




