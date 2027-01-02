# Homework 3: Threads in Java

## Description

A Java program that finds all the Vampire numbers from 100000 to 999999, splitting the work between two threads.

A 6-digit [Vampire number](https://en.wikipedia.org/wiki/Vampire_number) is the product of two 3-digit numbers, called fangs, that together use exactly the same digits as the original number. The fangs cannot both end in zero. For example, 125460 = 204 × 615.

```text
Main thread
├── First worker:  checks the even numbers
└── Second worker: checks the odd numbers
```

## Requirements

- Written in Java
- The main thread creates and starts two worker threads, then joins both
- Each worker displays every Vampire number it finds, counts them, and displays its count at the end
- The workers pass their counts to the main thread, which displays the total
- Each thread prints its messages, with actual numbers filled in:

  | Thread | Message |
  |---|---|
  | First worker | `First worker found: <number>` |
  | First worker, at the end | `First worker found <count> Vampire numbers` |
  | Second worker | `Second worker found: <number>` |
  | Second worker, at the end | `Second worker found <count> Vampire numbers` |
  | Main | `The TOTAL number of Vampire numbers found is: <total>` |

- Submission includes the source code (`hw3.java`) and a screenshot of the program's final results

## Desired Outcomes

- Create, start, and join threads in Java
- Divide a task between threads so they can run in parallel
- Collect results from worker threads safely after joining them
- Both workers' lines can interleave differently from run to run, but the counts stay the same and the total always prints last

## Build and Run

Requires a JDK and `make`. From the `HW3` folder:

```sh
make build
java -cp build Hw3
```

Run `make clean` to remove the build output.

## Tests

Requires Maven, which downloads JUnit on the first run:

```sh
make test
```

The tests are grouped by grading area:

| Group | What it checks |
|---|---|
| Functionality | Compiles without warnings, uses one worker class for two threads, and finds every Vampire number |
| Synchronization | The workers run in parallel, and the main thread joins both before printing the total |
| ErrorChecking | An interrupted main thread is reported |
| Output | The worker counts and the total are exact and in the right order |
| Submission | `hw3.java` and a screenshot such as `hw3.png` are in place |

`screenshotIsIncluded` fails until the screenshot is saved in the `HW3` folder.
