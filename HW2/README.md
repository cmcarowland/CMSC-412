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

## Tests

The tests use [GoogleTest](https://github.com/google/googletest). Install it once (Ubuntu/Debian):

```sh
sudo apt update && sudo apt install libgtest-dev
```

Then, from the `HW2` folder:

```sh
make test
```

The tests are grouped by grading area:

| Group | What it checks |
|---|---|
| Functionality | Compiles without warnings and creates exactly the right processes |
| Synchronization | Every process waits for its own children before printing |
| ErrorChecking | Each failed `fork()` or `wait()` is reported |
| Output | All five messages are exact and show the real pids |
| Submission | `hw2.c` and a screenshot such as `hw2.png` are in place |

`ScreenshotIsIncluded` fails until the screenshot is saved in the `HW2` folder. `tests/spy.c` is a helper that records the program's `fork()` and `wait()` calls and can make them fail.
