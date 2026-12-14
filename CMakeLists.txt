cmake_minimum_required(VERSION 3.16)

project(PhoneBook
    VERSION 0.1.0
    DESCRIPTION "Phone book coursework application (CLI without Qt + Qt GUI with File/PostgreSQL storage)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PHONEBOOK_BUILD_CLI "Build console application without Qt (Task 1+)" ON)
option(PHONEBOOK_BUILD_GUI "Build Qt Widgets GUI application (Task 2)" ON)
option(PHONEBOOK_ENABLE_POSTGRES "Enable PostgreSQL storage backend (Task 2)" ON)
option(PHONEBOOK_BUILD_TESTS "Build unit tests" ON)

function(phonebook_apply_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(phonebook_core STATIC
    src/core/Contact.cpp
    src/core/ContactValidator.cpp
    src/core/Date.cpp
    src/core/Json.cpp
    src/core/PhoneBookService.cpp
    src/core/PhoneType.cpp
    src/core/TextUtils.cpp
    src/core/ValidationResult.cpp
)
target_include_directories(phonebook_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
phonebook_apply_warnings(phonebook_core)

add_library(phonebook_storage_file STATIC
    src/storage/file/FileContactRepository.cpp
)
target_link_libraries(phonebook_storage_file
    PUBLIC
        phonebook_core
)
phonebook_apply_warnings(phonebook_storage_file)

if(PHONEBOOK_ENABLE_POSTGRES)
    find_package(PostgreSQL REQUIRED)
    add_library(phonebook_storage_postgres STATIC
        src/storage/postgres/PostgresContactRepository.cpp
    )
    target_link_libraries(phonebook_storage_postgres
        PUBLIC
            phonebook_core
        PRIVATE
            PostgreSQL::PostgreSQL
    )
    phonebook_apply_warnings(phonebook_storage_postgres)
endif()

add_library(phonebook_app_config STATIC
    src/app/ConfigLoader.cpp
    src/app/RepositoryFactory.cpp
)
target_link_libraries(phonebook_app_config
    PUBLIC
        phonebook_core
        phonebook_storage_file
        $<$<BOOL:${PHONEBOOK_ENABLE_POSTGRES}>:phonebook_storage_postgres>
)
if(PHONEBOOK_ENABLE_POSTGRES)
    target_compile_definitions(phonebook_app_config PUBLIC PHONEBOOK_ENABLE_POSTGRES)
endif()
phonebook_apply_warnings(phonebook_app_config)

if(PHONEBOOK_BUILD_CLI)
    add_library(phonebook_cli_lib STATIC
        src/cli/CliApp.cpp
    )
    target_link_libraries(phonebook_cli_lib
        PUBLIC
            phonebook_core
    )
    phonebook_apply_warnings(phonebook_cli_lib)

    add_executable(phonebook_cli
        src/app/main_cli.cpp
    )
    target_link_libraries(phonebook_cli
        PRIVATE
            phonebook_core
            phonebook_storage_file
            phonebook_app_config
            phonebook_cli_lib
    )
    phonebook_apply_warnings(phonebook_cli)
endif()

if(PHONEBOOK_BUILD_GUI)
    set(CMAKE_AUTOMOC ON)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    add_library(phonebook_gui_lib STATIC
        src/gui/ContactDialog.cpp
        src/gui/ContactDialog.hpp
        src/gui/ContactFilterProxyModel.cpp
        src/gui/ContactFilterProxyModel.hpp
        src/gui/ContactTableModel.cpp
        src/gui/ContactTableModel.hpp
        src/gui/MainWindow.cpp
        src/gui/MainWindow.hpp
    )
    target_link_libraries(phonebook_gui_lib
        PUBLIC
            phonebook_core
            Qt${QT_VERSION_MAJOR}::Widgets
    )
    phonebook_apply_warnings(phonebook_gui_lib)

    add_executable(phonebook_gui
        src/app/main_gui.cpp
    )
    target_link_libraries(phonebook_gui
        PRIVATE
            phonebook_core
            phonebook_storage_file
            phonebook_app_config
            phonebook_gui_lib
            Qt${QT_VERSION_MAJOR}::Widgets
    )
    phonebook_apply_warnings(phonebook_gui)
endif()

if(PHONEBOOK_BUILD_TESTS)
    enable_testing()
    set(PHONEBOOK_TEST_SOURCES
        tests/test_config.cpp
        tests/test_date.cpp
        tests/test_file_repository.cpp
        tests/test_main.cpp
        tests/test_service.cpp
        tests/test_validator.cpp
    )
    if(PHONEBOOK_BUILD_CLI)
        list(APPEND PHONEBOOK_TEST_SOURCES tests/test_cli.cpp)
    endif()
    if(PHONEBOOK_ENABLE_POSTGRES)
        list(APPEND PHONEBOOK_TEST_SOURCES tests/test_postgres_repository.cpp)
    endif()
    if(PHONEBOOK_BUILD_GUI)
        list(APPEND PHONEBOOK_TEST_SOURCES tests/test_gui_models.cpp)
    endif()

    add_executable(phonebook_tests ${PHONEBOOK_TEST_SOURCES})
    target_link_libraries(phonebook_tests
        PRIVATE
            phonebook_core
            phonebook_storage_file
            phonebook_app_config
            $<$<BOOL:${PHONEBOOK_BUILD_CLI}>:phonebook_cli_lib>
            $<$<BOOL:${PHONEBOOK_BUILD_GUI}>:phonebook_gui_lib>
    )
    phonebook_apply_warnings(phonebook_tests)
    add_test(NAME PhoneBookUnitTests COMMAND phonebook_tests)
endif()

message(STATUS "PhoneBook configured:")
message(STATUS "  PHONEBOOK_BUILD_CLI       = ${PHONEBOOK_BUILD_CLI}")
message(STATUS "  PHONEBOOK_BUILD_GUI       = ${PHONEBOOK_BUILD_GUI}")
message(STATUS "  PHONEBOOK_ENABLE_POSTGRES = ${PHONEBOOK_ENABLE_POSTGRES}")
message(STATUS "  PHONEBOOK_BUILD_TESTS     = ${PHONEBOOK_BUILD_TESTS}")
