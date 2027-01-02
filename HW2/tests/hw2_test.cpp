/*
 * Tests for hw2.c, with one group per row of the grading rubric.
 *
 * The real program is run as a separate process. tests/spy.c records its
 * fork() and wait() calls and can force one of them to fail.
 * Run with "make test", which starts the tests from the HW2 folder.
 */
#include <gtest/gtest.h>

#include <sys/wait.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Call {
    std::string name; // "fork" or "wait"
    int caller;
    int pid;          // the process that was created or that finished
};

struct ProgramRun {
    int exitCode = -1;
    std::vector<std::string> output;
    std::string errors;
    std::vector<Call> calls;

    // The pids on which one process called fork() or wait(), in order.
    std::vector<int> pids(const std::string& call, int caller) const {
        std::vector<int> result;
        for (const Call& c : calls) {
            if (c.name == call && c.caller == caller) {
                result.push_back(c.pid);
            }
        }
        return result;
    }

    // The line number that contains the text, or -1.
    int lineOf(const std::string& text) const {
        for (size_t i = 0; i < output.size(); i++) {
            if (output[i].find(text) != std::string::npos) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }
};

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

// Runs hw2 until it and everything it started have exited.
ProgramRun runHw2(const std::string& failure = "") {
    const std::string log = "build/spy.log";
    const std::string errors = "build/stderr.log";
    std::remove(log.c_str());

    const std::string command = "exec 2>" + errors + " timeout 30 env LD_PRELOAD=build/spy.so"
        " SPY_LOG=" + log + " SPY_FAIL=" + failure + " ./build/hw2";
    ProgramRun run;
    FILE* pipe = popen(command.c_str(), "r");
    if (pipe == nullptr) {
        ADD_FAILURE() << "could not run hw2";
        return run;
    }
    std::string text;
    char buffer[256];
    while (fgets(buffer, sizeof buffer, pipe) != nullptr) {
        text += buffer;
    }
    const int status = pclose(pipe);
    run.exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;

    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);) {
        run.output.push_back(line);
    }
    run.errors = readFile(errors);
    std::istringstream calls(readFile(log));
    for (Call c; calls >> c.name >> c.caller >> c.pid;) {
        run.calls.push_back(c);
    }
    return run;
}

// Base class: one normal run, shared by every test that only inspects it.
class Hw2 : public testing::Test {
protected:
    static const ProgramRun& normal() {
        static const ProgramRun run = runHw2();
        return run;
    }

    // Work out who is who from the recorded fork() calls.
    void SetUp() override {
        ASSERT_EQ(normal().exitCode, 0) << normal().errors;
        for (const Call& c : normal().calls) {
            const bool wasCreated = std::any_of(normal().calls.begin(), normal().calls.end(),
                [&](const Call& other) { return other.name == "fork" && other.pid == c.caller; });
            if (!wasCreated) {
                parent = c.caller;
            }
        }
        children = normal().pids("fork", parent);
        ASSERT_EQ(children.size(), 2u) << "the parent must create exactly two children";
        for (int child : children) {
            const std::vector<int> created = normal().pids("fork", child);
            ASSERT_EQ(created.size(), 1u) << "each child must create exactly one grandchild";
            grandchildren.push_back(created[0]);
        }
    }

    int parent = -1;
    std::vector<int> children;
    std::vector<int> grandchildren;
};

class Functionality : public Hw2 {};
class Synchronization : public Hw2 {};
class Output : public Hw2 {};

// ---------- Functionality (30%) ----------

TEST_F(Functionality, CompilesWithoutWarnings) {
    EXPECT_EQ(std::system("gcc -Wall -Wextra -Werror src/hw2.c -o build/hw2_strict"), 0);
}

TEST_F(Functionality, ParentCreatesExactlyTwoChildren) {
    EXPECT_EQ(normal().pids("fork", parent).size(), 2u);
}

TEST_F(Functionality, EachChildCreatesExactlyOneGrandchild) {
    for (int child : children) {
        EXPECT_EQ(normal().pids("fork", child).size(), 1u);
    }
}

TEST_F(Functionality, NoExtraProcessesAreCreated) {
    const auto& calls = normal().calls;
    EXPECT_EQ(std::count_if(calls.begin(), calls.end(),
        [](const Call& c) { return c.name == "fork"; }), 4);
}

// ---------- Synchronization (30%) ----------

TEST_F(Synchronization, ParentCreatesBothChildrenBeforeWaiting) {
    std::vector<std::string> order;
    for (const Call& c : normal().calls) {
        if (c.caller == parent) {
            order.push_back(c.name);
        }
    }
    EXPECT_EQ(order, (std::vector<std::string>{"fork", "fork", "wait", "wait"}));
}

TEST_F(Synchronization, ParentWaitsForBothChildren) {
    std::vector<int> waitedFor = normal().pids("wait", parent);
    std::sort(waitedFor.begin(), waitedFor.end());
    std::sort(children.begin(), children.end());
    EXPECT_EQ(waitedFor, children);
}

TEST_F(Synchronization, EachChildWaitsForItsOwnGrandchild) {
    for (int i = 0; i < 2; i++) {
        EXPECT_EQ(normal().pids("wait", children[i]), std::vector<int>{grandchildren[i]});
    }
}

TEST_F(Synchronization, EachProcessPrintsAfterTheOnesItWaitsFor) {
    for (const std::string n : {"1", "2"}) {
        const int grandchild = normal().lineOf("I am the process GrandChild" + n);
        const int child = normal().lineOf("I am the process Child" + n);
        ASSERT_NE(grandchild, -1);
        EXPECT_LT(grandchild, child);
        EXPECT_LT(child, normal().lineOf("I am the Parent process"));
    }
}

// ---------- Error checking (10%) ----------

// Makes one call fail and checks that hw2 reports it. Returns the run.
ProgramRun expectReported(const std::string& failure, const std::string& call) {
    const ProgramRun run = runHw2(failure);
    EXPECT_NE(run.exitCode, 124) << "hw2 did not finish within 30 seconds";
    EXPECT_NE(run.errors.find(call), std::string::npos)
        << "expected a " << call << " error message, got: \"" << run.errors << "\"";
    return run;
}

TEST(ErrorChecking, ReportsFailedForkOfChild1) {
    const ProgramRun run = expectReported("fork:0:1", "fork");
    EXPECT_NE(run.exitCode, 0);
    EXPECT_TRUE(run.output.empty());
}

TEST(ErrorChecking, ReportsFailedForkOfChild2) {
    const ProgramRun run = expectReported("fork:0:2", "fork");
    EXPECT_NE(run.exitCode, 0);
    EXPECT_EQ(run.lineOf("Both my children finished"), -1);
}

TEST(ErrorChecking, ReportsFailedForkOfGrandchildren) {
    const ProgramRun run = expectReported("fork:1:1", "fork");
    EXPECT_EQ(run.lineOf("GrandChild"), -1);
}

TEST(ErrorChecking, ReportsFailedWaitInParent) {
    const ProgramRun run = expectReported("wait:0:1", "wait");
    EXPECT_NE(run.exitCode, 0);
    EXPECT_EQ(run.lineOf("Both my children finished"), -1);
}

TEST(ErrorChecking, ReportsFailedSecondWaitInParent) {
    const ProgramRun run = expectReported("wait:0:2", "wait");
    EXPECT_NE(run.exitCode, 0);
    EXPECT_EQ(run.lineOf("Both my children finished"), -1);
}

TEST(ErrorChecking, ReportsFailedWaitInChildren) {
    const ProgramRun run = expectReported("wait:1:1", "wait");
    EXPECT_EQ(run.lineOf("I am the process Child"), -1);
}

// ---------- Output (15%) ----------

TEST_F(Output, EveryMessageIsExactAndShowsTheRealPids) {
    std::vector<std::string> expected = {
        "I am the Parent process and my pid is " + std::to_string(parent)
            + ". Both my children finished their execution."
    };
    for (int i = 0; i < 2; i++) {
        const std::string n = std::to_string(i + 1);
        const std::string childPid = std::to_string(children[i]);
        expected.push_back("I am the process Child" + n + " and my pid is " + childPid + ".");
        expected.push_back("I am the process GrandChild" + n + " and my pid is "
            + std::to_string(grandchildren[i]) + ". My parent is process Child" + n
            + " and it has the following pid: " + childPid + ".");
    }
    // Sorted because the two branches may print in either order. Comparing
    // whole lists also catches missing, repeated, and extra lines.
    std::vector<std::string> actual = normal().output;
    std::sort(expected.begin(), expected.end());
    std::sort(actual.begin(), actual.end());
    EXPECT_EQ(actual, expected);
}

TEST_F(Output, NormalRunReportsNoErrors) {
    EXPECT_EQ(normal().errors, "");
}

// ---------- Submission (15%) ----------

TEST(Submission, SourceCodeIsIncluded) {
    EXPECT_TRUE(std::filesystem::exists("src/hw2.c"));
}

// Only checks that the file is there; a person has to check what it shows.
TEST(Submission, ScreenshotIsIncluded) {
    const std::regex name("hw2\\.(png|gif|pdf|jpg|jpeg)", std::regex::icase);
    bool found = false;
    for (const auto& file : std::filesystem::directory_iterator(".")) {
        found = found || (std::regex_match(file.path().filename().string(), name)
                          && file.file_size() > 0);
    }
    EXPECT_TRUE(found) << "save a screenshot of the program's output as HW2/hw2.png";
}

} // namespace
