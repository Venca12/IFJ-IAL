#   ifj26               překladač – stejné zdrojáky jako make
#   test_lexer_*        testy lexeru, každý soubor tests/test_lexer_*.c je samostatný program
#   CTest               všechny testy najednou: v CLionu konfigurace "All CTest", v terminálu ctest

cmake_minimum_required(VERSION 3.16)
project(IFJ26 LANGUAGES C)

# Stejný jazyk a varování jako v Makefile: -std=c11 -Wall -Wextra -pedantic
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF) # -std=c11, ne -std=gnu11
add_compile_options(-Wall -Wextra -pedantic)

# compile_commands.json v adresáři buildu – hodí se těm, kdo místo CLionu používají clangd (VS Code …)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

enable_testing()

file(GLOB IFJ26_SOURCES CONFIGURE_DEPENDS src/*.c)

add_executable(ifj26 ${IFJ26_SOURCES}
        src/parser.c
        src/ast.c
        src/lexer.c
        src/symtable.c)
target_include_directories(ifj26 PRIVATE src)
# AI-assisted code
# Prompt: "Oprav CMake, protoze build pada na chybe undefined reference to round v symtable.c."
target_link_libraries(ifj26 PRIVATE m)

# testy lexeru: z tests/test_lexer_int.c vznikne program test_lexer_int
file(GLOB LEXER_TESTS CONFIGURE_DEPENDS tests/test_*.c)
foreach(TEST_SOURCE ${LEXER_TESTS})
    get_filename_component(TEST_NAME ${TEST_SOURCE} NAME_WE)
    add_executable(${TEST_NAME} ${TEST_SOURCE} src/lexer.c src/symtable.c)
    target_include_directories(${TEST_NAME} PRIVATE src)
    # AI-assisted code
    # Prompt: "Oprav CMake, protoze build testu pada na chybe undefined reference to round v symtable.c."
    target_link_libraries(${TEST_NAME} PRIVATE m)
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endforeach()

