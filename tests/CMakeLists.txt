cmake_minimum_required(VERSION 3.16)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Test Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Test Widgets)

set(TEST_SOURCES
    test_fatparser.cpp
)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/test_fatparser.cpp" TEST_FATPARSER_SOURCE)
string(LENGTH "${TEST_FATPARSER_SOURCE}" TEST_FATPARSER_SOURCE_LENGTH)

if (TEST_FATPARSER_SOURCE_LENGTH GREATER 0)
    add_executable(fatmanager_tests
        ${TEST_SOURCES}
    )

    target_link_libraries(fatmanager_tests
        PRIVATE
            fatmanager_lib
            Qt${QT_VERSION_MAJOR}::Core
            Qt${QT_VERSION_MAJOR}::Widgets
            Qt${QT_VERSION_MAJOR}::Test
    )

    add_test(NAME fatmanager_tests COMMAND fatmanager_tests)
else()
    message(STATUS "Skipping fatmanager_tests: test_fatparser.cpp is empty")
endif()
