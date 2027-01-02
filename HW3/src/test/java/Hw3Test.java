/**
 * Raymond Rowland
 * CMSC 412 Homework 3 Tests
 * Spring 2027
 * Homework 3: Threads in Java.
 *
 */

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.io.IOException;
import java.io.OutputStream;
import java.io.PrintStream;
import java.io.StringWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.Collection;
import java.util.List;
import java.util.Set;
import java.util.TreeSet;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.stream.Collectors;
import java.util.stream.Stream;
import javax.tools.ToolProvider;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Nested;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

/** Tests for hw3.java, with one group per row of the grading rubric. */
class Hw3Test {
    private static final Path SOURCE = Path.of("src/main/java/hw3.java");
    private static final String TOTAL = "The TOTAL number of Vampire numbers found is: ";

    /** One normal run, shared by every test that only looks at its results. */
    private static Recorder normal;

    @BeforeAll
    static void runProgram() {
        normal = Recorder.runHw3("");
    }

    // ---------- Functionality (50%) ----------

    @Nested
    class Functionality {
        @Test
        void compilesWithoutWarnings(@TempDir Path outputFolder) throws IOException {
            var compiler = ToolProvider.getSystemJavaCompiler();
            var messages = new StringWriter();
            try (var files = compiler.getStandardFileManager(null, null, null)) {
                boolean compiled = compiler.getTask(messages, files, null,
                    List.of("-Xlint:all", "-Werror", "-d", outputFolder.toString()),
                    null, files.getJavaFileObjects(SOURCE)).call();
                assertTrue(compiled, messages.toString());
            }
        }

        @Test
        void mainThreadPrintsOnlyTheTotal() {
            assertEquals(List.of(TOTAL + "148"), normal.linesFrom(Thread.currentThread()));
        }

        @Test
        void hasSingleWorkerClass() {
            long workerClasses = Arrays.stream(Hw3.class.getDeclaredClasses())
                .filter(Runnable.class::isAssignableFrom) // Thread is also Runnable
                .count();
            assertEquals(1, workerClasses);
        }

        @Test
        void createsExactlyTwoWorkersFromThatClass() {
            Set<Thread> workers = normal.workers();
            assertEquals(2, workers.size());
            assertEquals(1, workers.stream().map(Object::getClass).distinct().count());
        }

        @Test
        void firstWorkerFindsOnlyEvenNumbers() {
            List<Integer> found = numbersFoundBy("First worker");
            assertEquals(106, found.size());
            assertTrue(found.stream().allMatch(number -> number % 2 == 0));
        }

        @Test
        void secondWorkerFindsOnlyOddNumbers() {
            List<Integer> found = numbersFoundBy("Second worker");
            assertEquals(42, found.size());
            assertTrue(found.stream().allMatch(number -> number % 2 != 0));
        }

        @ParameterizedTest
        @ValueSource(ints = {
            102510, // 201 x 510, the smallest
            108135, // 135 x 801, odd
            125460, // two pairs of fangs: 204 x 615 and 246 x 510
            939658  // 953 x 986, the largest
        })
        void acceptsVampireNumbers(int number) {
            assertTrue(Hw3.isVampire(number));
        }

        @ParameterizedTest
        @ValueSource(ints = {
            100000, // start of the range
            999999, // end of the range
            102511, // next to a Vampire number
            100003, // prime, so it has no fangs
            126000  // 210 x 600 has the right digits, but both fangs end in zero
        })
        void rejectsOtherNumbers(int number) {
            assertFalse(Hw3.isVampire(number));
        }

        @Test
        void findsEveryVampireNumberExactlyOnce() {
            List<Integer> found = Stream.of("First worker", "Second worker")
                .flatMap(worker -> numbersFoundBy(worker).stream())
                .sorted()
                .toList();
            assertEquals(List.copyOf(vampiresFromFangs()), found);
        }
    }

    // ---------- Synchronization (20%) ----------

    @Nested
    class Synchronization {
        @Test
        void workersRunInParallel() {
            assertTrue(normal.workersOverlapped,
                "one worker did not start until the other had finished");
        }

        @ParameterizedTest
        @ValueSource(strings = {"First worker", "Second worker"})
        void mainJoinsEachWorkerBeforePrintingTheTotal(String slowWorker) {
            // Holding one worker back shows that main really waits for it.
            Recorder run = Recorder.runHw3(slowWorker);
            assertTrue(run.workersDoneAtTotal, "main did not wait for the " + slowWorker);
        }
    }

    // ---------- Error checking (10%) ----------

    @Nested
    class ErrorChecking {
        @Test
        void reportsInterruptedMainThread(@TempDir Path folder) throws Exception {
            // Runs in a separate JVM because the program calls System.exit().
            Path output = folder.resolve("output.txt");
            Path errors = folder.resolve("errors.txt");
            Process process = new ProcessBuilder(
                Path.of(System.getProperty("java.home"), "bin", "java").toString(),
                "-cp", System.getProperty("java.class.path"),
                InterruptedLauncher.class.getName())
                .redirectOutput(output.toFile())
                .redirectError(errors.toFile())
                .start();
            try {
                assertTrue(process.waitFor(30, TimeUnit.SECONDS), "the program did not exit");
            } finally {
                process.destroyForcibly();
            }

            assertEquals(1, process.exitValue());
            assertEquals("Main thread was interrupted while waiting for the workers.",
                Files.readString(errors).strip());
            assertFalse(Files.readString(output).contains("TOTAL"),
                "a total must not be printed when the workers were not joined");
        }
    }

    // ---------- Output (10%) ----------

    @Nested
    class Output {
        @Test
        void eachWorkerPrintsItsCountAfterItsNumbers() {
            assertEquals("First worker found 106 Vampire numbers", lastLineOf("First worker"));
            assertEquals("Second worker found 42 Vampire numbers", lastLineOf("Second worker"));
        }

        @Test
        void totalIsPrintedLast() {
            assertEquals(TOTAL + "148", normal.lines.get(normal.lines.size() - 1).text());
        }

        @Test
        void printsNothingExtra() {
            // 148 numbers + 2 worker counts + 1 total
            assertEquals(151, normal.lines.size());
        }
    }

    // ---------- Submission (10%) ----------

    @Nested
    class Submission {
        @Test
        void sourceCodeIsIncluded() {
            assertTrue(Files.exists(SOURCE));
        }

        /** Only checks that the file is there; a person has to check what it shows. */
        @Test
        void screenshotIsIncluded() throws IOException {
            try (Stream<Path> files = Files.list(Path.of("."))) {
                assertTrue(files.anyMatch(file -> file.getFileName().toString()
                        .toLowerCase().matches("hw3\\.(png|gif|pdf|jpg|jpeg)")),
                    "save a screenshot of the program's output as HW3/hw3.png");
            }
        }
    }

    // ---------- Helpers ----------

    private record Line(Thread thread, String text) { }

    /** Replaces System.out to record every line and the thread that printed it. */
    private static class Recorder extends PrintStream {
        final List<Line> lines = new CopyOnWriteArrayList<>();
        volatile boolean workersOverlapped = true;
        volatile boolean workersDoneAtTotal = false;

        private final Thread mainThread = Thread.currentThread();
        private final String slowWorker;
        private final Set<Thread> printed = ConcurrentHashMap.newKeySet();
        private final CountDownLatch bothPrinting = new CountDownLatch(2);

        private Recorder(String slowWorker) {
            super(OutputStream.nullOutputStream());
            this.slowWorker = slowWorker;
        }

        /** Runs the whole program, delaying the end of slowWorker if one is named. */
        static Recorder runHw3(String slowWorker) {
            PrintStream originalOut = System.out;
            Recorder recorder = new Recorder(slowWorker);
            System.setOut(recorder);
            try {
                Hw3.main(new String[0]);
            } finally {
                System.setOut(originalOut);
            }
            return recorder;
        }

        @Override
        public void println(String text) {
            try {
                if (text.startsWith(TOTAL)) {
                    workersDoneAtTotal = workers().size() == 2
                        && workers().stream().noneMatch(Thread::isAlive);
                } else if (printed.add(Thread.currentThread())) {
                    // Hold each worker at its first line until the other one gets
                    // there too. That is only possible if they run in parallel.
                    bothPrinting.countDown();
                    if (!bothPrinting.await(5, TimeUnit.SECONDS)) {
                        workersOverlapped = false;
                    }
                }
                if (!slowWorker.isEmpty() && text.startsWith(slowWorker + " found ")
                        && text.endsWith(" Vampire numbers")) {
                    Thread.sleep(1000);
                }
            } catch (InterruptedException e) {
                throw new IllegalStateException(e);
            }
            lines.add(new Line(Thread.currentThread(), text));
        }

        Set<Thread> workers() {
            return printed.stream().filter(thread -> thread != mainThread)
                .collect(Collectors.toSet());
        }

        List<String> linesFrom(Thread thread) {
            return lines.stream().filter(line -> line.thread() == thread)
                .map(Line::text).toList();
        }
    }

    /** Starts the program with its main thread already interrupted. */
    static class InterruptedLauncher {
        public static void main(String[] args) {
            Thread.currentThread().interrupt();
            Hw3.main(args);
        }
    }

    /** Finds the answers a different way: multiply every pair of fangs. */
    private static Collection<Integer> vampiresFromFangs() {
        Set<Integer> vampires = new TreeSet<>();
        for (int x = 100; x <= 999; x++) {
            for (int y = x; y <= 999; y++) {
                int product = x * y;
                boolean bothEndInZero = x % 10 == 0 && y % 10 == 0;
                if (product >= 100000 && !bothEndInZero
                        && sortedDigits("" + product).equals(sortedDigits("" + x + y))) {
                    vampires.add(product);
                }
            }
        }
        return vampires;
    }

    private static String sortedDigits(String digits) {
        return digits.chars().sorted().mapToObj(Character::toString)
            .collect(Collectors.joining());
    }

    private static List<Integer> numbersFoundBy(String worker) {
        String start = worker + " found: ";
        return normal.lines.stream().map(Line::text)
            .filter(text -> text.startsWith(start))
            .map(text -> Integer.valueOf(text.substring(start.length())))
            .toList();
    }

    private static String lastLineOf(String worker) {
        List<String> texts = normal.lines.stream().map(Line::text)
            .filter(text -> text.startsWith(worker)).toList();
        return texts.get(texts.size() - 1);
    }
}
