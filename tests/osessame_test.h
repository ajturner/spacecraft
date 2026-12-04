// Minimal test harness for the Open-SESSAME validation tests.
// No external dependencies, so the suite builds anywhere the library builds.
#ifndef OSESSAME_TEST_H
#define OSESSAME_TEST_H

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace osessame_test {

struct TestCase {
    const char* name;
    std::function<void()> body;
};

inline std::vector<TestCase>& Registry() { static std::vector<TestCase> r; return r; }
inline int& Failures() { static int f = 0; return f; }
inline int& Checks() { static int c = 0; return c; }

struct Registrar {
    Registrar(const char* name, std::function<void()> body) { Registry().push_back(TestCase{name, body}); }
};

inline void ReportFailure(const char* file, int line, const std::string& message)
{
    ++Failures();
    std::printf("    FAIL %s:%d: %s\n", file, line, message.c_str());
}

inline int RunAll()
{
    int failedTests = 0;
    for (const TestCase& t : Registry()) {
        const int before = Failures();
        std::printf("[ RUN  ] %s\n", t.name);
        t.body();
        const bool ok = (Failures() == before);
        if (!ok) ++failedTests;
        std::printf("[ %s ] %s\n", ok ? " OK " : "FAIL", t.name);
    }
    std::printf("\n%zu tests, %d checks, %d failed tests, %d failed checks\n",
                Registry().size(), Checks(), failedTests, Failures());
    return failedTests == 0 ? 0 : 1;
}

} // namespace osessame_test

#define OS_CONCAT2(a, b) a##b
#define OS_CONCAT(a, b) OS_CONCAT2(a, b)

#define TEST(name)                                                                     \
    static void name();                                                                \
    static osessame_test::Registrar OS_CONCAT(registrar_, name)(#name, &name);         \
    static void name()

#define CHECK(cond)                                                                    \
    do {                                                                               \
        ++osessame_test::Checks();                                                     \
        if (!(cond)) osessame_test::ReportFailure(__FILE__, __LINE__, "CHECK(" #cond ")"); \
    } while (0)

#define CHECK_NEAR(actual, expected, tol)                                              \
    do {                                                                               \
        ++osessame_test::Checks();                                                     \
        const double os_a = (actual), os_e = (expected), os_t = (tol);                 \
        if (!(std::fabs(os_a - os_e) <= os_t)) {                                       \
            char os_buf[512];                                                          \
            std::snprintf(os_buf, sizeof(os_buf), "%s = %.12g, expected %.12g (tol %.3g, diff %.3g)", \
                          #actual, os_a, os_e, os_t, std::fabs(os_a - os_e));          \
            osessame_test::ReportFailure(__FILE__, __LINE__, os_buf);                  \
        }                                                                              \
    } while (0)

#define TEST_MAIN() int main() { return osessame_test::RunAll(); }

#endif
