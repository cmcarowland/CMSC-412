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

import java.io.ByteArrayOutputStream;
import java.io.PrintStream;
import java.util.List;
import java.util.Set;
import java.util.TreeSet;
import java.util.stream.Collectors;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

class Hw3Test {
    /** Everything the program printed in one full run, line by line. */
    private static List<String> output;

    @BeforeAll
    static void runProgram() {
        PrintStream originalOut = System.out;
        ByteArrayOutputStream captured = new ByteArrayOutputStream();
        System.setOut(new PrintStream(captured, true));
        try {
            Hw3.main(new String[0]);
        } finally {
            System.setOut(originalOut);
        }
        output = captured.toString().lines().toList();
    }

    // ---------- isVampire ----------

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
        100003  // prime, so it has no fangs
    })
    void rejectsOrdinaryNumbers(int number) {
        assertFalse(Hw3.isVampire(number));
    }

    @Test
    void rejectsFangsThatBothEndInZero() {
        // 210 x 600 uses the right digits, but both fangs end in zero.
        assertFalse(Hw3.isVampire(126000));
    }

    // ---------- Full program ----------

    @Test
    void findsEveryVampireNumberExactlyOnce() {
        List<Integer> found = output.stream()
            .filter(line -> line.contains(" found: "))
            .map(Hw3Test::numberAtEnd)
            .sorted()
            .toList();

        assertEquals(List.copyOf(vampiresFromFangs()), found);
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

    @Test
    void eachWorkerPrintsItsCountAfterItsNumbers() {
        assertEquals("First worker found 106 Vampire numbers", lastLineFrom("First worker"));
        assertEquals("Second worker found 42 Vampire numbers", lastLineFrom("Second worker"));
    }

    @Test
    void totalIsPrintedLast() {
        assertEquals("The TOTAL number of Vampire numbers found is: 148",
            output.get(output.size() - 1));
    }

    @Test
    void printsNothingExtra() {
        // 148 numbers + 2 worker counts + 1 total
        assertEquals(151, output.size());
    }

    // ---------- Helpers ----------

    /** Finds the answers a different way: multiply every pair of fangs. */
    private static Set<Integer> vampiresFromFangs() {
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
        return output.stream()
            .filter(line -> line.startsWith(worker + " found: "))
            .map(Hw3Test::numberAtEnd)
            .toList();
    }

    private static String lastLineFrom(String worker) {
        List<String> lines = output.stream().filter(line -> line.startsWith(worker)).toList();
        return lines.get(lines.size() - 1);
    }

    private static int numberAtEnd(String line) {
        return Integer.parseInt(line.substring(line.lastIndexOf(' ') + 1));
    }
}
