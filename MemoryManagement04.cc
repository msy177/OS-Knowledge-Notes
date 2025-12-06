/*



task struct 结构体

虚拟内存就是结构体内的数据
*/

//源码
/*
 * Linux内核中描述进程/线程的核心结构体（PCB：进程控制块）
 * 每个进程/线程在内核中都对应一个task_struct实例，包含其运行状态、资源关联、调度属性、亲缘关系等所有核心信息
 * 注：Linux中无严格"线程"概念，线程是共享地址空间的轻量级进程（CLONE_VM标志创建）
 */

struct task_struct {
    // ========================= 1. 基础状态与调度核心 =========================
    volatile long state;	/* 进程运行状态：
                             * -1: TASK_UNINTERRUPTIBLE（不可中断睡眠，如等待IO）
                             *  0: TASK_RUNNING（就绪/运行中，在CPU上或等待调度）
                             * >0: TASK_INTERRUPTIBLE（可中断睡眠）/TASK_STOPPED（暂停）/TASK_ZOMBIE（僵尸）等
                             * volatile保证多CPU下状态可见性
                             */
    void *stack;           /* 进程内核栈指针：
                             * 每个进程有独立的内核栈（默认8K/16K），用户态栈在mm_struct中
                             * 内核态执行时使用此栈，中断/异常也会切换到该栈
                             */
    atomic_t usage;        /* 进程结构体的引用计数：
                             * 防止结构体在被引用时被释放，atomic_t保证原子操作
                             */
    unsigned int flags;	/* 进程标志位（PER_PROCESS_FLAGS）：
                             * 如PF_EXITING（进程退出中）、PF_KTHREAD（内核线程）、PF_SUPERPRIV（有超级权限）等
                             */
    unsigned int ptrace;   /* ptrace调试标志：
                             * 记录是否被调试器跟踪（如gdb），以及跟踪的类型/权限
                             */

    int lock_depth;		/* BKL（大内核锁）的嵌套深度：
                             * 传统大内核锁的兼容字段，现代内核已逐步淘汰BKL
                             */

#ifdef CONFIG_SMP          // 仅启用对称多处理（SMP）时编译
#ifdef __ARCH_WANT_UNLOCKED_CTXSW
    int oncpu;             /* 进程当前绑定的CPU编号：
                             * 优化上下文切换，避免跨CPU调度的开销
                             */
#endif
#endif

    // 调度优先级相关
    int prio, static_prio, normal_prio; /* 调度优先级：
                                         * prio: 动态优先级（调度器实际使用，可被动态调整）
                                         * static_prio: 静态优先级（用户设置，如nice值，范围100-139）
                                         * normal_prio: 常规优先级（由static_prio和调度策略计算）
                                         */
    unsigned int rt_priority;          /* 实时优先级：
                                         * 仅对SCHED_FIFO/SCHED_RR实时调度策略有效，范围0-99（值越大优先级越高）
                                         */
    const struct sched_class *sched_class; /* 进程所属的调度类：
                                             * 指向调度器类（如CFS普通调度类、RT实时调度类、IDLE空闲调度类）
                                             * 调度器通过此指针调用对应类的调度函数
                                             */
    struct sched_entity se;             /* CFS调度实体：
                                         * 普通进程的调度上下文，包含vruntime（虚拟运行时间）等CFS核心字段
                                         */
    struct sched_rt_entity rt;          /* 实时调度实体：
                                         * 实时进程的调度上下文，包含实时优先级、时间片等
                                         */

#ifdef CONFIG_PREEMPT_NOTIFIERS        // 启用抢占通知机制时编译
    /* 抢占通知链表头：注册的preempt_notifier回调会在进程被抢占/恢复时触发 */
    struct hlist_head preempt_notifiers;
#endif

    /*
     * FPU使用计数器：统计连续上下文切换中FPU（浮点单元）的使用次数
     * 超过阈值时关闭"惰性FPU保存"（避免频繁切换FPU上下文），256次后溢出重置（适配短时使用FPU的场景）
     */
    unsigned char fpu_counter;
    s8 oomkilladj; /* OOM（内存不足）杀死优先级调整值：
                     * 负数表示更难被OOM杀死，正数更容易被杀死，bit位偏移方式计算最终分数
                     */
#ifdef CONFIG_BLK_DEV_IO_TRACE        // 启用块设备IO跟踪时编译
    unsigned int btrace_seq;          /* 块IO跟踪的序列号：标记IO事件的顺序 */
#endif

    unsigned int policy;              /* 调度策略：
                                         * SCHED_NORMAL（普通CFS）、SCHED_FIFO（实时先进先出）、SCHED_RR（实时时间片轮转）等
                                         */
    cpumask_t cpus_allowed;           /* 进程允许运行的CPU掩码：
                                         * cpumask_t是CPU集合的高效表示，限制进程只能在掩码内的CPU上调度
                                         */

#ifdef CONFIG_PREEMPT_RCU             // 启用抢占式RCU时编译
    int rcu_read_lock_nesting;        /* RCU读锁嵌套深度：防止嵌套读锁时误触发RCU调度 */
    int rcu_flipctr_idx;              /* RCU翻转计数器索引：用于RCU Grace Period检测 */
#endif /* #ifdef CONFIG_PREEMPT_RCU */

#if defined(CONFIG_SCHEDSTATS) || defined(CONFIG_TASK_DELAY_ACCT)
    struct sched_info sched_info;     /* 调度统计信息：
                                         * 包含进程等待运行的时间、调度次数、CPU运行时间等统计数据
                                         */
#endif

    struct list_head tasks;           /* 全局进程链表节点：
                                         * 所有进程通过此节点挂载到全局task_list链表，遍历所有进程时使用
                                         */

    // ========================= 2. 内存管理相关 =========================
    struct mm_struct *mm, *active_mm; /* 地址空间指针：
                                         * mm: 进程的用户地址空间（mm_struct包含页表、虚拟内存区域等）
                                         * active_mm: 内核线程无用户地址空间，借用的活跃地址空间
                                         * 普通进程mm=active_mm，内核线程mm=NULL、active_mm指向借用的mm
                                         */

    // ========================= 3. 进程执行与退出 =========================
    struct linux_binfmt *binfmt;      /* 进程加载的可执行文件格式：
                                         * 指向ELF/Script等二进制格式的处理结构体，用于解析可执行文件
                                         */
    int exit_state;                   /* 退出状态：标记进程是否处于退出中（EXIT_ZOMBIE/EXIT_DEAD） */
    int exit_code, exit_signal;       /* 退出码和退出信号：
                                         * exit_code: 进程退出的返回值（如exit(0)的0）
                                         * exit_signal: 进程退出时发送给父进程的信号（默认SIGCHLD）
                                         */
    int pdeath_signal;  /* 父进程退出时发送给当前进程的信号：
                           * 用于监控父进程存活，父进程死亡时触发（如daemon进程的保活）
                           */
    unsigned int personality;         /* 进程个性标志：
                                         * 兼容不同Unix系统的行为（如模拟BSD的系统调用语义）
                                         */
    unsigned did_exec:1;              /* 位字段：标记进程是否执行过execve系统调用（区分fork和exec） */
    pid_t pid;                        /* 进程ID：唯一标识进程（用户态可见的PID） */
    pid_t tgid;                       /* 线程组ID：
                                         * 主线程的tgid=pid，同一线程组的所有线程tgid相同（用户态看到的PID实际是tgid）
                                         */

#ifdef CONFIG_CC_STACKPROTECTOR      // 启用栈保护（-fstack-protector）时编译
    unsigned long stack_canary;       /* 栈保护金丝雀值：
                                         * 防止栈溢出攻击，函数入口时设置、返回时校验，篡改则触发崩溃
                                         */
#endif

    // ========================= 4. 亲缘关系 =========================
    /* 
     * 进程亲缘关系指针：
     * real_parent: 真正的父进程（创建当前进程的进程，如fork的调用者）
     * parent: 接收SIGCHLD信号的父进程（可能被ptrace修改，不同于real_parent）
     */
    struct task_struct *real_parent; 
    struct task_struct *parent;        
    /*
     * 子进程/兄弟进程链表：
     * children: 当前进程的所有子进程链表头
     * sibling: 当前进程在父进程children链表中的节点（兄弟进程链表）
     */
    struct list_head children;		
    struct list_head sibling;		
    struct task_struct *group_leader;	/* 线程组组长：
                                         * 线程组的主线程，所有线程共享tgid，group_leader指向主线程
                                         */

    /*
     * ptrace调试相关链表：
     * ptraced: 当前进程正在调试的进程链表头
     * ptrace_entry: 当前进程在父进程ptraced链表中的节点（被调试时挂载）
     */
    struct list_head ptraced;
    struct list_head ptrace_entry;

    /* PID哈希表节点：
     * PIDTYPE_MAX包含PIDTYPE_PID/PIDTYPE_TGID/PIDTYPE_PGID等，
     * 通过不同类型的PID快速查找进程（如通过tgid找线程组）
     */
    struct pid_link pids[PIDTYPE_MAX];
    struct list_head thread_group;    /* 线程组链表：同一线程组的所有线程挂载到此链表 */

    struct completion *vfork_done;		/* vfork()完成标志：
                                         * vfork创建的子进程执行exec/exit前，父进程阻塞在此完成量上
                                         */
    int __user *set_child_tid;		/* CLONE_CHILD_SETTID标志：子进程退出时设置的用户态tid指针 */
    int __user *clear_child_tid;		/* CLONE_CHILD_CLEARTID标志：子进程退出时清空的用户态tid指针 */

    // ========================= 5. 时间统计 =========================
    cputime_t utime, stime, utimescaled, stimescaled; /* CPU时间：
                                                         * utime: 用户态运行时间
                                                         * stime: 内核态运行时间
                                                         * utimescaled/stimescaled: 按CPU频率缩放后的时间（统计更精准）
                                                         */
    cputime_t gtime;                  /* 客态时间：虚拟化场景下，进程在虚拟机中运行的时间 */
    cputime_t prev_utime, prev_stime; /* 上一次统计的用户/内核态时间：用于增量统计 */
    unsigned long nvcsw, nivcsw;      /* 上下文切换计数：
                                         * nvcsw: 自愿上下文切换（如sleep主动放弃CPU）
                                         * nivcsw: 非自愿上下文切换（如时间片到被抢占）
                                         */
    struct timespec start_time; 		/* 进程启动时间（单调时间）：不受系统时间修改影响 */
    struct timespec real_start_time;	/* 进程启动时间（基于系统启动的时间）：受系统时间修改影响 */
    
    /* 内存缺页统计：
     * min_flt: 次缺页（内存页在交换区/文件，无需IO）
     * maj_flt: 主缺页（需要磁盘IO加载页）
     */
	unsigned long min_flt, maj_flt;

    /* 定时器相关：
     * it_prof_expires: 剖析定时器到期时间
     * it_virt_expires: 虚拟定时器到期时间
     * it_sched_expires: 调度器定时器到期时间（实时进程时间片）
     */
  	cputime_t it_prof_expires, it_virt_expires;
	unsigned long long it_sched_expires;
	struct list_head cpu_timers[3];   /* CPU定时器链表：PROF/VIRT/SCHED三类定时器 */

    // ========================= 6. 进程权限与凭证 =========================
	uid_t uid,euid,suid,fsuid;        /* 用户ID：
                                         * uid: 真实UID（进程创建者的UID）
                                         * euid: 有效UID（执行权限检查时使用，如setuid程序）
                                         * suid: 保存的UID（切换权限后恢复使用）
                                         * fsuid: 文件系统UID（访问文件时的权限检查）
                                         */
	gid_t gid,egid,sgid,fsgid;        /* 组ID：对应UID的组权限版本 */
	struct group_info *group_info;    /* 进程所属的所有组ID列表 */
	kernel_cap_t   cap_effective, cap_inheritable, cap_permitted, cap_bset; /* 能力集：
                                         * cap_effective: 进程当前有效的能力（如CAP_SYS_ADMIN）
                                         * cap_inheritable: 可继承的能力（exec时传递给子进程）
                                         * cap_permitted: 进程可使用的能力上限
                                         * cap_bset: 能力边界集（限制permitted的范围）
                                         */
	struct user_struct *user;         /* 指向用户全局数据：统计该用户的进程数、内存使用等 */
	unsigned securebits;              /* 安全标志：控制权限继承（如是否允许setuid） */
#ifdef CONFIG_KEYS                   // 启用密钥管理时编译
	unsigned char jit_keyring;	/* 默认密钥环：附加请求密钥的默认密钥环 */
	struct key *request_key_auth;	/* 请求密钥的授权信息 */
	struct key *thread_keyring;	/* 线程私有密钥环 */
#endif
	char comm[TASK_COMM_LEN]; /* 进程名：
                                 * 可执行文件名称（不含路径），长度TASK_COMM_LEN=16，通过ps/top可见
                                 * 需通过[gs]et_task_comm修改（加锁保护）
                                 */

    // ========================= 7. 文件系统与IO =========================
	int link_count, total_link_count; /* 符号链接计数：处理符号链接时的嵌套深度限制 */
#ifdef CONFIG_SYSVIPC                // 启用System V IPC时编译
	struct sysv_sem sysvsem;          /* System V信号量相关数据：记录进程持有的信号量 */
#endif
#ifdef CONFIG_DETECT_SOFTLOCKUP      // 启用软锁死检测时编译
	unsigned long last_switch_timestamp; /* 最后一次上下文切换时间戳：检测软锁死（进程长时间占用CPU） */
	unsigned long last_switch_count;  /* 最后一次上下文切换计数 */
#endif

/* CPU特定状态：x86架构下包含FPU、寄存器、调试寄存器等上下文 */
	struct thread_struct thread;
/* 文件系统上下文：包含当前工作目录、根目录、umask等 */
	struct fs_struct *fs;
/* 打开文件表：包含进程打开的所有文件描述符（file结构体指针数组） */
	struct files_struct *files;
/* 命名空间：包含PID/UTS/挂载/网络等命名空间，实现容器隔离 */
	struct nsproxy *nsproxy;

    // ========================= 8. 信号处理 =========================
	struct signal_struct *signal;     /* 信号共享结构体：线程组共享的信号状态（如未决信号） */
	struct sighand_struct *sighand;   /* 信号处理结构体：包含信号处理函数指针、信号掩码等 */

	sigset_t blocked, real_blocked;   /* 信号掩码：
                                         * blocked: 当前阻塞的信号集
                                         * real_blocked: 原始阻塞信号集（用于恢复）
                                         */
	sigset_t saved_sigmask;	        /* 保存的信号掩码：set_restore_sigmask()时恢复 */
	struct sigpending pending;        /* 未决信号队列：已发送但未处理的信号 */

	unsigned long sas_ss_sp;          /* 信号处理程序的栈指针：alternate signal stack */
	size_t sas_ss_size;               /* 信号栈大小 */
	int (*notifier)(void *priv);      /* 信号通知回调函数 */
	void *notifier_data;              /* 通知回调的私有数据 */
	sigset_t *notifier_mask;          /* 触发通知的信号掩码 */
#ifdef CONFIG_SECURITY              // 启用安全模块（如SELinux）时编译
	void *security;                   /* 安全模块私有数据：SELinux/AppArmor的上下文 */
#endif
	struct audit_context *audit_context; /* 审计上下文：记录系统调用的审计信息（如seccomp审计） */
#ifdef CONFIG_AUDITSYSCALL          // 启用系统调用审计时编译
	uid_t loginuid;                   /* 登录用户UID：审计时标记操作的用户 */
	unsigned int sessionid;           /* 会话ID：标记用户会话 */
#endif
	seccomp_t seccomp;                /* 安全计算模式：限制进程可调用的系统调用（沙箱） */

    // ========================= 9. 执行跟踪与计数 =========================
    u32 parent_exec_id;               /* 父进程exec ID：跟踪父进程的execve调用 */
    u32 self_exec_id;                 /* 自身exec ID：标记当前进程的execve调用 */
/* 资源分配锁：保护mm/files/fs/tty/keyrings等资源的分配/释放 */
	spinlock_t alloc_lock;

	/* PI（优先级继承）数据保护锁：保护PI相关结构体的并发访问 */
	spinlock_t pi_lock;

#ifdef CONFIG_RT_MUTEXES             // 启用实时互斥体时编译
	/* PI等待者链表：阻塞在当前进程持有的实时互斥体上的等待者 */
	struct plist_head pi_waiters;
	/* PI死锁检测：当前进程阻塞的PI等待者 */
	struct rt_mutex_waiter *pi_blocked_on;
#endif

#ifdef CONFIG_DEBUG_MUTEXES          // 启用mutex调试时编译
	/* mutex死锁检测：当前进程阻塞的mutex等待者 */
	struct mutex_waiter *blocked_on;
#endif

#ifdef CONFIG_TRACE_IRQFLAGS        // 启用IRQ标志跟踪时编译
	unsigned int irq_events;          /* IRQ事件计数：中断开启/关闭的次数 */
	int hardirqs_enabled;             /* 硬中断是否启用 */
	unsigned long hardirq_enable_ip;  /* 硬中断开启的指令地址 */
	unsigned int hardirq_enable_event;/* 硬中断开启的事件ID */
	unsigned long hardirq_disable_ip; /* 硬中断关闭的指令地址 */
	unsigned int hardirq_disable_event;/* 硬中断关闭的事件ID */
	int softirqs_enabled;             /* 软中断是否启用 */
	unsigned long softirq_disable_ip; /* 软中断关闭的指令地址 */
	unsigned int softirq_disable_event;/* 软中断关闭的事件ID */
	unsigned long softirq_enable_ip;  /* 软中断开启的指令地址 */
	unsigned int softirq_enable_event;/* 软中断开启的事件ID */
	int hardirq_context;              /* 是否处于硬中断上下文 */
	int softirq_context;              /* 是否处于软中断上下文 */
#endif

#ifdef CONFIG_LOCKDEP                // 启用锁依赖检测时编译
# define MAX_LOCK_DEPTH 48UL
	u64 curr_chain_key;               /* 当前锁链密钥：标记锁依赖链 */
	int lockdep_depth;                /* 锁嵌套深度 */
	unsigned int lockdep_recursion;   /* 锁递归计数 */
	struct held_lock held_locks[MAX_LOCK_DEPTH]; /* 持有的锁列表：检测死锁 */
#endif

    // ========================= 10. 文件系统杂项 =========================
/* 日志文件系统信息：ext3/ext4等日志文件系统的私有数据 */
	void *journal_info;

/* 块设备IO链表：堆叠块设备的bio请求链表 */
	struct bio *bio_list, **bio_tail;

/* VM状态：内存回收相关的状态（如页回收的扫描次数） */
	struct reclaim_state *reclaim_state;

/* 后备存储设备信息：标记进程IO对应的后备设备（如磁盘/内存） */
	struct backing_dev_info *backing_dev_info;

/* IO上下文：跟踪进程的IO模式，优化IO调度 */
	struct io_context *io_context;

	unsigned long ptrace_message;     /* ptrace消息：调试器与被调试进程间的通信数据 */
	siginfo_t *last_siginfo; /* 最后一个信号信息：ptrace调试时使用 */
	struct task_io_accounting ioac;   /* IO统计：进程的读/写字节数、IO操作次数等 */
#if defined(CONFIG_TASK_XACCT)       // 启用扩展记账时编译
	u64 acct_rss_mem1;	/* 累计RSS内存使用量 */
	u64 acct_vm_mem1;	/* 累计虚拟内存使用量 */
	cputime_t acct_timexpd;	/* 累计CPU时间（上次更新后） */
#endif

#ifdef CONFIG_CPUSETS                // 启用CPUSET时编译
	nodemask_t mems_allowed;          /* 允许使用的内存节点掩码：NUMA架构下限制内存节点 */
	int cpuset_mems_generation;       /* CPUSET内存节点生成号：检测内存节点配置变化 */
	int cpuset_mem_spread_rotor;     /* 内存分布轮转计数器：均衡内存分布 */
#endif

#ifdef CONFIG_CGROUPS                // 启用控制组时编译
	/* 控制组集合：进程所属的cgroup集合（资源限制/统计） */
	struct css_set *cgroups;
	/* cgroup链表节点：挂载到css_set的链表 */
	struct list_head cg_list;
#endif

#ifdef CONFIG_FUTEX                  // 启用FUTEX时编译
	struct robust_list_head __user *robust_list; /* 健壮链表：处理线程退出时的futex清理 */
#ifdef CONFIG_COMPAT                 // 启用32/64位兼容时编译
	struct compat_robust_list_head __user *compat_robust_list; /* 兼容版健壮链表 */
#endif
	struct list_head pi_state_list;   /* PI状态链表：futex的优先级继承状态 */
	struct futex_pi_state *pi_state_cache; /* PI状态缓存：减少内存分配开销 */
#endif

#ifdef CONFIG_NUMA                   // 启用NUMA架构时编译
	struct mempolicy *mempolicy;      /* 内存策略：NUMA架构下的内存分配策略（如本地节点优先） */
	short il_next;                    /* 内存节点迭代器：遍历内存节点时的索引 */
#endif

	atomic_t fs_excl;	/* 文件系统排他资源计数：标记是否持有文件系统排他锁 */
	struct rcu_head rcu;              /* RCU回收头：task_struct销毁时的RCU回调 */

	struct list_head	*scm_work_list; /* SCM（Unix域套接字）工作链表：处理套接字消息 */

/* splice系统调用的管道缓存：缓存最后使用的管道，优化splice性能 */
	struct pipe_inode_info *splice_pipe;

#ifdef	CONFIG_TASK_DELAY_ACCT        // 启用任务延迟统计时编译
	struct task_delay_info *delays;   /* 延迟统计：进程在IO/调度/交换等的延迟时间 */
#endif

#ifdef CONFIG_FAULT_INJECTION        // 启用故障注入时编译
	int make_it_fail;                 /* 故障注入标志：主动触发内存分配/IO等故障（测试用） */
#endif

	struct prop_local_single dirties; /* 脏页计数：进程产生的脏页数量 */

#ifdef CONFIG_LATENCYTOP             // 启用延迟跟踪时编译
	int latency_record_count;         /* 延迟记录计数 */
	struct latency_record latency_record[LT_SAVECOUNT]; /* 延迟记录：保存最长的几次延迟事件 */
#endif
};
*/








/*
 * Linux内核中描述进程**虚拟地址空间**的核心结构体（内存描述符）
 * 每个用户态进程对应一个mm_struct（内核线程无mm_struct，借用active_mm），包含：
 * 1. 虚拟内存区域（VMA）的管理（链表/红黑树）；
 * 2. 页表根指针（PGD）；
 * 3. 地址空间的基础参数（如mmap起始地址、用户态地址空间大小）；
 * 4. 内存使用统计（RSS/VM大小、高水位等）；
 * 5. 并发保护锁、引用计数等；
 * 注：mm_struct与task_struct是1:N关系（线程组共享同一个mm_struct）
 */
struct mm_struct {
    // ========================= 1. 虚拟内存区域（VMA）核心管理 =========================
    struct vm_area_struct * mmap;		/* VMA链表头：
                                         * 进程所有虚拟内存区域（VMA）通过此节点组成单向链表
                                         * 每个VMA对应一段连续的虚拟地址（如代码段、堆、mmap映射区）
                                         * 遍历所有VMA时使用（如内存回收、地址合法性检查）
                                         */
    struct rb_root mm_rb;               /* VMA红黑树根节点：
                                         * 红黑树组织VMA，用于快速查找指定虚拟地址对应的VMA（O(logN)）
                                         * 对比链表遍历（O(N)），红黑树是find_vma()的核心实现
                                         */
    struct vm_area_struct * mmap_cache;	/* VMA缓存：
                                         * 保存上一次find_vma()的结果，利用局部性原理加速地址查找
                                         * 进程连续访问同一地址区间时，直接命中缓存，避免红黑树遍历
                                         */

#ifdef CONFIG_MMU                      // 启用MMU（内存管理单元）时编译（几乎所有通用CPU都启用）
    /* 分配未映射虚拟地址的回调函数：
     * 用于mmap()系统调用时，为文件/匿名映射分配一段未使用的虚拟地址
     * 参数：filp（映射的文件）、addr（期望地址）、len（映射长度）、pgoff（文件偏移页号）、flags（映射标志）
     * 返回：分配到的虚拟地址起始值
     */
    unsigned long (*get_unmapped_area) (struct file *filp,
                unsigned long addr, unsigned long len,
                unsigned long pgoff, unsigned long flags);
    
    /* 释放虚拟地址区间的回调函数：
     * 对应get_unmapped_area，munmap()时释放地址区间的清理逻辑
     * 参数：mm（当前地址空间）、addr（要释放的地址起始值）
     */
    void (*unmap_area) (struct mm_struct *mm, unsigned long addr);
#endif

    // ========================= 2. 地址空间基础参数 =========================
    unsigned long mmap_base;		/* mmap映射区的起始地址：
                                         * 用户态mmap()系统调用的默认起始地址（64位默认0x7ffff7c00000附近）
                                         * 进程的匿名映射、文件映射默认从该地址向后分配
                                         */
    unsigned long task_size;		/* 用户态虚拟地址空间的总大小：
                                         * 32位系统：默认3GB（0x00000000~0xBFFFFFFF），剩余1GB给内核
                                         * 64位系统：受限于48位有效地址，通常为128TB（0x00007FFFFFFFFFFF）
                                         * 限制进程可访问的用户态地址上限
                                         */
    unsigned long cached_hole_size; 	/* 缓存的最大空闲地址洞大小：
                                         * 记录free_area_cache下方最大的连续空闲地址区间（"地址洞"）大小
                                         * 非0时表示存在可分配的大尺寸空闲区间，加速mmap地址分配
                                         */
    unsigned long free_area_cache;		/* 空闲地址洞缓存：
                                         * 指向第一个大小≥cached_hole_size的空闲地址洞起始地址
                                         * 用于快速分配大尺寸虚拟地址区间，避免遍历所有空闲区域
                                         */

    // ========================= 3. 页表相关 =========================
    pgd_t * pgd;                       /* 页全局目录（PGD）指针：
                                         * 指向进程页表的根节点（一级页表），是虚拟地址转物理地址的入口
                                         * 每个进程有独立的PGD，内核通过CR3寄存器切换进程页表
                                         */

    // ========================= 4. 引用计数 =========================
    atomic_t mm_users;			/* 地址空间的用户数：
                                         * 统计共享该mm_struct的线程数（线程组内线程共享，每新增线程+1）
                                         * 当mm_users=0时，才会触发mm_count的释放逻辑
                                         */
    atomic_t mm_count;			/* mm_struct结构体的引用计数：
                                         * 基础引用计数（mm_users计数为1时，mm_count至少为1）
                                         * 除线程外，其他内核模块（如ptrace、文件映射）也会持有引用
                                         * 当mm_count=0时，真正释放mm_struct及关联资源（页表、VMA等）
                                         */
    int map_count;				/* VMA的数量：
                                         * 进程当前存在的虚拟内存区域（VMA）总数
                                         * /proc/<pid>/maps的行数就是该值，上限由内核参数控制
                                         */

    // ========================= 5. 并发保护锁 =========================
    struct rw_semaphore mmap_sem;       /* VMA操作的读写信号量：
                                         * 读锁：遍历/查找VMA（如find_vma()），允许多个读并发
                                         * 写锁：创建/删除/修改VMA（如mmap()/munmap()），排他访问
                                         * 防止VMA操作时的并发冲突（如一边遍历VMA，一边删除VMA）
                                         */
    spinlock_t page_table_lock;		/* 页表及计数器保护自旋锁：
                                         * 保护页表（PGD/PUD/PMD/PTE）的修改，以及内存统计计数器（如rss_stat）
                                         * 自旋锁（轻量级），适用于短时间持有（如修改单个页表项）
                                         */

    // ========================= 6. 全局mm链表 =========================
    struct list_head mmlist;		/* 全局mm链表节点：
                                         * 所有mm_struct（含已交换的）挂载到init_mm.mmlist全局链表
                                         * 用于内核遍历所有进程的地址空间（如内存回收、OOM Killer）
                                         * 由mmlist_lock全局锁保护
                                         */

    // ========================= 7. 内存使用统计（高水位） =========================
    unsigned long hiwater_rss;	/* RSS（驻留集大小）高水位：
                                         * 进程生命周期内RSS的最大值（物理内存中实际占用的页数）
                                         * 用于监控进程内存使用峰值，OOM Killer会参考该值
                                         */
    unsigned long hiwater_vm;	/* 虚拟内存高水位：
                                         * 进程生命周期内虚拟内存（VM）的最大值
                                         * 包含已映射但未实际分配物理页的区域
                                         */

    // ========================= 8. 内存使用统计（细分类型） =========================
    unsigned long total_vm, locked_vm, shared_vm, exec_vm;
    /*
     * total_vm: 总虚拟内存页数（所有VMA的大小之和）
     * locked_vm: 被锁定的虚拟内存页数（mlock()锁定，无法被交换出内存）
     * shared_vm: 共享内存页数（如共享库、shm共享内存）
     * exec_vm: 可执行内存页数（代码段，如.text段）
     */
    unsigned long stack_vm, reserved_vm, def_flags, nr_ptes;
    /*
     * stack_vm: 栈内存页数（用户态栈，不包含内核栈）
     * reserved_vm: 保留内存页数（未实际分配，但预占地址空间）
     * def_flags: 新建VMA的默认标志（如VM_READ/VM_WRITE）
     * nr_ptes: 进程页表项（PTE）的数量（统计页表占用的内存）
     */

    // ========================= 9. 程序地址边界（ELF加载相关） =========================
    unsigned long start_code, end_code; /* 代码段地址边界：
                                         * start_code: 代码段（.text）起始虚拟地址
                                         * end_code: 代码段结束虚拟地址
                                         * 对应ELF文件的LOAD段中可执行的区间
                                         */
    unsigned long start_data, end_data; /* 数据段地址边界：
                                         * start_data: 数据段（.data）起始虚拟地址
                                         * end_data: 数据段结束虚拟地址
                                         * 包含已初始化的全局变量
                                         */
    unsigned long start_brk, brk;       /* 堆地址边界：
                                         * start_brk: 堆的初始起始地址（程序启动时的brk）
                                         * brk: 堆的当前结束地址（brk()/sbrk()系统调用修改该值）
                                         * 堆从start_brk向高地址扩展，直到brk
                                         */
    unsigned long start_stack;          /* 栈起始地址：
                                         * 用户态栈的起始地址（64位默认0x7fffffff0000附近）
                                         * 栈向低地址扩展（栈增长方向与堆相反）
                                         */
    unsigned long arg_start, arg_end;   /* 命令行参数地址边界：
                                         * arg_start: argv[]的起始地址
                                         * arg_end: argv[]的结束地址
                                         */
    unsigned long env_start, env_end;   /* 环境变量地址边界：
                                         * env_start: environ[]的起始地址
                                         * env_end: environ[]的结束地址
                                         * 环境变量位于命令行参数之后，栈之上
                                         */

    // ========================= 10. 辅助向量 =========================
    unsigned long saved_auxv[AT_VECTOR_SIZE]; /* 保存的辅助向量：
                                                 * 记录execve()时传递给进程的辅助向量（如AT_PHDR、AT_PAGESZ）
                                                 * /proc/<pid>/auxv 读取的就是该数组
                                                 */

    // ========================= 11. RSS统计 =========================
    /*
     * 细分的RSS统计结构体：保护方式依赖配置（page_table_lock或原子操作）
     * 包含匿名页、文件页、共享页等细分统计，替代早期单一的rss计数器
     */
    struct mm_rss_stat rss_stat;

    // ========================= 12. 二进制格式 =========================
    struct linux_binfmt *binfmt;        /* 进程加载的二进制格式：
                                         * 指向ELF/Script等二进制格式的处理结构体
                                         * 用于核心转储（coredump）、进程执行等逻辑
                                         */

    // ========================= 13. CPU掩码 =========================
    cpumask_t cpu_vm_mask;              /* 进程允许运行的CPU掩码：
                                         * 限制进程只能在掩码内的CPU上执行，与task_struct的cpus_allowed联动
                                         * NUMA架构下优化内存访问（就近CPU）
                                         */

    // ========================= 14. 架构相关上下文 =========================
    mm_context_t context;               /* 架构特定的MM上下文：
                                         * 不同CPU架构（x86/ARM/RISC-V）的私有数据，如：
                                         * - x86: 包含ASID（地址空间标识符，加速TLB刷新）
                                         * - ARM: 包含TTBR0（页表基址寄存器）相关信息
                                         * 用于适配不同架构的MMU特性
                                         */

    // ========================= 15. 交换令牌（Swap Token） =========================
    /*
     * 交换令牌相关：用于减少页面颠簸（thrashing），优先保证关键进程的内存
     * faultstamp: 进程最后一次看到全局fault stamp的值（标记令牌持有时间）
     * token_priority: 进程获取交换令牌的优先级
     * last_interval: 上一次持有令牌的时间间隔
     * 详细逻辑见 mm/thrash.c
     */
    unsigned int faultstamp;
    unsigned int token_priority;
    unsigned int last_interval;

    // ========================= 16. 标志位 =========================
    unsigned long flags; /* mm_struct标志位：
                           * 必须通过原子位操作（set_bit/clear_bit）访问，避免并发问题
                           * 如MMF_OOM_SKIP（OOM Killer跳过该进程）、MMF_SWAPABLE（可交换）等
                           */

    // ========================= 17. 核心转储 =========================
    struct core_state *core_state; /* 核心转储状态：
                                     * 进程coredump时的上下文（如转储文件描述符、进度）
                                     * 控制coredump的开始/暂停/结束
                                     */

#ifdef CONFIG_AIO                      // 启用异步IO（AIO）时编译
    spinlock_t		ioctx_lock;      /* AIO上下文保护自旋锁：
                                         * 保护ioctx_list的并发访问
                                         */
    struct hlist_head	ioctx_list;     /* AIO上下文链表头：
                                         * 进程所有AIO上下文（io_context）挂载到此链表
                                         */
#endif

#ifdef CONFIG_MM_OWNER                 // 启用MM所有者时编译
    /*
     * MM所有者：标记该mm_struct的"典型用户"（通常是线程组组长）
     * 修改条件（必须同时满足）：
     * 1. current == mm->owner
     * 2. current->mm != mm
     * 3. new_owner->mm == mm
     * 4. 持有new_owner->alloc_lock
     */
    struct task_struct *owner;
#endif

#ifdef CONFIG_PROC_FS                  // 启用/proc文件系统时编译
    /* /proc/<pid>/exe符号链接指向的文件：
     * 记录进程可执行文件的file结构体引用，ls -l /proc/<pid>/exe 读取此值
     */
    struct file *exe_file;
    unsigned long num_exe_file_vmas;    /* 与exe_file关联的VMA数量：
                                         * 统计映射该可执行文件的VMA个数
                                         */
#endif

#ifdef CONFIG_MMU_NOTIFIER             // 启用MMU通知器时编译
    struct mmu_notifier_mm *mmu_notifier_mm; /* MMU通知器上下文：
                                               * 用于KVM等虚拟化场景，当页表修改时通知虚拟机
                                               * 保证Guest OS的TLB/页表与Host同步
                                               */
#endif
};

