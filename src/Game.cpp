// Game.cpp
// Qui c'e' il gioco vero e proprio (vedi Game.h per le regole).
//
// IL "MONDO" DEL GIOCO:
// usiamo una camera ortografica (niente prospettiva) che inquadra un rettangolo
// largo 16 e alto 9 unita' (come lo schermo 16:9), con lo (0,0) al centro.
//   x va da -8 (sinistra) a +8 (destra)
//   y va da -4.5 (basso) a +4.5 (alto)
// La z serve solo a decidere cosa sta davanti: sfondo dietro (z = -5), poi gli oggetti
// che cadono, gli incantesimi e il mago davanti (z piu' alta = piu' vicino alla camera).
//
// LE SCRITTE E I PULSANTI invece usano un'altra proiezione ortografica, in pixel:
// da (0,0) in basso a sinistra a (1280,720) in alto a destra.
//
// COLLISIONI:
// ogni oggetto ha un rettangolo (hitSize) centrato nella sua posizione: due oggetti
// si toccano se i loro rettangoli si sovrappongono, sia sulla x sia sulla y.

#include "Game.h"
#include "Texture.h"
#include "Text.h"

#include <glm/gtc/matrix_transform.hpp>
#include <cstdlib>
#include <cmath>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <iostream>

// limiti del mondo visibile
const float WORLD_HALF_W = 8.0f;
const float WORLD_HALF_H = 4.5f;

// mago
const float PLAYER_SPEED = 6.0f;          // unita' al secondo
const float HIT_PROTECTION = 1.5f;        // secondi in cui e' intoccabile dopo un colpo
const int   START_LIVES = 3;
const int   MAX_LIVES = 5;

// incantesimi
const float SPELL_DELAY = 0.35f;          // secondi tra un incantesimo e l'altro
const float SPELL_SPEED = 9.0f;

// scudo
const float SHIELD_DURATION = 3.0f;
const float SHIELD_COOLDOWN = 15.0f;      // dopo che si spegne, quanto aspettare per riusarlo

// livelli
const float LEVEL_DURATION = 30.0f;       // ogni quanti secondi si sale di livello

// punti
const int POINTS_PLUFFA = 10;
const int POINTS_BOCCINO = 150;
const int POINTS_FULL_LIFE = 50;          // pozione verde presa con le vite gia' al massimo
const int POINTS_VELENO = -50;
const int POINTS_DESTROY = 20;            // oggetto cattivo distrutto con un incantesimo

// colori delle scritte
const glm::vec3 COLOR_GOLD(0.95f, 0.78f, 0.30f);
const glm::vec3 COLOR_WHITE(1.0f, 1.0f, 1.0f);
const glm::vec3 COLOR_LIGHT(0.85f, 0.85f, 0.85f);
const glm::vec3 COLOR_RED(0.95f, 0.30f, 0.30f);
const glm::vec3 COLOR_GREEN(0.45f, 0.95f, 0.45f);
const glm::vec3 COLOR_CYAN(0.50f, 0.85f, 1.00f);

// numero casuale tra 0 e 1
static float random01()
{
    return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
}

// valore assoluto (toglie il segno meno)
static float absValue(float v)
{
    if (v < 0.0f)
        return -v;
    return v;
}

// true per gli oggetti da evitare
static bool isBad(int type)
{
    return type == BOLIDE || type == POZIONE_VELENO;
}

// ============================================================
// AVVIO
// ============================================================

void Game::init()
{
    // --- shader ---
    shader       = Shader(getResource("shaders/base.vs").c_str(), getResource("shaders/base.fs").c_str());
    spriteShader = Shader(getResource("shaders/2DImage.vs").c_str(), getResource("shaders/2DImage.fs").c_str());
    textShader   = Shader(getResource("shaders/shaderText.vs").c_str(), getResource("shaders/shaderText.fs").c_str());
    modelShader  = Shader(getResource("shaders/model.vs").c_str(), getResource("shaders/model.fs").c_str());

    // --- forme e modelli 3D ---
    quad = createQuad();
    cube = createCube();

    pluffaModel.load(getResource("models/Pluffa.glb"));
    bolideModel.load(getResource("models/Bolide.glb"));
    boccinoModel.load(getResource("models/Boccino.glb"));
    pozioneVitaModel.load(getResource("models/pozione_verde.glb"));
    pozioneVelenoModel.load(getResource("models/pozione_viola.glb"));
    scopaModel.load(getResource("models/scopa.glb"));

    // --- texture ---
    texCampo              = loadTexture(getResource("textures/campo.png"));
    texMago               = loadTexture(getResource("textures/mago.png"));
    texIncantesimo        = loadTexture(getResource("textures/incantesimo.png"));
    texScudo              = loadTexture(getResource("textures/scudo.png"));
    texItem[PLUFFA]         = loadTexture(getResource("textures/pluffa.png"));
    texItem[BOCCINO]        = loadTexture(getResource("textures/boccino.png"));
    texItem[POZIONE_VITA]   = loadTexture(getResource("textures/pozione_vita.png"));
    texItem[BOLIDE]         = loadTexture(getResource("textures/bolide.png"));
    texItem[POZIONE_VELENO] = loadTexture(getResource("textures/pozione_veleno.png"));
    texBottone            = loadTexture(getResource("textures/bottone.png"));
    texBottoneSelezionato = loadTexture(getResource("textures/bottone_selezionato.png"));
    texCuore              = loadTexture(getResource("textures/cuore.png"));

    // --- font per le scritte ---
    loadFont(getResource("fonts/Antonio-Bold.ttf"));

    // le texture le leggiamo sempre dalla "texture unit" 0 (slide Part II, Texture Unit)
    shader.use();
    shader.setInt("texture1", 0);

    // --- camera del mondo ---
    // ortografica (slide Part III, glm::ortho), grande quanto il mondo
    projection = glm::ortho(-WORLD_HALF_W, WORLD_HALF_W, -WORLD_HALF_H, WORLD_HALF_H, 0.1f, 20.0f);
    // la camera sta sopra il campo e guarda in giu' verso il centro (glm::lookAt, Example 16)
    view = glm::lookAt(glm::vec3(0.0f, 0.0f, 10.0f),   // dove sta la camera
                       glm::vec3(0.0f, 0.0f, 0.0f),    // cosa guarda
                       glm::vec3(0.0f, 1.0f, 0.0f));   // dov'e' "l'alto"

    // --- proiezione per scritte e pulsanti: in pixel, (0,0) in basso a sinistra ---
    glm::mat4 uiProjection = glm::ortho(0.0f, UI_WIDTH, 0.0f, UI_HEIGHT);
    spriteShader.use();
    spriteShader.setMat4("projection", uiProjection);
    spriteShader.setInt("image", 0);
    textShader.use();
    textShader.setMat4("projection", uiProjection);
    textShader.setInt("text", 0);
    sprites.init(spriteShader);

    // --- pulsanti (posizione in pixel, angolo in basso a sinistra) ---
    playButton    = Button(UI_WIDTH / 2.0f - 150.0f, 300.0f, 300.0f, 75.0f);
    restartButton = Button(UI_WIDTH / 2.0f - 170.0f, 250.0f, 340.0f, 75.0f);

    // --- oggetti che restano sempre gli stessi ---
    // sfondo: un quadrato grande quanto tutto il mondo, dietro a tutto
    background.mesh = &quad;
    background.texture = texCampo;
    background.position = glm::vec3(0.0f, 0.0f, -5.0f);
    background.size = glm::vec3(WORLD_HALF_W * 2.0f, WORLD_HALF_H * 2.0f, 1.0f);

    // mago (la posizione la decide resetGame)
    player.mesh = &quad;
    player.texture = texMago;
    player.size = glm::vec3(1.6f, 1.6f, 1.0f);
    player.hitSize = glm::vec2(0.7f, 0.9f);   // piu' piccolo dell'immagine: conta solo il mago, non i bordi vuoti
    player.rotationAxis = glm::vec3(0.0f, 1.0f, 0.0f);   // si inclina girando attorno all'asse verticale

    // scudo: una bolla un po' piu' grande del mago che lo segue
    shield.mesh = &quad;
    shield.texture = texScudo;
    shield.size = glm::vec3(1.9f, 1.9f, 1.0f);
    shield.hitSize = glm::vec2(1.7f, 1.7f);

    resetGame();
    state = MENU;   // si parte dalla schermata iniziale

    // Inizializzazione audio e musica di sottofondo
    if (audio.init())
    {
        audio.playMusic(getResource("sounds/background.wav"));
    }
}

void Game::resetGame()
{
    state = PLAYING;
    score = 0;
    lives = START_LIVES;
    level = 1;
    spawnTimer = 0.0f;
    levelTimer = 0.0f;
    spellCooldown = SPELL_DELAY;   // cosi' il clic su "GIOCA" non lancia subito un incantesimo
    shieldTime = 0.0f;
    shieldCooldown = 0.0f;
    hitTime = 0.0f;
    levelBannerTime = 1.5f;        // all'inizio compare "Livello 1"

    player.position = glm::vec3(0.0f, -3.5f, 2.0f);
    player.angle = 0.0f;

    items.clear();
    spells.clear();
}

// ============================================================
// INPUT
// ============================================================

void Game::setMousePosition(float x, float y)
{
    mouseX = x;
    mouseY = y;
}

void Game::processInput(GLFWwindow* window)
{
    // WASD: decido solo la DIREZIONE, lo spostamento vero lo fa update() con il deltaTime
    moveInput = glm::vec2(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) moveInput.y += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) moveInput.y -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) moveInput.x -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) moveInput.x += 1.0f;

    // il clic si legge con glfwGetMouseButton, come nel template del corso
    bool mouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

    // incantesimo: Spazio oppure clic sinistro (si puo' tenere premuto)
    spellPressed = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS || mouseDown;

    // scudo: C
    shieldPressed = glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;

    // Invio, P e clic: ci interessa solo il momento in cui vengono premuti,
    // se no tenendo premuto P la pausa si accenderebbe e spegnerebbe a ogni frame
    bool enterDown = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS;
    bool pDown = glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS;
    enterPressed = enterDown && !enterWasDown;
    pausePressed = pDown && !pWasDown;
    clickPressed = mouseDown && !mouseWasDown;
    enterWasDown = enterDown;
    pWasDown = pDown;
    mouseWasDown = mouseDown;

    // il pulsante si "illumina" quando il mouse ci passa sopra (come nel template)
    playButton.selected = playButton.contains(mouseX, mouseY);
    restartButton.selected = restartButton.contains(mouseX, mouseY);
    playButton.clicked = playButton.selected && clickPressed;
    restartButton.clicked = restartButton.selected && clickPressed;
}

// ============================================================
// AGGIORNAMENTO (ogni frame)
// ============================================================

void Game::update(float deltaTime)
{
    // cosa fare dipende dalla schermata in cui siamo
    if (state == MENU)
    {
        // gli oggetti cadono lo stesso, cosi' il menu non e' fermo (ma non si prendono)
        updateSpawn(deltaTime);
        updateItems(deltaTime);
        removeDead(items);
        if (enterPressed || playButton.clicked)
            resetGame();
        return;
    }
    if (state == PAUSED)
    {
        if (pausePressed)
            state = PLAYING;
        return;   // tutto fermo
    }
    if (state == GAME_OVER)
    {
        if (enterPressed || restartButton.clicked)
            resetGame();
        return;   // tutto fermo
    }

    // --- da qui in poi: state == PLAYING ---
    if (pausePressed)
    {
        state = PAUSED;
        return;
    }

    // ogni LEVEL_DURATION secondi si sale di livello
    levelTimer += deltaTime;
    if (levelTimer >= LEVEL_DURATION)
    {
        level++;
        levelTimer = 0.0f;
        levelBannerTime = 1.5f;
    }
    if (levelBannerTime > 0.0f)
        levelBannerTime -= deltaTime;

    updatePlayer(deltaTime);
    updateSpawn(deltaTime);
    updateItems(deltaTime);
    updateSpells(deltaTime);
    checkCollisions();

    // tolgo dalle liste tutto quello che e' stato preso, distrutto o e' uscito dallo schermo
    removeDead(items);
    removeDead(spells);
}

void Game::updatePlayer(float deltaTime)
{
    // spostamento = direzione * velocita' * deltaTime (slide Part III, "Movement speed")
    player.position.x += moveInput.x * PLAYER_SPEED * deltaTime;
    player.position.y += moveInput.y * PLAYER_SPEED * deltaTime;
    // non lo faccio uscire dallo schermo e lo tengo nella parte bassa del campo (come in Galaga)
    if (player.position.x < -WORLD_HALF_W + 0.6f) player.position.x = -WORLD_HALF_W + 0.6f;
    if (player.position.x >  WORLD_HALF_W - 0.6f) player.position.x =  WORLD_HALF_W - 0.6f;
    if (player.position.y < -WORLD_HALF_H + 0.6f) player.position.y = -WORLD_HALF_H + 0.6f;
    if (player.position.y > -1.0f) player.position.y = -1.0f;

    // inclinazione della scopa: se va a destra/sinistra ruota fino a 25 gradi,
    // ci arriva piano piano (cosi' il movimento e' morbido e non a scatti)
    float targetAngle = -25.0f * moveInput.x;
    float smooth = 10.0f * deltaTime;
    if (smooth > 1.0f)
        smooth = 1.0f;
    player.angle += (targetAngle - player.angle) * smooth;

    // incantesimo (con una piccola attesa tra uno e l'altro, se no sarebbe una mitragliatrice)
    spellCooldown -= deltaTime;
    if (spellPressed && spellCooldown <= 0.0f)
    {
        castSpell();
        spellCooldown = SPELL_DELAY;
    }

    // scudo: si accende solo se non e' gia' acceso e se si e' ricaricato
    if (shieldTime > 0.0f)
    {
        shieldTime -= deltaTime;
        if (shieldTime <= 0.0f)
            shieldCooldown = SHIELD_COOLDOWN;   // appena si spegne parte la ricarica
    }
    else
    {
        if (shieldCooldown > 0.0f)
            shieldCooldown -= deltaTime;
        else if (shieldPressed)
            shieldTime = SHIELD_DURATION;
    }
    // la bolla segue il mago (sta un po' piu' in alto sulla z, cosi' gli e' sopra)
    shield.position = glm::vec3(player.position.x, player.position.y, 3.0f);

    // dopo un colpo il mago resta intoccabile per un po'
    if (hitTime > 0.0f)
        hitTime -= deltaTime;
}

void Game::updateSpawn(float deltaTime)
{
    // piu' alto il livello, piu' spesso cade qualcosa (ma mai piu' di uno ogni 0.3 secondi)
    float interval = 0.9f - 0.1f * (level - 1);
    if (interval < 0.3f)
        interval = 0.3f;

    spawnTimer += deltaTime;
    if (spawnTimer >= interval)
    {
        spawnTimer = 0.0f;
        spawnItem();
    }
}

void Game::updateItems(float deltaTime)
{
    // ogni oggetto scende (traslazione) e intanto ruota su se stesso:
    // la matrice model cambia a ogni frame, come nell'animazione dell'Example 12
    for (GameObject& item : items)
    {
        item.age += deltaTime;
        item.position.y += item.velocity.y * deltaTime;
        if (item.type == BOCCINO)
            item.position.x = item.startX + sin(item.age * 5.0f) * 1.2f;   // zig-zag a destra e sinistra
        item.angle += item.spin * deltaTime;

        // uscito dallo schermo: non serve piu'
        if (item.position.y < -WORLD_HALF_H - 1.0f)
            item.alive = false;
    }
}

void Game::updateSpells(float deltaTime)
{
    // gli incantesimi salgono dritti
    for (GameObject& s : spells)
    {
        s.position.y += s.velocity.y * deltaTime;
        if (s.position.y > WORLD_HALF_H + 1.0f)
            s.alive = false;
    }
}

// ============================================================
// COLLISIONI
// ============================================================

// true se i rettangoli dei due oggetti si sovrappongono (guardando solo x e y):
// la distanza tra i centri deve essere minore di meta' larghezza + meta' larghezza (e lo stesso per l'altezza)
static bool touching(const GameObject& a, const GameObject& b)
{
    float distX = absValue(a.position.x - b.position.x);
    float distY = absValue(a.position.y - b.position.y);
    return distX < (a.hitSize.x + b.hitSize.x) / 2.0f &&
           distY < (a.hitSize.y + b.hitSize.y) / 2.0f;
}

void Game::checkCollisions()
{
    // 1) incantesimi contro oggetti cattivi (quelli buoni l'incantesimo li attraversa)
    for (GameObject& spell : spells)
    {
        for (GameObject& item : items)
        {
            if (spell.alive && item.alive && isBad(item.type) && touching(spell, item))
            {
                spell.alive = false;
                item.alive = false;
                score += POINTS_DESTROY;
            }
        }
    }

    for (GameObject& item : items)
    {
        if (!item.alive)
            continue;

        // 2) lo scudo acceso blocca gli oggetti cattivi (quelli buoni passano e si prendono)
        if (shieldTime > 0.0f && isBad(item.type) && touching(item, shield))
        {
            item.alive = false;
        }
        // 3) il mago tocca l'oggetto
        else if (touching(item, player))
        {
            catchItem(item);
        }
    }
}

void Game::catchItem(GameObject& item)
{
    item.alive = false;

    if (item.type == PLUFFA)
    {
        score += POINTS_PLUFFA;
        audio.playEffect(getResource("sounds/pluffa.wav"));
    }
    else if (item.type == BOCCINO)
    {
        score += POINTS_BOCCINO;
        audio.playEffect(getResource("sounds/boccino.wav"));
    }
    else if (item.type == POZIONE_VITA)
    {
        // vita in piu', ma non oltre il massimo: in quel caso diventa qualche punto
        if (lives < MAX_LIVES)
            lives++;
        else
            score += POINTS_FULL_LIFE;

        audio.playEffect(getResource("sounds/potion.wav"));
    }
    else if (item.type == BOLIDE)
    {
        audio.playEffect(getResource("sounds/bolide.wav"));
        damagePlayer();
    }
    else if (item.type == POZIONE_VELENO)
    {
        score += POINTS_VELENO;
        if (score < 0)
            score = 0;   // il punteggio non va sotto zero

        audio.playEffect(getResource("sounds/potion.wav"));
    }
}

void Game::damagePlayer()
{
    // niente danno se e' appena stato colpito (lampeggia ancora)
    if (hitTime > 0.0f)
        return;

    lives--;
    hitTime = HIT_PROTECTION;
    if (lives <= 0)
        state = GAME_OVER;
}

// ============================================================
// CREAZIONE DI OGGETTI E INCANTESIMI
// ============================================================

void Game::spawnItem()
{
    GameObject item;
    item.mesh = &cube;

    // che oggetto cade: i bolidi sono i piu' frequenti, il boccino e la pozione verde i piu' rari
    float r = random01();
    if (r < 0.40f)      item.type = BOLIDE;
    else if (r < 0.74f) item.type = PLUFFA;
    else if (r < 0.89f) item.type = POZIONE_VELENO;
    else if (r < 0.97f) item.type = BOCCINO;
    else                item.type = POZIONE_VITA;
    item.texture = texItem[item.type];

    // grandezza: il boccino e' piccolo (e quindi difficile da prendere)
    float s = 0.6f;
    if (item.type == BOLIDE)  s = 0.7f;
    if (item.type == BOCCINO) s = boccinoModel.isLoaded() ? 0.85f : 0.4f;
    if (item.type == POZIONE_VITA && pozioneVitaModel.isLoaded()) s = 0.75f;
    if (item.type == POZIONE_VELENO && pozioneVelenoModel.isLoaded()) s = 0.75f;
    item.size = glm::vec3(s);
    if (item.type == BOCCINO)
        item.hitSize = glm::vec2(0.45f, 0.45f);
    else if (item.type == POZIONE_VITA || item.type == POZIONE_VELENO)
        item.hitSize = glm::vec2(0.55f, 0.55f);
    else
        item.hitSize = glm::vec2(s * 0.9f, s * 0.9f);

    // parte appena sopra lo schermo, in un punto a caso
    float x = (random01() * 2.0f - 1.0f) * (WORLD_HALF_W - 1.0f);
    if (item.type == BOCCINO)
        x = (random01() * 2.0f - 1.0f) * (WORLD_HALF_W - 2.0f);   // lascio spazio per lo zig-zag
    item.position = glm::vec3(x, WORLD_HALF_H + 1.0f, 0.5f);
    item.startX = x;

    // velocita' di caduta: cresce con il livello, il boccino e' il piu' veloce
    float speed = 2.5f + 0.35f * (level - 1);
    if (item.type == BOCCINO) speed *= 1.6f;
    if (item.type == BOLIDE)  speed *= 1.2f;
    if (item.type == POZIONE_VITA || item.type == POZIONE_VELENO) speed *= 0.8f;
    item.velocity = glm::vec2(0.0f, -speed);

    // ogni oggetto ruota attorno a un asse un po' diverso e a una velocita' diversa
    item.rotationAxis = glm::normalize(glm::vec3(random01(), random01(), 0.5f));
    item.spin = 90.0f + random01() * 120.0f;   // tra 90 e 210 gradi al secondo
    item.angle = random01() * 360.0f;

    items.push_back(item);
}

void Game::castSpell()
{
    GameObject spell;
    spell.mesh = &quad;
    spell.texture = texIncantesimo;
    spell.position = glm::vec3(player.position.x, player.position.y + 0.6f, 1.5f);
    spell.size = glm::vec3(0.3f, 0.6f, 1.0f);
    spell.hitSize = glm::vec2(0.3f, 0.6f);
    spell.velocity = glm::vec2(0.0f, SPELL_SPEED);
    spells.push_back(spell);
}

void Game::removeDead(std::vector<GameObject>& list)
{
    for (size_t i = 0; i < list.size(); )
    {
        if (!list[i].alive)
            list.erase(list.begin() + i);
        else
            i++;
    }
}

// ============================================================
// DISEGNO DEL MONDO (3D)
// ============================================================

void Game::drawObject(const GameObject& obj, const glm::vec4& tint)
{
    // Trasformazioni geometriche
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, obj.position);
    model = glm::rotate(model, glm::radians(obj.angle), obj.rotationAxis);
    model = glm::scale(model, obj.size);

    // --- rendering dei modelli 3D (Pluffa, Bolide, Boccino, Pozioni) ---
    const Model* model3D = nullptr;

// Scopa del giocatore
if (&obj == &player && scopaModel.isLoaded())
{
    model3D = &scopaModel;
}

// Oggetti che cadono
else if (obj.mesh == &cube)
{
    if (obj.type == PLUFFA && pluffaModel.isLoaded())
        model3D = &pluffaModel;
    else if (obj.type == BOLIDE && bolideModel.isLoaded())
        model3D = &bolideModel;
    else if (obj.type == BOCCINO && boccinoModel.isLoaded())
        model3D = &boccinoModel;
    else if (obj.type == POZIONE_VITA && pozioneVitaModel.isLoaded())
        model3D = &pozioneVitaModel;
    else if (obj.type == POZIONE_VELENO && pozioneVelenoModel.isLoaded())
        model3D = &pozioneVelenoModel;
}

    if (model3D != nullptr)
    {
        modelShader.use();

        // Matrici di trasformazione
        modelShader.setMat4("projection", projection);
        modelShader.setMat4("view", view);
        modelShader.setMat4("model", model);

        // Posizione della sorgente luminosa
        modelShader.setVec3(
            "lightPos", glm::vec3(-3.0f, 5.0f, 8.0f)
        );

        // Colore della luce
        modelShader.setVec3(
            "lightColor", glm::vec3(1.0f, 1.0f, 1.0f)
        );

        // Direzione della camera ortografica
        modelShader.setVec3(
            "viewDirection", glm::vec3(0.0f, 0.0f, 1.0f)
        );

        // Disegno il modello importato
        model3D->draw(modelShader);

        // Ripristino lo shader originale
        shader.use();

        return;
    }

    // --- Rendering originale degli altri oggetti ---
    shader.setMat4("model", model);
    shader.setVec4("tint", tint);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, obj.texture);

    drawMesh(*obj.mesh);
}

void Game::drawWorld()
{
    shader.use();
    shader.setMat4("projection", projection);
    shader.setMat4("view", view);

    // --- oggetti "pieni" ---
    drawObject(background);
    for (const GameObject& item : items)
        drawObject(item);
    for (const GameObject& s : spells)
        drawObject(s);

    // mago: lampeggia (un frame si' e uno no, ogni decimo di secondo) se e' appena stato colpito
    bool blinkOff = hitTime > 0.0f && static_cast<int>(hitTime * 10.0f) % 2 == 0;
    if (!blinkOff)
        drawObject(player);

    // --- oggetti trasparenti, per ultimi (come nell'Example5 della cartella "esempi") ---
    // non scrivono la profondita', cosi' non "coprono" quello che c'e' dietro
    if (shieldTime > 0.0f && state != MENU)
    {
        glDepthMask(GL_FALSE);
        drawObject(shield);
        glDepthMask(GL_TRUE);
    }
}

void Game::drawVeil(float alpha)
{
    // lo stesso quadrato dello sfondo, ma nero semitrasparente e davanti a tutto
    shader.use();
    GameObject veil = background;
    veil.position.z = 4.0f;
    glDepthMask(GL_FALSE);
    drawObject(veil, glm::vec4(0.0f, 0.0f, 0.0f, alpha));
    glDepthMask(GL_TRUE);
}

// ============================================================
// DISEGNO DI SCRITTE E PULSANTI (2D)
// ============================================================

void Game::drawText(const std::string& text, float x, float y, float scale, glm::vec3 color)
{
    // prima l'ombra nera spostata di 2 pixel, poi la scritta vera sopra
    RenderText(textShader, text, x + 2.0f, y - 2.0f, scale, glm::vec3(0.0f));
    RenderText(textShader, text, x, y, scale, color);
}

void Game::drawTextCentered(const std::string& text, float y, float scale, glm::vec3 color)
{
    float x = (UI_WIDTH - TextWidth(text, scale)) / 2.0f;
    drawText(text, x, y, scale, color);
}

void Game::drawButton(const Button& button, const std::string& label)
{
    // immagine diversa se il mouse ci sta sopra (come lo StartButton del template)
    unsigned int texture = button.selected ? texBottoneSelezionato : texBottone;
    sprites.DrawSprite(texture, glm::vec2(button.x, button.y), glm::vec2(button.width, button.height));

    // scritta al centro del pulsante
    float scale = 0.8f;
    float textX = button.x + (button.width - TextWidth(label, scale)) / 2.0f;
    float textY = button.y + button.height / 2.0f - 14.0f;
    drawText(label, textX, textY, scale, COLOR_WHITE);
}

void Game::drawHUD()
{
    // punti in alto a sinistra
    drawText("Punti: " + std::to_string(score), 20.0f, 680.0f, 0.7f, COLOR_WHITE);

    // vite: un cuore per ogni vita, sotto ai punti
    for (int i = 0; i < lives; i++)
        sprites.DrawSprite(texCuore, glm::vec2(20.0f + i * 40.0f, 615.0f), glm::vec2(34.0f, 34.0f));

    // livello in alto a destra
    std::string levelText = "Livello " + std::to_string(level);
    drawText(levelText, UI_WIDTH - 20.0f - TextWidth(levelText, 0.7f), 680.0f, 0.7f, COLOR_WHITE);

    // stato dello scudo in basso a sinistra
    std::string shieldText;
    glm::vec3 shieldColor;
    if (shieldTime > 0.0f)
    {
        shieldText = "Scudo attivo";
        shieldColor = COLOR_CYAN;
    }
    else if (shieldCooldown > 0.0f)
    {
        // secondi che mancano, arrotondati per eccesso (2.3 -> 3)
        int secondsLeft = static_cast<int>(shieldCooldown) + 1;
        shieldText = "Scudo in ricarica: " + std::to_string(secondsLeft);
        shieldColor = COLOR_LIGHT;
    }
    else
    {
        shieldText = "Scudo pronto (C)";
        shieldColor = COLOR_GREEN;
    }
    drawText(shieldText, 20.0f, 20.0f, 0.55f, shieldColor);

    // all'inizio di ogni livello
    if (levelBannerTime > 0.0f)
        drawTextCentered("Livello " + std::to_string(level), 330.0f, 1.4f, COLOR_GOLD);
}

void Game::drawLegend(float y)
{
    // due righe: oggetti da prendere (verde) e da evitare (rosso), ognuno con la sua icona.
    // Prima calcolo quanto e' larga ogni riga, cosi' la posso centrare.
    const float scale = 0.5f;
    const float icon = 42.0f;     // grandezza dell'icona in pixel
    const float gap = 8.0f;       // spazio tra icona e scritta
    const float space = 40.0f;    // spazio tra un oggetto e l'altro

    int goodTypes[3] = { PLUFFA, BOCCINO, POZIONE_VITA };
    std::string goodLabels[3] = { "Pluffa +10", "Boccino +150", "Pozione verde +1 vita" };
    int badTypes[2] = { BOLIDE, POZIONE_VELENO };
    std::string badLabels[2] = { "Bolide -1 vita", "Pozione viola -50" };

    for (int row = 0; row < 2; row++)
    {
        std::string title = (row == 0) ? "PRENDI:" : "EVITA:";
        glm::vec3 color = (row == 0) ? COLOR_GREEN : COLOR_RED;
        int count = (row == 0) ? 3 : 2;
        int* types = (row == 0) ? goodTypes : badTypes;
        std::string* labels = (row == 0) ? goodLabels : badLabels;
        float rowY = y - row * 50.0f;

        float width = TextWidth(title, scale);
        for (int i = 0; i < count; i++)
            width += space + icon + gap + TextWidth(labels[i], scale);

        float x = (UI_WIDTH - width) / 2.0f;
        drawText(title, x, rowY, scale, color);
        x += TextWidth(title, scale) + space;
        for (int i = 0; i < count; i++)
{
    // Oggetto 3D temporaneo per la legenda
    GameObject preview;

    preview.mesh = &cube;
    preview.type = types[i];
    preview.texture = texItem[types[i]];

    // Conversione da coordinate dello schermo
    // a coordinate del mondo di gioco
    float worldX =
        (x + icon / 2.0f) / UI_WIDTH
        * (WORLD_HALF_W * 2.0f) - WORLD_HALF_W;

    float worldY =
        (rowY - 8.0f + icon / 2.0f) / UI_HEIGHT
        * (WORLD_HALF_H * 2.0f) - WORLD_HALF_H;

    preview.position = glm::vec3(
        worldX, worldY, 0.0f
    );

    // Dimensione del modello
    float modelSize =
        icon / UI_WIDTH * (WORLD_HALF_W * 2.0f);

    preview.size = glm::vec3(modelSize);

    // Rotazione del modello
    preview.rotationAxis = glm::vec3(0.0f, 1.0f, 0.0f);
    preview.angle = 25.0f;

    // Disegno il modello 3D
    glEnable(GL_DEPTH_TEST);

    shader.use();
    drawObject(preview);

    glDisable(GL_DEPTH_TEST);

    // Scritta accanto al modello
    x += icon + gap;
    drawText(labels[i], x, rowY, scale, COLOR_WHITE);
    x += TextWidth(labels[i], scale) + space;
}
    }
}

void Game::drawMenu()
{
    drawTextCentered("QUIDDITCH HOGWARTS", 600.0f, 1.6f, COLOR_GOLD);
    drawTextCentered("Prendi gli oggetti buoni e schiva quelli cattivi", 545.0f, 0.6f, COLOR_WHITE);

    drawLegend(480.0f);

    drawButton(playButton, "GIOCA");
    drawTextCentered("Premi Invio o clicca GIOCA", 265.0f, 0.5f, COLOR_LIGHT);

    // comandi
    drawTextCentered("WASD: muovi il mago", 200.0f, 0.5f, COLOR_WHITE);
    drawTextCentered("Spazio / clic sinistro: incantesimo (distrugge gli oggetti cattivi)", 165.0f, 0.5f, COLOR_WHITE);
    drawTextCentered("C: scudo     P: pausa     ESC: esci", 130.0f, 0.5f, COLOR_WHITE);
}

void Game::drawPause()
{
    drawTextCentered("PAUSA", 400.0f, 1.6f, COLOR_GOLD);
    drawTextCentered("Premi P per continuare", 330.0f, 0.7f, COLOR_WHITE);
}

void Game::drawGameOver()
{
    drawTextCentered("GAME OVER", 520.0f, 1.8f, COLOR_RED);
    drawTextCentered("Punteggio: " + std::to_string(score), 440.0f, 0.9f, COLOR_WHITE);
    drawTextCentered("Livello raggiunto: " + std::to_string(level), 390.0f, 0.7f, COLOR_LIGHT);

    drawButton(restartButton, "RICOMINCIA");
    drawTextCentered("Premi Invio o clicca RICOMINCIA     ESC per uscire", 200.0f, 0.5f, COLOR_LIGHT);
}

// ============================================================
// DISEGNO DI TUTTO (ogni frame)
// ============================================================

void Game::render()
{
    // pulisco colore E profondita' (depth test, Example 14)
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 1) il mondo (campo, oggetti che cadono, incantesimi, mago)
    drawWorld();

    // 2) velo scuro se non stiamo giocando (piu' scuro nel menu, cosi' il titolo si legge bene)
    if (state == MENU)
        drawVeil(0.7f);
    else if (state != PLAYING)
        drawVeil(0.6f);

    // 3) scritte e pulsanti sopra a tutto: per il 2D non serve la profondita'
    glDisable(GL_DEPTH_TEST);
    if (state == MENU)
        drawMenu();
    else if (state == PLAYING)
        drawHUD();
    else if (state == PAUSED)
    {
        drawHUD();
        drawPause();
    }
    else if (state == GAME_OVER)
        drawGameOver();
    glEnable(GL_DEPTH_TEST);
}

void Game::shutdown()
{
    pluffaModel.clear();
    bolideModel.clear();
    boccinoModel.clear();
    pozioneVitaModel.clear();
    pozioneVelenoModel.clear();
    scopaModel.clear();
    audio.shutdown();
    if (modelShader.ID != 0)
    {
        glDeleteProgram(modelShader.ID);
        modelShader.ID = 0;
    }
}
