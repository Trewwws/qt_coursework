cmake_minimum_required(VERSION 3.16)

project(PhoneBook
    VERSION 0.1.0
    DESCRIPTION "Phone book coursework application (CLI without Qt + Qt GUI with File/PostgreSQL storage)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build configuration options (storage mode can also be selected via config file or main CLI flags)
option(PHONEBOOK_BUILD_CLI "Build console application without Qt (Task 1+)" ON)
option(PHONEBOOK_BUILD_GUI "Build Qt Widgets GUI application (Task 2)" OFF)
option(PHONEBOOK_ENABLE_POSTGRES "Enable PostgreSQL storage backend (Task 2)" OFF)
option(PHONEBOOK_BUILD_TESTS "Build unit tests" ON)

# ------------------------------------------------------------------------------
# Task 0 Note: Repository architecture blueprint (no C++ source files yet).
# Planned CMake targets for Task 1 and Task 2:
#
# 1. phonebook_core (STATIC, pure C++17, zero Qt dependencies)
#    Sources: src/core/ (Contact, PhoneNumber, Date, ContactValidator, PhoneBookService)
#
# 2. phonebook_storage_file (STATIC, pure C++17, zero Qt dependencies)
#    Sources: src/storage/file/ (FileContactRepository)
#    Links:   phonebook_core
#
# 3. phonebook_storage_postgres (STATIC, Task 2, guarded by PHONEBOOK_ENABLE_POSTGRES)
#    Sources: src/storage/postgres/ (PostgresContactRepository)
#    Links:   phonebook_core (+ PostgreSQL driver: Qt5::Sql or libpqxx/libpq)
#
# 4. phonebook_app_config (STATIC, AppConfig, ConfigLoader, RepositoryFactory)
#    Sources: src/app/AppConfig.*, src/app/ConfigLoader.*, src/app/RepositoryFactory.*
#    Links:   phonebook_core, phonebook_storage_file, optional phonebook_storage_postgres
#
# 5. phonebook_cli (EXECUTABLE, Task 1+, zero Qt dependencies)
#    Sources: src/app/main_cli.cpp, src/cli/ (CliApp)
#    Links:   phonebook_core, phonebook_storage_file, phonebook_app_config
#
# 6. phonebook_gui (EXECUTABLE, Task 2, guarded by PHONEBOOK_BUILD_GUI)
#    Qt setup: find_package(Qt5 COMPONENTS Widgets REQUIRED) + AUTOMOC/AUTOUIC
#    Sources:  src/app/main_gui.cpp, src/gui/ (MainWindow, ContactTableModel, ContactFilterProxyModel, ContactDialog)
#    Links:    phonebook_core, phonebook_storage_file, optional phonebook_storage_postgres, phonebook_app_config, Qt5::Widgets
#
# 7. phonebook_tests (EXECUTABLE + CTest, guarded by PHONEBOOK_BUILD_TESTS)
#    Sources: tests/
#    Links:   phonebook_core, phonebook_storage_file
# ------------------------------------------------------------------------------

message(STATUS "PhoneBook Task 0 build skeleton configured.")
message(STATUS "  PHONEBOOK_BUILD_CLI       = ${PHONEBOOK_BUILD_CLI}")
message(STATUS "  PHONEBOOK_BUILD_GUI       = ${PHONEBOOK_BUILD_GUI}")
message(STATUS "  PHONEBOOK_ENABLE_POSTGRES = ${PHONEBOOK_ENABLE_POSTGRES}")
message(STATUS "  PHONEBOOK_BUILD_TESTS     = ${PHONEBOOK_BUILD_TESTS}")
