# ftdi_utils tests: plain executables run by CTest (no test framework)
# Enable with -DFTDI_UTILS_BUILD_TESTS=ON, then run: ctest --test-dir <build dir> -C <config> --output-on-failure
# No FTDI device and no FTDI library are needed.

# Decoder of the "ELNF" info block and choice between the block and the legacy EEPROM words
add_executable(infolayout_tests infolayout_tests.cpp test_common.h)
target_link_libraries(infolayout_tests PRIVATE ftdi_utils)
set_target_properties(infolayout_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME infolayout_tests COMMAND infolayout_tests)
