# Forza CMake a ignorare la compatibilità con le versioni inferiori alla 3.5
set(CMAKE_POLICY_VERSION_MINIMUM "3.5")

cmake_minimum_required(VERSION 3.20)
project(Progetto_Raylib C)

# Elimina il warning sul timestamp del download
cmake_policy(SET CMP0135 NEW)

# Impostiamo lo standard del linguaggio C
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ─── SCARICAMENTO AUTOMATICO DI RAYLIB ───
include(FetchContent)
FetchContent_Declare(
        raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/5.0.tar.gz
)

# Nascondiamo i test e gli esempi di raylib per velocizzare la compilazione
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(raylib)

# ─── CONFIGURAZIONE DEL TUO ESEGUIBILE ───
# Assicurati che il nome del file sorgente principale sia sempre main.c
add_executable(Progetto_Raylib main.c
        Primo_Progetto.c
)

# Colleghiamo Raylib al tuo progetto
target_link_libraries(Progetto_Raylib PRIVATE raylib)

if(NOT MSVC)
    target_link_libraries(Progetto_Raylib PRIVATE m)
endif()
