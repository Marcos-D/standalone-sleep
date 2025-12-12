# standalone-sleep

A minimal `sleep` implementation for **Linux x86_64** that bypasses libc entirely.

This project:
- defines its own `_start` entrypoint
- parses `argc/argv` directly from the initial stack
- invokes Linux syscalls via the `syscall` instruction
- uses `nanosleep` with proper EINTR handling
- links with `-nostdlib` (no glibc, no CRT)

> ⚠️ This binary is **Linux-specific**.  
> Building with MinGW on Windows will produce a `.exe`, but it will fail at runtime
> due to ABI and syscall differences. Use WSL or native Linux to run it.

## Build (Linux / WSL)

```bash
gcc -Os -nostdlib -fno-builtin -fno-stack-protector -static -s -o sleep sleep.c
