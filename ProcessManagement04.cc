/*
进程间通信的方式

由于每个进程的用户地址空间是独立的，一般不能互相访问

都不在一个房间，此时只能出门通信，门外就是内核，所以必须要经过内核

每个进程的虚拟内存空间彼此隔离 但是虚拟内存的1G 内核空间是共享的


一、管道

msy@msy-virtual-machine:~/OS-Knowledge-Notes$ ps ajx | grep bash
  11612   12988   12988   12988 pts/0      13454 Ss    1000   0:00 /bin/bash --init-file /home/msy/.vscode-server/cli/servers/Stable-385651c938df8a906869babee516bffd0ddb9829/server/out/vs/workbench/contrib/terminal/common/scripts/shellIntegration-bash.sh
  12988   13455   13454   12988 pts/0      13454 S+    1000   0:00 grep --color=auto bash
msy@msy-virtual-machine:~/OS-Knowledge-Notes$ 
这里的 | 就是管道 功能是把前一个命令的输出 作为后一个命令的输入 
管道的传输是单向的，想要互相通信 必须创建两个管道

管道的原理就是通过匿名管道+shell fork出子进程来进行的
 | 是 Shell 提供的 “用户层语法糖”，
 它封装了 pipe() + fork() + dup2()（文件描述符重定向）+ exec() 等一系列系统调用，最终实现 “前命令输出作为后命令输入” 的效果。

 我们模拟写一下一个程序 替代 |
// */
// #include <stdio.h>
// #include <sys/types.h>
// #include <unistd.h>
// #include <string.h>
// #include <sys/wait.h>
// #include <fcntl.h>
// #include <sys/stat.h>
// // 辅助函数：去除字符串前后的空格（增强鲁棒性）
// void trim_space(char *str) {
//     // 去掉开头空格
//     char *start = str;
//     while (*start == ' ' || *start == '\t') start++;
//     // 去掉结尾空格/换行符
//     char *end = start + strlen(start) - 1;
//     while (end > start && (*end == ' ' || *end == '\t' || *end == '\n')) end--;
//     // 截断字符串
//     *(end + 1) = '\0';
//     // 移动到原数组起始位置
//     memmove(str, start, strlen(start) + 1);
// }

// int main() {
//     char cmd[40];
//     printf("please input the cmd:\n");
//     // example: ps ajx | grep a

//     // 1. 读取用户输入（修正fgets后处理换行符的语法）
//     fgets(cmd, sizeof(cmd), stdin);
//     // 修正：正确去除fgets读取的换行符
//     size_t newline_pos = strcspn(cmd, "\n");
//     if (cmd[newline_pos] == '\n') {
//         cmd[newline_pos] = '\0'; // 去掉换行符
//     }

//     // 2. 检查是否包含管道符 |（修正perror为fprintf）
//     char* ptr = strchr(cmd, '|');
//     if (ptr == NULL) {
//         // 业务逻辑错误：用fprintf打印，不调用perror
//         fprintf(stderr, "your input is no | asci\n");
//         return -1;
//     }

//     // 3. 拆分管道前后的命令（初始化数组，避免垃圾值）
//     char cmd1[20] = {0}, cmd2[20] = {0};
//     int cmd1_len = ptr - cmd;  // 管道左侧命令长度
//     // 提取 cmd1 并去空格
//     snprintf(cmd1, sizeof(cmd1), "%.*s", cmd1_len, cmd);
//     trim_space(cmd1);
//     // 提取 cmd2 并去空格（跳过 | 后的空格）
//     snprintf(cmd2, sizeof(cmd2), "%s", ptr + 1);
//     trim_space(cmd2);

//     printf("拆分结果：cmd1 = %s, cmd2 = %s\n", cmd1, cmd2);

//     // 4. 创建管道（修正perror的换行符）
//     int pipefd[2];
//     int n = pipe(pipefd);
//     if (n == -1) {
//         perror("pipe fail"); // perror参数不加\n（perror自带换行）
//         return -1;
//     }

//     // 5. 创建子进程执行cmd1（管道左侧）
//     pid_t left_process_id = fork();
//     if (left_process_id == -1) {
//         perror("fork fail");
//         return -1;
//     }
//     if (left_process_id == 0) {
//         // 子进程1：执行cmd1，输出重定向到管道写端
//         close(pipefd[0]); // 关闭读端
//         dup2(pipefd[1], STDOUT_FILENO); // 标准输出重定向到管道写端
//         close(pipefd[1]); // 重定向后关闭原写端

//         // 修正：拆分cmd1为参数数组（execvp必须传参数数组）
//         char *arg1[] = {strtok(cmd1, " "), strtok(NULL, " "), NULL};
//         execvp(arg1[0], arg1); // 执行cmd1
//         perror("execvp cmd1 failed"); // 执行失败才会走到这里
//         return -1;
//     }

//     // 6. 创建子进程执行cmd2（管道右侧）
//     pid_t right_process_id = fork();
//     if (right_process_id == -1) {
//         perror("fork fail");
//         return -1;
//     }
//     if (right_process_id == 0) {
//         // 子进程2：执行cmd2，输入重定向到管道读端
//         close(pipefd[1]); // 关闭写端
//         dup2(pipefd[0], STDIN_FILENO); // 标准输入重定向到管道读端
//         close(pipefd[0]); // 重定向后关闭原读端

//         // 修正：拆分cmd2为参数数组
//         char *arg2[] = {strtok(cmd2, " "), strtok(NULL, " "), NULL};

//         int fd = open("./1.log",O_RDWR| O_CREAT,0666);
//         dup2(fd,STDOUT_FILENO);
//         execvp(arg2[0], arg2); // 执行cmd2
//         perror("execvp cmd2 failed");
//         return -1;
//     }

//     // 7. 主进程：关闭管道，等待子进程退出
//     close(pipefd[0]);
//     close(pipefd[1]);
//     waitpid(left_process_id, NULL, 0);
//     waitpid(right_process_id, NULL, 0);

//     return 0;
// }
// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ cat 1.log 
//       1     935     935     935 ?             -1 Ss     113   0:00 /usr/sbin/kerneloops --test
//   12988   16179   16179   12988 pts/0      16179 S+    1000   0:00 ./test
//   16179   16196   16179   12988 pts/0      16179 S+    1000   0:00 grep test
// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ 
// //最终结果由第二个execvp打印出来 我又重定向到了1.log里面


//////////////////////////

/*
管道分为匿名管道和命名管道

匿名管道：pipe函数返回两个文件描述符，一个读端 一个写端 这个匿名管道是特殊的文件只存在内存 不存在文件系统
所谓管道就是内核里的一段缓存， 子进程可以复制父进程的文件描述符 此时两个人就可以通信了

命名管道 mkfifo myPipe
$ echo "hello" > myPipe  // 将数据写进管道
                         // 停住了 ...
只有被读走才能继续
$ cat < myPipe  // 读取管道里的数据
hello

管道效率低 不适合频繁通信，
匿名只能父子 命名可以所有
不支持lseek定位操作，数据都在内核缓存 先进先出 从内核拿

匿名管道由 pipe() 系统调用创建后，内核会在物理内存中分配一块连续的内存区域（通常是环形队列，默认大小约 64KB，可通过 fcntl 调整），这块区域的逻辑归属是内核空间，而非任何进程的用户空间。

1. 内核空间是 “进程共享区”
Linux 系统中，每个进程的用户空间是完全隔离的（进程 A 不能直接读写进程 B 的用户空间内存，避免越权访问）；而内核空间是所有进程都能间接访问的公共区域（通过系统调用）。
匿名管道的核心目的是 “进程间通信”（比如 cmd1 | cmd2 中两个子进程的通信），如果缓冲区放在某个进程的用户空间：
其他进程无法直接访问（隔离性限制）；
若进程退出，用户空间内存会被回收，管道会直接失效。
而放在内核空间：
所有进程都能通过 read()/write() 系统调用间接操作这块内存；
管道的生命周期由内核管理（只有所有读 / 写端都关闭，内核才回收缓冲区），不受单个进程退出的影响。
2. 内核需负责管道的读写控制
匿名管道的读写规则（阻塞 / 非阻塞、数据同步、SIGPIPE 信号触发等），都需要内核主动介入管理：
比如判断管道是否有数据、是否有空闲空间；
阻塞 / 唤醒等待的进程；
检测 “读端关闭后写操作” 并发送信号。
如果缓冲区在用户空间，内核无法直接控制这些逻辑，也就无法保证管道的安全和有序通信。


进程的用户空间和内核空间是隔离的 —— 用户进程不能直接通过指针读写内核空间内存，必须通过 系统调用（read()/write()）让内核代为操作，流程如下：

进程调用 read(fd, buf, count)：传入管道的读端 fd（由 pipe() 返回）和用户空间的缓冲区 buf；
内核切换到内核态，检查管道缓冲区是否有数据；
若有数据，内核将内核空间的管道数据复制到用户进程的 buf（用户空间）；
内核态切换回用户态，返回读取的字节数。

关键：数据会经历 “用户空间 → 内核空间 → 用户空间” 的复制（由内核负责），进程始终不能直接触碰管道的内核缓冲区，保证了通信的安全性和有序性。




一、命名管道（FIFO）与匿名管道的核心共性（存储 & 内核空间）
核心结论：命名管道的 “数据存储” 逻辑和匿名管道完全一致 —— 数据缓冲区仍在内存中，且位于内核空间。
两者的核心共性（与存储、内核相关）：
数据缓冲区：均是内核在物理内存中分配的环形队列（默认 64KB，可通过 fcntl 调整），数据从不落地磁盘；
逻辑归属：缓冲区均属于内核空间，用户进程无法直接访问，必须通过 read()/write() 系统调用间接操作；
读写机制：均遵循 “半双工、面向字节流、阻塞 / 非阻塞规则”（比如读端阻塞等数据、写端关闭后读返回 EOF 等）；
数据生命周期：数据仅在内存中存在，读取后会从缓冲区移除，所有读 / 写端关闭后，内核回收缓冲区（数据丢失）。
二、命名管道与匿名管道的关键差异（非存储相关）
两者的区别不在于 “数据存哪里、是否在 kernel 空间”，而在于 **“如何标识管道、谁能通信、如何创建”**，具体对比：
对比维度	匿名管道（Anonymous Pipe）	命名管道（Named Pipe/FIFO）
通信对象	仅支持 “有血缘关系” 的进程（父子、兄弟，通过 fork 继承 fd）	支持任意进程（无血缘关系也可，只要知道管道的文件路径）
标识方式	无文件系统入口，仅通过 pipe() 返回的 fd 标识	有文件系统中的 “文件名”（如 /tmp/myfifo），通过路径打开
创建方式	系统调用 pipe(int pipefd[2])	命令 mkfifo 路径 或系统调用 mkfifo(const char *pathname, mode_t mode)
生命周期	随 “所有 fd 关闭” 而消亡（内核回收缓冲区）	分为两步：① 缓冲区随所有 fd 关闭而回收（数据消失）；② 管道的 “文件名” 需手动 rm 删除（否则文件系统中仍存在，可再次打开使用）
文件系统表现	不占用文件系统 inode（无可见文件名）	占用文件系统 inode（ls 可看到，类型为 p，如 prw-r--r-- 1 root root 0 Aug 20 10:00 myfifo），但仅为 “标识”，不存数据
关键澄清：命名管道的 “文件名” 不是数据存储
命名管道的 “文件名”（如 /tmp/myfifo）仅存在于文件系统中（是一个目录项 + inode），仅用于进程定位和打开管道，不存储任何管道数据：
进程通过 open("/tmp/myfifo", O_RDONLY) 打开管道时，内核会找到对应的内核缓冲区，返回 fd；
即使管道的 “文件名” 存在，若没有进程打开（无 fd 关联），内核也不会分配缓冲区；
删除 “文件名”（rm /tmp/myfifo）不会影响已打开的管道（fd 仍有效，进程可继续读写），仅后续无法再通过该路径打开。
三、第二个问题：管道频繁交互 ≈ 频繁 read/write（本质一致，但有开销差异）
核心结论：管道的 “频繁交互” 本质就是 “频繁调用 read ()/write ()”—— 两者在行为上完全等价，但需注意 “频繁调用的开销”。
1. 为什么本质一致？
管道是 “面向字节流的 IPC 机制”，进程间的任何数据交互都必须通过 read()（读数据）和 write()（写数据）完成：
所谓 “频繁交互”（比如进程 A 每秒给进程 B 发 1000 条小数据），底层就是进程 A 每秒调用 1000 次 write()，进程 B 每秒调用 1000 次 read()；
没有其他 “交互方式” 能绕过 read()/write()—— 管道的内核缓冲区只能通过这两个系统调用操作。
2. 关键区别：“频繁交互” 的核心问题是 “系统调用开销”
虽然 “频繁交互”=“频繁 read/write”，但需注意：每次 read ()/write () 都是系统调用，会触发 “用户态→内核态” 切换，且数据需在 “用户空间→内核空间” 拷贝—— 这是主要开销来源。
场景 1：一次性发送 1024 字节（1 次 write (1024)）：1 次系统调用、1 次数据拷贝；
场景 2：分 1024 次发送（每次 1 字节，1024 次 write (1)）：1024 次系统调用、1024 次数据拷贝；
两者最终传递的数据量相同，但场景 2 的开销远大于场景 1（系统调用切换的开销比数据拷贝更显著）。
3. 优化方向：减少 read/write 调用次数
如果需要 “频繁交互” 且追求性能，核心是减少系统调用次数，而非避免 read/write：
写端：在用户空间用缓冲区缓存数据，积累到一定大小（如 4KB）再调用一次 write () 批量写入；
读端：一次 read () 尽可能读取更多数据（如设置较大的用户缓冲区，比如 8KB），减少调用次数。
比如：进程 A 需频繁发送小日志，可先把日志缓存到 char buf[4096]，满了再 write ()，而非每条日志都调用一次 write ()。
总结
命名管道与匿名管道的核心存储逻辑一致：数据均在内存的内核空间缓冲区，仅标识方式、通信对象等不同；
管道频繁交互的本质就是频繁 read/write，行为上无区别，但需注意系统调用开销 —— 优化核心是 “批量读写” 减少调用次数；
关键误区：命名管道的 “文件名” 不存数据，仅用于定位管道，数据仍在内存内核空间，与匿名管道一致。





/////////消息队列


管道效率低 不适合频繁交换数据 一端要阻塞等待另一端读取 或者写数据 会阻塞卡住 本质就是read write

消息队列可以解决
A进程把数据放好就可以走了，不用等B进程来拿

消息队列是保存在内核中的消息链表
消息队列生命周期随内核，没有释放消息队列或没有关闭操作系统 ，消息队列会一直存在
匿名管道则是随进程的结束而销毁

消息队列缺点：通信不及时，消息体的大小有限制
消息队列不适合大数据的传输，因为内核中 每个消息体都有一个最大长度限制
且消息体和队列大小长度都由宏定义限制了 MSGMAX和MSGMNB

而且消息队列通信过程 存在用户态和内核态之间的数据拷贝开销


管道：数据是连续的字节流，接收方无法区分 “一条数据” 和 “多条数据”（比如发送方分 10 次写 1 字节，接收方一次读 10 字节，无法知道原始拆分）；
消息队列：内核维护的是一个「消息链表」，每个消息是独立的 “数据块”，包含：
消息类型（整数，可用于过滤 / 优先级排序）；
消息长度（明确的边界）；
消息数据（自定义内容）。
接收方可以按 “类型” 读取消息（比如只接收类型 = 1 的消息），或按优先级顺序读取，无需关心发送方的写入次数。


对比维度	管道（匿名 / 命名）	                                   |         消息队列（System V IPC）
数据结构	内核环形缓冲区（字节流，无边界）	                    |        内核消息链表（每条消息有类型、长度、数据，有边界）
通信方式	半双工、流式传输（需应用层自行定义分隔符）	           |         半双工、消息级传输（内核帮你划分消息边界）
数据标识	匿名管道：fd；命名管道：文件路径	                  |          键值（key_t）+ 消息队列 ID（msgid）
通信对象	匿名：血缘进程；命名：任意进程	任意进程（只要知道消息队列的 key，且有访问权限）
消息优先级	无（按写入顺序读取）	                             |   有（可通过消息类型指定优先级，接收方按类型筛选）
数据持久化	无（所有 fd 关闭后内核回收数据）	                 |       有（进程退出后消息仍在，需手动删除队列）
系统调用	创建：pipe()/mkfifo()；读写：read()/write()	         |   创建：msgget()；写：msgsnd()；读：msgrcv()；删除：msgctl()
最大数据量限制	单条无限制（字节流），但受管道缓冲区大小限制（默认 64KB）|	单条消息大小有限制（默认通常 8KB，可通过内核参数调整），队列总消息数也有限制

和管道一样，消息队列的 “频繁交互”（比如进程 A 每秒给进程 B 发 1000 条数据），本质就是：
发送方：频繁调用 msgsnd() 发送消息；
接收方：频繁调用 msgrcv() 读取消息。
这和管道的 “频繁 read()/write()” 逻辑一致 ——核心开销都来自 “用户态→内核态” 切换和数据拷贝，两者的开销量级相近，但有细微差异：
管道：read()/write() 是 “字节级” 操作，开销更纯粹（仅拷贝字节）；
消息队列：msgsnd()/msgrcv() 是 “消息级” 操作，内核需额外维护消息的类型、长度等元数据，且需按类型筛选消息，单次系统调用的开销略高于管道。




///////////////////
消息队列实现以下：
1.创建队列 2.发送消息 3.接收消息 4.控制/删除队列

*/
// #include <stdio.h>
// #include <unistd.h>
// #include <sys/msg.h>
// #include <sys/ipc.h>
// #include <errno.h>
// #include <string.h>
// #include <sys/types.h>

// //自定义消息结构
// typedef struct{
//     long msg_type;
//     char msg_text[1024];
// }MsgBuf;

// int main(){
//     //1.先随机生成一个key
//     key_t key = ftok("./test.cc",'a');//多个进程通过这个生成唯一 避免冲突
//     //2.根据Key生成一个消息队列的唯一id 标识哪个队列
//     int n = msgget(key,IPC_CREAT | 0666);
//     // IPC_CREAT | 0666：若队列不存在则创建，权限为 666（所有用户可读可写）；
//     // IPC_CREAT | IPC_EXCL | 0666：若队列已存在则报错（避免重复创建）。
//     if(n == -1){
//         printf("msgget fail\n");
//         return -1;
//     }
//     //3.发送消息
//     MsgBuf msg1;
//     sprintf(msg1.msg_text,"i am  a test message\n");
//     msg1.msg_type = 1;
//     msgsnd(n, (void *)&msg1, sizeof(msg1.msg_text), 0);
//     printf("发送了数据..\n");
//     // 参数 1：msqid
//     // msgget() 返回的消息队列 ID。
//     // 参数 2：msgp
//     // 指向自定义消息结构体的指针（如 MsgBuf*）。
//     // 参数 3：msgsz
//     // 消息「数据段」的长度（不含 msg_type），如 sizeof(msg_buf.msg_text)。
//     // 参数 4：msgflg
//     // 发送规则：
//     // 0：阻塞模式（队列满时等待）；
//     // IPC_NOWAIT：非阻塞模式（队列满时直接返回 -1，报错 EAGAIN）。
//     // 返回值：成功返回 0，失败返回 -1。

//     //4.接收消息
//     MsgBuf msg2;
//     ssize_t x = msgrcv(n,(void*)&msg2,sizeof(msg2.msg_text),0,0);
//     // 参数 1-3：同 msgsnd()（msgid、消息结构体指针、数据段长度）。
//     // 参数 4：msgtyp（核心！消息类型筛选）：
//     // 0：读取队列中第一条消息（不区分类型）；
//     // >0：读取队列中类型等于 msgtyp 的第一条消息；
//     // <0：读取队列中类型 ≤ |msgtyp| 的最小类型消息（用于优先级）。
//     printf("接收到了数据：\n");
//     printf("msg2 .msg_test: %s\n msg2 .msg_type: %ld\n",msg2.msg_text,msg2.msg_type);

// }
// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ gcc ProcessManagement04.cc -o test
// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ ./test 
// 发送了数据..
// 接收到了数据：
// msg2 .msg_test: i am  a test message

//  msg2 .msg_type: 1
// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ 










/////////////////////////共享内存

// 直接解决了用户态与内核态的消息拷贝问题

//共享内存机制：每个进程都拿出自己的一块虚拟地址空间来，映射到相同的物理内存中，这个进程写入的 另一个进程访问解引用内存也能看到
//没有了内核参与 直接访问物理内存 虽然进程独立 但这个机制也让进程间 互相开了一个窗

//但是存在问题：多个进程同时修改一块内存，此时产生了竞争问题，数据不安全 被覆盖
//所以共享内存没有数据安全同步问题，需要信号量

//信号量是一个整数计数器 用来实现进程的同步与互斥 不是用来缓存进程通信数据

//P操作 信号量-1 如果信号量<0代表资源被占用 进程需要阻塞等待
//V操作 信号量+1 如果信号量<=0 说明当前有阻塞的进程，去唤醒 如果信号量>0 表示没有阻塞的进程

// P是进入前 V是出来后

//如果想要两个进程访问同一个数据
//信号量初始值1
//A先进入 1-1 = 0; 此时B也想访问 0-1 = -1,陷入阻塞等待
//A执行完毕，-1+1 = 0;此时代表有阻塞进程，唤醒B
//B执行，B执行完 0+1 = 1，继续恢复成1

//信号量设置成1 代表是互斥信号量，保证共享内存任何时刻只有一个能访问 互斥信号量
//如果设置0 可以同来写作，比如A生产 B消费 A先生产B才能消费 有前后顺序的话 就0 同步信号量



///////////////////////////////信号
// 刚才说的是正常情况下的，有一些异常工作情况下 需要信号来通信

// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ kill -l
//  1) SIGHUP       2) SIGINT       3) SIGQUIT      4) SIGILL       5) SIGTRAP
//  6) SIGABRT      7) SIGBUS       8) SIGFPE       9) SIGKILL     10) SIGUSR1
// 11) SIGSEGV     12) SIGUSR2     13) SIGPIPE     14) SIGALRM     15) SIGTERM
// 16) SIGSTKFLT   17) SIGCHLD     18) SIGCONT     19) SIGSTOP     20) SIGTSTP
// 21) SIGTTIN     22) SIGTTOU     23) SIGURG      24) SIGXCPU     25) SIGXFSZ
// 26) SIGVTALRM   27) SIGPROF     28) SIGWINCH    29) SIGIO       30) SIGPWR
// 31) SIGSYS      34) SIGRTMIN    35) SIGRTMIN+1  36) SIGRTMIN+2  37) SIGRTMIN+3
// 38) SIGRTMIN+4  39) SIGRTMIN+5  40) SIGRTMIN+6  41) SIGRTMIN+7  42) SIGRTMIN+8
// 43) SIGRTMIN+9  44) SIGRTMIN+10 45) SIGRTMIN+11 46) SIGRTMIN+12 47) SIGRTMIN+13
// 48) SIGRTMIN+14 49) SIGRTMIN+15 50) SIGRTMAX-14 51) SIGRTMAX-13 52) SIGRTMAX-12
// 53) SIGRTMAX-11 54) SIGRTMAX-10 55) SIGRTMAX-9  56) SIGRTMAX-8  57) SIGRTMAX-7
// 58) SIGRTMAX-6  59) SIGRTMAX-5  60) SIGRTMAX-4  61) SIGRTMAX-3  62) SIGRTMAX-2
// 63) SIGRTMAX-1  64) SIGRTMAX
// msy@msy-virtual-machine:~/OS-Knowledge-Notes$ 

// 一共64个信号

// ctlr+c SIGINT 终止  2号
// ctrl+z SIGTSTP 停止 20号

// kill -9 pid可以给进程发信号 立即结束该进程

//信号是异步通信机制，任何适合都可以发送 一旦信号有了 可以执行：
// 默认操作（Linux规定好的）、捕捉信号（自定义的）、忽略信号
//SIGKILL 9号和SIGSTOP 19号 无法忽略和捕捉 这是中断和结束的意思

// 19号是暂停 不被CPU调度 但是还在内存中


// 总结： 管道是特殊文件 存在于内存 内核 没有文件系统 是单向的，双向需要建立两个通道
        // 匿名只能父子，命名突破了父子 
        // 写入的数据都是缓存在内核









//////////////////Socket

// 跨网络进程网络通信

// 网络socket省略... TODO...

// 本地socket AF_LOCAL SOCK_STREAM
        //   AF_LOCAL SOCK_DRGAM
// 本地socket不需要bind地址端口 只需要bind一个本地文件
