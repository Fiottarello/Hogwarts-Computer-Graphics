// Game.h
// La classe Game contiene tutto il gioco: gli oggetti, la camera, le regole e le schermate.
// Il main.cpp la usa cosi', a ogni frame:
//   game.processInput(window);  -> legge tasti e mouse
//   game.update(deltaTime);     -> muove le cose e applica le regole
//   game.render();              -> disegna tutto
//
// IL GIOCO:
// il mago vola sulla scopa nella parte bassa del campo da Quidditch e si muove con WASD
// (come la navicella di Galaga). Dall'alto piovono oggetti che ruotano mentre scendono:
//  - da PRENDERE: pluffa (+10 punti), boccino d'oro (+150, raro, veloce e a zig-zag),
//                 pozione verde (+1 vita)
//  - da EVITARE:  bolide (-1 vita), pozione viola (-50 punti)
// Gli oggetti cattivi si possono distruggere con un incantesimo (Spazio o clic sinistro)
// oppure bloccare con lo scudo (tasto C, dura 3 secondi e poi si deve ricaricare).
// Ogni 30 secondi si sale di livello: gli oggetti scendono piu' veloci e piu' fitti.
// A 0 vite e' Game Over.
//
// COSA NON C'E' ANCORA: i modelli 3D fatti in Blender (per ora sono cubi con texture),
// la trappola da cui liberarsi, suoni e musica.

#ifndef GAME_H
#define GAME_H

#include <vector>
#include <string>

#include "Shader.h"          // dentro c'e' glad: deve venire PRIMA di GLFW
#include "Mesh.h"
#include "GameObject.h"
#include "SpriteRenderer.h"
#include "Button.h"
#include "Model.h"
#include "Audio.h"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

// grandezza in pixel dell'area delle scritte e dei pulsanti (uguale alla finestra)
const float UI_WIDTH = 1280.0f;
const float UI_HEIGHT = 720.0f;

// percorso completo di un file dentro la cartella resources (sta nel main.cpp, come nel template)
std::string getResource(const std::string& relativePath);

// in che "schermata" del gioco siamo
enum GameState
{
    MENU,        // schermata iniziale
    PLAYING,     // si sta giocando
    PAUSED,      // gioco fermo (tasto P)
    GAME_OVER    // vite finite
};

// gli oggetti che cadono dall'alto (vanno nel campo "type" del GameObject)
enum ItemType
{
    PLUFFA,          // da prendere: pochi punti
    BOCCINO,         // da prendere: tanti punti, ma e' piccolo, veloce e va a zig-zag
    POZIONE_VITA,    // da prendere: +1 vita
    BOLIDE,          // da evitare: toglie una vita
    POZIONE_VELENO,   // da evitare: toglie punti
    SCOPA
};

class Game
{
public:
    // carica shader, forme, texture e font e prepara la partita (una volta all'inizio)
    void init();
    void shutdown();

    void processInput(GLFWwindow* window);
    void update(float deltaTime);
    void render();

    // chiamata dal mouse_callback del main: posizione del mouse in pixel, (0,0) in basso a sinistra
    void setMousePosition(float x, float y);

private:
    // rimette tutto come all'inizio di una partita nuova
    void resetGame();

    void updatePlayer(float deltaTime);
    void updateSpawn(float deltaTime);     // ogni tot secondi fa cadere un oggetto nuovo
    void updateItems(float deltaTime);     // fa scendere e ruotare gli oggetti (anche nel menu)
    void updateSpells(float deltaTime);
    void checkCollisions();

    void spawnItem();
    void castSpell();
    void catchItem(GameObject& item);      // il mago ha toccato un oggetto: punti, vita o danno
    void damagePlayer();                   // toglie una vita (se il mago non e' ancora protetto)

    // toglie dalla lista gli oggetti con alive = false
    void removeDead(std::vector<GameObject>& list);

    // --- disegno ---
    // un oggetto del mondo: calcola la sua matrice model e chiama drawMesh.
    // "tint" serve per cambiare il colore (es. il velo scuro delle schermate)
    void drawObject(const GameObject& obj, const glm::vec4& tint = glm::vec4(1.0f));
    void drawWorld();
    void drawVeil(float alpha);            // velo scuro sopra al campo (menu, pausa, game over)
    void drawHUD();                        // punti, vite, livello, scudo durante la partita
    void drawMenu();
    void drawLegend(float y);              // nel menu: quali oggetti prendere e quali evitare
    void drawPause();
    void drawGameOver();
    void drawButton(const Button& button, const std::string& label);
    // scritta con un'ombra nera sotto, cosi' si legge anche sopra al campo
    void drawText(const std::string& text, float x, float y, float scale, glm::vec3 color);
    void drawTextCentered(const std::string& text, float y, float scale, glm::vec3 color);

    // --- shader e camera ---
    Shader shader;          // oggetti del mondo (3D)
    Shader spriteShader;    // immagini 2D (pulsanti, cuori, icone)
    Shader textShader;      // scritte
    glm::mat4 projection = glm::mat4(1.0f);
    glm::mat4 view = glm::mat4(1.0f);
    SpriteRenderer sprites;

    // forme e modelli 3D
    Mesh quad;
    Mesh cube;
    Model pluffaModel;
    Model bolideModel;
    Model boccinoModel;
    Model pozioneVitaModel;
    Model pozioneVelenoModel;
    Model scopaModel;
    Shader modelShader;
    Audio audio;

    // texture
    unsigned int texCampo = 0;
    unsigned int texMago = 0;
    unsigned int texIncantesimo = 0;
    unsigned int texScudo = 0;
    unsigned int texItem[5] = { 0, 0, 0, 0, 0 };   // una per ogni ItemType (stesso ordine dell'enum)
    unsigned int texBottone = 0;
    unsigned int texBottoneSelezionato = 0;
    unsigned int texCuore = 0;

    // oggetti
    GameObject background;
    GameObject player;
    GameObject shield;                      // la bolla attorno al mago
    std::vector<GameObject> items;          // gli oggetti che cadono
    std::vector<GameObject> spells;         // gli incantesimi del mago

    // pulsanti
    Button playButton;      // "GIOCA" nel menu
    Button restartButton;   // "RICOMINCIA" nel game over

    // regole della partita
    GameState state = MENU;
    int score = 0;
    int lives = 3;
    int level = 1;              // piu' e' alto, piu' e' difficile

    // input di questo frame
    glm::vec2 moveInput = glm::vec2(0.0f);
    bool spellPressed = false;
    bool shieldPressed = false;
    // questi sono true solo nel frame in cui il tasto viene PREMUTO (non mentre resta giu')
    bool enterPressed = false;     // Invio
    bool pausePressed = false;     // P
    bool clickPressed = false;     // clic sinistro
    // come erano i tasti nel frame prima (per capire quando vengono premuti)
    bool enterWasDown = false;
    bool pWasDown = false;
    bool mouseWasDown = false;

    // mouse in pixel (0,0 in basso a sinistra)
    float mouseX = 0.0f;
    float mouseY = 0.0f;

    // timer (tutti in secondi)
    float spawnTimer = 0.0f;         // conta quando far cadere il prossimo oggetto
    float levelTimer = 0.0f;         // conta quando passare al livello successivo
    float spellCooldown = 0.0f;      // tempo da aspettare prima del prossimo incantesimo
    float shieldTime = 0.0f;         // quanto dura ancora lo scudo (0 = spento)
    float shieldCooldown = 0.0f;     // quanto manca prima di poter riusare lo scudo
    float hitTime = 0.0f;            // dopo un colpo il mago lampeggia ed e' intoccabile per poco
    float levelBannerTime = 0.0f;    // quanto resta a schermo la scritta "Livello N"
};

#endif
