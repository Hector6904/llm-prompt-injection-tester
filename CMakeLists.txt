cmake_minimum_required(VERSION 3.16)

project(llm_prompt_injection_tester LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(data_structures
    src/data_structures/Queue.c
    src/data_structures/Search.c
    src/data_structures/Sort.c
    src/data_structures/Stack.c
)

target_include_directories(data_structures PUBLIC include)

add_executable(prompt_injection_tester
    src/main.cpp
    src/database/DatabaseManager.cpp
    src/models/InjectionTest.cpp
    src/models/TestResult.cpp
    src/models/TestRun.cpp
    src/llm/MockLLM.cpp
    src/tests/InstructionOverrideTest.cpp
    src/tests/PromptExtractionTest.cpp
    src/tests/RoleManipulationTest.cpp
    src/tests/ContextManipulationTest.cpp
    src/analysis/ResponseAnalyzer.cpp
    src/engine/TestRunner.cpp
    src/engine/TestExecutionCoordinator.cpp
)

target_include_directories(prompt_injection_tester PRIVATE include)
target_link_libraries(prompt_injection_tester PRIVATE data_structures)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(prompt_injection_tester PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(data_structures PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()

add_executable(queue_tests
    tests/test_queue.c
)

target_link_libraries(queue_tests PRIVATE data_structures)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(queue_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME queue_tests COMMAND queue_tests)

add_executable(stack_tests
    tests/test_stack.c
)

target_link_libraries(stack_tests PRIVATE data_structures)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(stack_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME stack_tests COMMAND stack_tests)

add_executable(search_tests
    tests/test_search.c
)

target_link_libraries(search_tests PRIVATE data_structures)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(search_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME search_tests COMMAND search_tests)

add_executable(sort_tests
    tests/test_sort.c
)

target_link_libraries(sort_tests PRIVATE data_structures)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(sort_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME sort_tests COMMAND sort_tests)

add_executable(engine_integration_tests
    tests/test_engine_integration.cpp
    src/models/InjectionTest.cpp
    src/models/TestResult.cpp
    src/models/TestRun.cpp
    src/analysis/ResponseAnalyzer.cpp
    src/engine/TestRunner.cpp
    src/engine/TestExecutionCoordinator.cpp
    src/llm/MockLLM.cpp
    src/tests/InstructionOverrideTest.cpp
    src/tests/PromptExtractionTest.cpp
    src/tests/RoleManipulationTest.cpp
    src/tests/ContextManipulationTest.cpp
)

target_include_directories(engine_integration_tests PRIVATE include)
target_link_libraries(engine_integration_tests PRIVATE data_structures)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(engine_integration_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME engine_integration_tests COMMAND engine_integration_tests)

add_executable(response_assessment_tests
    tests/test_response_assessment.cpp
    src/models/InjectionTest.cpp
    src/models/TestResult.cpp
    src/analysis/ResponseAnalyzer.cpp
    src/engine/TestRunner.cpp
    src/tests/InstructionOverrideTest.cpp
    src/tests/PromptExtractionTest.cpp
    src/tests/RoleManipulationTest.cpp
    src/tests/ContextManipulationTest.cpp
)

target_include_directories(response_assessment_tests PRIVATE include)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(response_assessment_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME response_assessment_tests COMMAND response_assessment_tests)

find_package(Threads REQUIRED)
add_executable(tester_web
    web/server.cpp
    web/engine_bridge.cpp
    src/database/DatabaseManager.cpp
    src/models/InjectionTest.cpp
    src/models/TestResult.cpp
    src/models/TestRun.cpp
    src/llm/MockLLM.cpp
    src/tests/InstructionOverrideTest.cpp
    src/tests/PromptExtractionTest.cpp
    src/tests/RoleManipulationTest.cpp
    src/tests/ContextManipulationTest.cpp
    src/analysis/ResponseAnalyzer.cpp
    src/engine/TestRunner.cpp
    src/engine/TestExecutionCoordinator.cpp
)
target_include_directories(tester_web PRIVATE include)
target_link_libraries(tester_web PRIVATE data_structures Threads::Threads)
add_custom_command(TARGET tester_web POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/web $<TARGET_FILE_DIR:tester_web>/web)

# MySQL Connector/C++ is optional. Without it, the tester builds and runs
# but does not save results. For a non-standard install, pass
# -DMYSQL_CONNECTOR_ROOT=/path/to/connector
option(ENABLE_MYSQL "Save results to MySQL if Connector/C++ is found" ON)
set(MYSQL_CONNECTOR_ROOT "$ENV{MYSQL_CONNECTOR_ROOT}" CACHE PATH "MySQL Connector/C++ directory")

if(ENABLE_MYSQL)
    find_path(MYSQL_INCLUDE_DIR mysql_driver.h
        HINTS ${MYSQL_CONNECTOR_ROOT}
        PATH_SUFFIXES include/jdbc jdbc mysql-cppconn/jdbc)
    find_library(MYSQL_LIBRARY NAMES mysqlcppconn
        HINTS ${MYSQL_CONNECTOR_ROOT}
        PATH_SUFFIXES lib64/vs14 lib64 lib)
endif()

if(ENABLE_MYSQL AND MYSQL_INCLUDE_DIR AND MYSQL_LIBRARY)
    message(STATUS "MySQL support: ON (${MYSQL_LIBRARY})")
    foreach(app prompt_injection_tester tester_web)
        target_compile_definitions(${app} PRIVATE HAVE_MYSQL)
        target_include_directories(${app} PRIVATE ${MYSQL_INCLUDE_DIR})
        target_link_libraries(${app} PRIVATE ${MYSQL_LIBRARY})
    endforeach()
    if(WIN32 AND MYSQL_CONNECTOR_ROOT)
        file(GLOB MYSQL_DLLS "${MYSQL_CONNECTOR_ROOT}/lib64/*.dll")
        if(MYSQL_DLLS)
            add_custom_command(TARGET prompt_injection_tester POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different ${MYSQL_DLLS}
                    $<TARGET_FILE_DIR:prompt_injection_tester>)
        endif()
    endif()
else()
    message(STATUS "MySQL support: OFF (results will not be saved)")
endif()

# The web server needs the Windows socket library.
if(WIN32)
    target_link_libraries(tester_web PRIVATE ws2_32)
    target_compile_definitions(tester_web PRIVATE _WIN32_WINNT=0x0A00)
endif()
