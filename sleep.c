// Minimal standalone "sleep" using raw Linux syscalls.
// Build: clang -Os -nostdlib -fno-builtin -fno-stack-protector -static -s -o sleep sleep.c
// Run:   ./sleep 2

typedef unsigned long  u64;
typedef long           s64;

struct timespec {
    s64 tv_sec;
    s64 tv_nsec;
};

static inline s64 sys_call2(s64 n, s64 a1, s64 a2) {
    s64 ret;
    __asm__ volatile (
        "syscall"
        : "=a"(ret)
        : "a"(n), "D"(a1), "S"(a2)
        : "rcx", "r11", "memory"
    );
    return ret;
}

static inline s64 sys_call3(s64 n, s64 a1, s64 a2, s64 a3) {
    s64 ret;
    __asm__ volatile (
        "syscall"
        : "=a"(ret)
        : "a"(n), "D"(a1), "S"(a2), "d"(a3)
        : "rcx", "r11", "memory"
    );
    return ret;
}

// Linux x86_64 syscall numbers
enum {
    SYS_write     = 1,
    SYS_exit      = 60,
    SYS_nanosleep = 35,
};

static void write_str(const char *s) {
    // strlen
    u64 n = 0;
    while (s[n]) n++;
    (void)sys_call3(SYS_write, 2 /*stderr*/, (s64)(u64)s, (s64)n);
}

static void exit_now(int code) {
    (void)sys_call2(SYS_exit, code, 0);
    __builtin_unreachable();
}

static int is_digit(char c) { return (c >= '0' && c <= '9'); }

static s64 parse_u64(const char *s, int *ok) {
    // decimal, no sign, no spaces, no suffix
    u64 v = 0;
    if (!s || !*s) { *ok = 0; return 0; }
    for (u64 i = 0; s[i]; i++) {
        if (!is_digit(s[i])) { *ok = 0; return 0; }
        u64 d = (u64)(s[i] - '0');
        // overflow check: v*10 + d
        if (v > (u64)(~(u64)0) / 10ULL) { *ok = 0; return 0; }
        v = v * 10ULL + d;
    }
    *ok = 1;
    return (s64)v;
}

static int do_sleep_seconds(u64 sec) {
    struct timespec req;
    struct timespec rem;
    req.tv_sec = (s64)sec;
    req.tv_nsec = 0;

    // nanosleep can return -EINTR if interrupted; loop with remaining time.
    for (;;) {
        s64 r = sys_call2(SYS_nanosleep, (s64)(u64)&req, (s64)(u64)&rem);
        if (r == 0) return 0;
        // Linux returns negative errno in r for raw syscalls
        const s64 EINTR = 4;
        if (-r == EINTR) {
            req = rem;
            continue;
        }
        return 1;
    }
}

__attribute__((noreturn))
void _start(void) {
    // On Linux x86_64 process start:
    // rsp -> argc, argv[0..argc-1], NULL, envp..., NULL, auxv...
    u64 *sp;
    __asm__ volatile ("movq %%rsp, %0" : "=r"(sp));
    u64 argc = sp[0];
    const char **argv = (const char **)&sp[1];

    if (argc != 2) {
        write_str("usage: sleep SECONDS\n");
        exit_now(2);
    }

    int ok = 0;
    s64 sec = parse_u64(argv[1], &ok);
    if (!ok) {
        write_str("error: SECONDS must be a non-negative integer\n");
        exit_now(2);
    }

    int failed = do_sleep_seconds((u64)sec);
    exit_now(failed ? 1 : 0);
}
