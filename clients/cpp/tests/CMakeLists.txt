# Tests for the C++ client: plain programs run by CTest, with no test library,
# since libcurl is the client's only allowed dependency. Each compiles the
# sources it tests. None needs the payload server.

add_executable(sha256_test sha256_test.cpp ../src/sha256.cpp)
add_executable(process_test process_test.cpp ../src/process.cpp ../src/sha256.cpp)
add_executable(report_test report_test.cpp ../src/report.cpp)
add_executable(cli_test cli_test.cpp)

foreach(test IN ITEMS sha256_test process_test report_test cli_test)
  target_include_directories(${test} PRIVATE ../include)
  target_compile_options(${test} PRIVATE -Wall -Wextra)
endforeach()
# report.hpp includes fetch.hpp, which includes curl/curl.h.
target_link_libraries(report_test PRIVATE CURL::libcurl)

add_test(NAME sha256 COMMAND sha256_test)
add_test(NAME process COMMAND process_test)
add_test(NAME report COMMAND report_test)
add_test(NAME cli COMMAND cli_test $<TARGET_FILE:polyfetch>)
