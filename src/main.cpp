// main.cpp
// Punto di partenza del gioco.
// (slide Part I, Example 0-2): apertura della finestra, GLAD, render loop, ESC per uscire.
// Tutto il gioco vero (oggetti, regole, disegno) sta nella classe Game (Game.h / Game.cpp).

#include <glad/glad.h>      // GLAD va SEMPRE incluso prima di GLFW
#include <GLFW/glfw3.h>
#include <assimp/version.h>
#include <iostream>
#include <string>

#include "Game.h"

// grandezza della finestra (16:9, come il "mondo" del gioco)
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// tempo passato tra un frame e l'altro 
// serve per far muovere le cose alla stessa velocita' su ogni computer
float deltaTime = 0.0f;
float lastFrame = 0.0f;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void processInput(GLFWwindow* window);

// il gioco: e' qui fuori dal main perche' anche la mouse_callback lo deve usare
Game game;

int main()
{
        std::cout << "Assimp version: "
              << aiGetVersionMajor() << "."
              << aiGetVersionMinor() << std::endl;
    // 1) avvio GLFW e chiedo OpenGL 3.3 core 
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    // su Mac questa riga serve, senza la finestra non si apre
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // 2) creo la finestra (NULL = finestra normale, non a schermo intero)
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Quidditch Hogwarts", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Non riesco a creare la finestra" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);   // chiamata ogni volta che il mouse si muove

    // 3) GLAD carica le funzioni di OpenGL 
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Non riesco a inizializzare GLAD" << std::endl;
        return -1;
    }

    // 4) impostazioni di OpenGL che valgono per tutto il gioco
    glEnable(GL_DEPTH_TEST);                              // cosa sta davanti copre cosa sta dietro (Example 14)
    glEnable(GL_BLEND);                                   // trasparenza (scudo, velo scuro, scritte)
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // 5) preparo il gioco (carica shader, texture, font, oggetti)
    game.init();

    // 6) RENDER LOOP: gira finche' non chiudiamo la finestra
    while (!glfwWindowShouldClose(window))
    {
        // calcolo il deltaTime di questo frame
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input -> aggiornamento -> disegno
        processInput(window);
        game.processInput(window);
        game.update(deltaTime);
        game.render();

        // mostro il frame appena disegnato e controllo gli eventi (tasti, mouse...)
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // 7) chiudo tutto
    game.shutdown();
    glfwTerminate();
    return 0;
}

// percorso di un file dentro la cartella resources 
// RESOURCE_PATH lo decide il CMakeLists.txt: e' "resources", cioe' la cartella che sta
// accanto al programma (CMake ce la copia dopo ogni compilazione)
std::string getResource(const std::string& relativePath)
{
    return std::string(RESOURCE_PATH) + "/" + relativePath;
}

// tasti "generali": ESC per uscire (i tasti del gioco li legge la classe Game)
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

// quando il mouse si muove (template del corso):
// - se la finestra e' stata ingrandita, riporto la posizione alla grandezza "normale" 1280x720,
//   cosi' i pulsanti funzionano sempre
// - GLFW ci da' la y con lo 0 in ALTO, mentre scritte e pulsanti hanno lo 0 in BASSO: la giro
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    float x = static_cast<float>(SCR_WIDTH) * static_cast<float>(xpos) / static_cast<float>(width);
    float y = static_cast<float>(SCR_HEIGHT) * static_cast<float>(ypos) / static_cast<float>(height);
    game.setMousePosition(x, static_cast<float>(SCR_HEIGHT) - y);
}

// quando la finestra cambia grandezza, aggiorniamo l'area dove si disegna
// (sugli schermi Retina del Mac width e height sono il doppio della finestra)
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}
