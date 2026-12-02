cmake_minimum_required(VERSION 3.28)
project(tech_prog_5s_1)

set(CMAKE_CXX_STANDARD 17)

add_compile_options(-O3 -march=native -ftree-vectorize)

find_package(Curses REQUIRED)

# В CMake собираем библиотеку (статическую или динамическую) из указанных файлов.
add_library(my_lib
        src/solve_min.cpp
)

# Указывает компилятору, где искать заголовочные файлы (.h или .hpp)
target_include_directories(my_lib PUBLIC includes)

# Собираем исполняемый файл
add_executable(tech_prog_5s_1 main.cpp)

# Линкует созданную выше библиотеку my_lib к main как к исполняемому файлу
target_link_libraries(tech_prog_5s_1 PRIVATE my_lib ${CURSES_LIBRARIES})
target_include_directories(tech_prog_5s_1 PRIVATE ${CURSES_INCLUDE_DIRS})