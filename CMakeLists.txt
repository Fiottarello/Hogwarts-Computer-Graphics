# ------------------------------------------------------------
# File di configurazione per compilare il gioco con CMake.
# Funziona sia su Mac sia su Windows.
#
# Le librerie che servono (GLFW, GLM, FreeType) NON vanno installate a mano:
# CMake le scarica da solo la prima volta (serve internet).
# GLAD e stb_image invece sono gia' nella cartella "external"
# ------------------------------------------------------------
cmake_minimum_required(VERSION 3.16)

project(QuidditchHogwarts LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 14)               # come nel template del corso
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# crea il file che gli editor (VS Code, CLion) per capire dove sono le librerie
# (senza, l'editor segna errori finti tipo "glad.h non trovato")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(IRRKLANG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/external/irrKlang-64bit-1.6.0")

include(FetchContent)

# le versioni nuove di CMake (dalla 4) non accettano librerie con configurazioni
# molto vecchie (GLFW 3.3.8 e GLM lo sono): questa riga le fa accettare lo stesso
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

# --- GLFW: finestra, contesto OpenGL e input (tastiera / mouse) ---
# spengo esempi, test e documentazione che non ci servono
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.3.8)               # stessa versione usata negli esempi del corso

# --- GLM: matematica (vettori, matrici, translate/rotate/scale) ---
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        0.9.9.8)

# --- FreeType: per disegnare le scritte (punteggio, vite) ---
# tolgo le parti opzionali (zip, png...) cosi' non chiede altre librerie
set(FT_DISABLE_ZLIB     ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2    ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG      ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI   ON CACHE BOOL "" FORCE)
FetchContent_Declare(freetype
    GIT_REPOSITORY https://github.com/freetype/freetype.git
    GIT_TAG        VER-2-13-2)

# --- Assimp: importazione dei modelli 3D ---
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG v5.4.3
    GIT_SHALLOW TRUE)

FetchContent_MakeAvailable(glfw glm freetype assimp)

# --- I nostri file sorgente ---
# prende in automatico tutti i .cpp dentro src/
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")

add_executable(QuidditchHogwarts
    ${GAME_SOURCES}
    external/glad/src/glad.c)

target_include_directories(QuidditchHogwarts PRIVATE
    src
    external/glad/include
    external/stb)

target_include_directories(QuidditchHogwarts PRIVATE
    "${IRRKLANG_ROOT}/include"
)

target_link_libraries(QuidditchHogwarts PRIVATE
    glfw
    glm::glm
    freetype
    assimp::assimp
    "${IRRKLANG_ROOT}/lib/Winx64-visualStudio/irrKlang.lib"
)

# dove il gioco cerca shader, texture e font (usato da getResource nel main.cpp, come nel template):
# la cartella "resources" accanto al programma
target_compile_definitions(QuidditchHogwarts PRIVATE RESOURCE_PATH="resources")

# su Mac OpenGL va collegato a parte
if(APPLE)
    target_link_libraries(QuidditchHogwarts PRIVATE "-framework OpenGL")
endif()

# --- Cartella resources ---
# dopo ogni compilazione copia shader, texture e font accanto al programma,
# cosi' il gioco li trova (e su Windows basta zippare la cartella del .exe)
add_custom_command(TARGET QuidditchHogwarts POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/resources
            $<TARGET_FILE_DIR:QuidditchHogwarts>/resources)

# Visual Studio: fa partire il gioco dalla cartella giusta quando si preme Play
set_property(TARGET QuidditchHogwarts PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:QuidditchHogwarts>")
set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT QuidditchHogwarts)

add_custom_command(TARGET QuidditchHogwarts POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${IRRKLANG_ROOT}/bin/winx64-visualStudio/irrKlang.dll"
        "$<TARGET_FILE_DIR:QuidditchHogwarts>"
)