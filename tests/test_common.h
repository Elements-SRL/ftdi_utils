#ifndef FTDI_UTILS_TEST_COMMON_H
#define FTDI_UTILS_TEST_COMMON_H

/*! \file test_common.h
 *  \brief Minimal helpers shared by the ftdi_utils test executables (no test framework), as in
 *  e384commLib/tests/test_common.h. Each executable returns 0 when all the checks pass, 1 otherwise
 *  (CTest convention).
 */

#include <cstdio>
#include <string>

namespace ftditest {

inline int & failures() {
    static int count = 0;
    return count;
}

/*! \brief Record a check: prints a line on failure and counts it. */
inline bool check(bool condition, const std::string &what) {
    if (!condition) {
        failures()++;
        std::printf("FAIL: %s\n", what.c_str());
    }
    return condition;
}

/*! \brief Print the summary and return the process exit code. */
inline int summary(const char * testName) {
    if (failures() == 0) {
        std::printf("%s: all checks passed\n", testName);
        return 0;
    }
    std::printf("%s: %d check(s) failed\n", testName, failures());
    return 1;
}

} // namespace ftditest

#endif // FTDI_UTILS_TEST_COMMON_H
