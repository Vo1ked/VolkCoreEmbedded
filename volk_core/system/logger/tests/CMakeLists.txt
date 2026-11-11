cmake_minimum_required(VERSION 3.16)
project(volk_core_logger_tests C)
enable_testing()
add_executable(logger_tests test_logger.c ../logger.c)
target_include_directories(logger_tests PRIVATE ../../../include)
target_compile_features(logger_tests PRIVATE c_std_99)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(logger_tests PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME logger_contract COMMAND logger_tests)

add_executable(log_sender_tests
    test_log_sender_rtos.c mocks/fake_rtos.c ../logger.c
    ../../log_sender_rtos/log_sender_rtos.c
    ../../log_sender_esp/log_sender_esp.c
    ../../log_sender_uart/log_sender_uart.c)
target_include_directories(log_sender_tests PRIVATE mocks ../../../include)
target_compile_features(log_sender_tests PRIVATE c_std_99)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(log_sender_tests PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME log_sender_contract COMMAND log_sender_tests)
