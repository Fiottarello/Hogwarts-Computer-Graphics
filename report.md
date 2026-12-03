# Quidditch Hogwarts – Interactive Application Report

## 1. Game Logic

The player controls a wizard on a broomstick. The objective is to achieve the highest possible score while avoiding dangerous objects.

**Game objects:**

- Red cube (Quaffle): adds 10 points.
- Black cube (Bludger): removes one life.
- Golden Snitch: adds 150 points.
- Health Potion: restores one life.
- Poison Potion: removes 50 points.

**Game mechanics:**

- Spells destroy dangerous objects.
- The shield temporarily protects the player.
- Collisions are detected using bounding boxes.
- Difficulty increases with object speed and spawn frequency.
- The game ends when the player loses all lives.
- The player can start, pause and restart the game.

## 2. Input Handling

Keyboard and mouse events are handled using GLFW.

**Keyboard:**

- W, A, S, D: move the broomstick.
- Space: cast a spell.
- C: activate the shield.
- P: pause/resume the game.
- Enter: start/restart the game.
- Esc: close the application.

**Mouse:**

- Left click: cast a spell or interact with menu buttons.
- Cursor movement: highlight interactive buttons.

## 3. Geometric Transformations

- Falling cubes: translation and rotation.
- Broomstick: translation and rotation when moving horizontally.
- Golden Snitch: translation with sinusoidal horizontal movement.
- Spells: upward translation.
- Shield: translation following the player.
- Game objects: scaling to obtain different sizes.

Transformations are implemented using GLM. Animations use delta time to ensure frame-rate-independent movement.

## 4. Geometry and Textures

- Falling objects are represented by textured cubes.
- The wizard, background and spells are represented by textured quadrilaterals.
- The shield uses transparency through alpha blending.
- Text and game statistics are rendered using FreeType.

The application is developed in C++ using OpenGL, GLFW, GLAD and GLM.