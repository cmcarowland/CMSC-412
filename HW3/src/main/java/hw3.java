/**
 * Homework 3: Threads in Java.
 *
 * <p>Finds every Vampire number in [100000, 999999] using two worker threads:
 * the first checks the even numbers and the second checks the odd numbers.
 *
 * <p>The class is not public because the assignment requires the file name
 * hw3.java, and a public class must have the same name as its file.
 */
class Hw3 {
    private static final int RANGE_START = 100_000;
    private static final int RANGE_END = 999_999;

    /* A 6-digit Vampire number is the product of two 3-digit "fangs". */
    private static final int FANG_MIN = 100;
    private static final int FANG_MAX = 999;

    public static void main(String[] args) {
        Worker first = new Worker("First worker", RANGE_START);
        Worker second = new Worker("Second worker", RANGE_START + 1);

        first.start();
        second.start();

        try {
            first.join();
            second.join();
        } catch (InterruptedException e) {
            System.err.println("Main thread was interrupted while waiting for the workers.");
            System.exit(1);
        }

        // Safe to read the counters: join() guarantees both workers are done.
        int total = first.getCount() + second.getCount();
        System.out.println("The TOTAL number of Vampire numbers found is: " + total);
    }

    /** Checks every second number from its start value to the end of the range. */
    private static class Worker extends Thread {
        private final int start;
        private int count = 0;

        Worker(String name, int start) {
            super(name);
            this.start = start;
        }

        @Override
        public void run() {
            for (int number = start; number <= RANGE_END; number += 2) {
                if (isVampire(number)) {
                    count++;
                    System.out.println(getName() + " found: " + number);
                }
            }
            System.out.println(getName() + " found " + count + " Vampire numbers");
        }

        int getCount() {
            return count;
        }
    }

    /** Returns true if the 6-digit number has at least one valid pair of fangs. */
    static boolean isVampire(int number) {
        // x is the smaller fang, so it never exceeds the square root.
        for (int x = FANG_MIN; x * x <= number; x++) {
            if (number % x != 0) {
                continue;
            }
            int y = number / x;
            boolean bothEndInZero = x % 10 == 0 && y % 10 == 0;
            if (y <= FANG_MAX && !bothEndInZero && hasSameDigits(number, x, y)) {
                return true;
            }
        }
        return false;
    }

    /** Returns true if x and y together use exactly the digits of number. */
    private static boolean hasSameDigits(int number, int x, int y) {
        int[] digitCounts = new int[10];
        for (int n = number; n > 0; n /= 10) {
            digitCounts[n % 10]++;
        }
        for (int n = x; n > 0; n /= 10) {
            digitCounts[n % 10]--;
        }
        for (int n = y; n > 0; n /= 10) {
            digitCounts[n % 10]--;
        }
        for (int digitCount : digitCounts) {
            if (digitCount != 0) {
                return false;
            }
        }
        return true;
    }
}
