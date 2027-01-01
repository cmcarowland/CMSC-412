# Homework 2: Processes in UNIX

## Description

A C program that creates a small tree of UNIX processes with `fork()` and synchronizes them with `wait()`. Each process reports its own process ID (pid) when it runs.

```text
Parent
├── Child1
│   └── GrandChild1
└── Child2
    └── GrandChild2
```

## Requirements

- Written in C and compiles with a UNIX-compatible C compiler
- The parent creates Child1, immediately creates Child2, then waits for both to finish
- Each child creates one grandchild and waits for it to finish
- Errors from each system call are detected and reported
- Each process prints its message, with actual pids filled in:

  | Process | Message |
  |---|---|
  | Parent | `I am the Parent process and my pid is <pid>. Both my children finished their execution.` |
  | Child1 | `I am the process Child1 and my pid is <pid>.` |
  | Child2 | `I am the process Child2 and my pid is <pid>.` |
  | GrandChild1 | `I am the process GrandChild1 and my pid is <pid>. My parent is process Child1 and it has the following pid: <pid>.` |
  | GrandChild2 | `I am the process GrandChild2 and my pid is <pid>. My parent is process Child2 and it has the following pid: <pid>.` |

- Submission includes the source code (`hw2.c`) and a screenshot of the program's output

## Desired Outcomes

- Create processes with `fork()` and tell parent and child apart by its return value
- Synchronize processes with `wait()`, so each one finishes only after its own children
- Each grandchild prints before its own child, and the parent always prints last. The order between the two branches can vary from run to run.

## Build and Run

Requires `gcc` and `make`. From the `HW2` folder:

```sh
make build
./build/hw2
```

Run `make clean` to remove the build output.
