# Quidditch Hogwarts – Interactive Application Report

## 1. Application Overview

Quidditch Hogwarts is an interactive arcade game inspired by the Harry Potter universe and classic arcade games such as Galaga.

The player controls a wizard flying on a broomstick within a Quidditch field. The main objective is to collect beneficial objects, avoid dangerous ones and survive for as long as possible while achieving the highest possible score.

The application was developed in C++ using OpenGL 3.3, GLFW for window and input management, GLAD for loading OpenGL functions, GLM for mathematical operations, FreeType for text rendering and stb_image for texture loading.

## 2. Playable Application and Game Logic

The application implements a complete playable game loop with progressively increasing difficulty.

Different objects are randomly generated at the top of the screen and move towards the player. Each object has a specific effect:

- **Quaffle:** increases the player's score by 10 points.
- **Golden Snitch:** increases the score by 150 points and follows a more challenging movement pattern.
- **Bludger:** causes the player to lose one life.
- **Health Potion:** restores one life, up to a maximum number of lives.
- **Poison Potion:** decreases the player's score by 50 points.

The player can defend themselves using a magic wand to cast a spell that destroy harmful objects or by activating a temporary protective shield. Both abilities are regulated by timers to balance the gameplay.

Collisions are detected through rectangular bounding boxes, allowing the application to determine interactions between the player, falling objects, spells and the shield.

The difficulty increases over time through a level progression system that increases both the falling speed and the spawn frequency of objects.

The application also implements four different game states: main menu, playing, pause and game over. When the player loses all their lives, the final score and reached level are displayed, and the game can be restarted.

## 3. Keyboard and Mouse Input Handling

The application handles both keyboard and mouse input through GLFW.

Keyboard controls allow the player to perform the following actions:


- W, A, S, D -> Move the wizard vertically and horizontally 
- Space -> Cast a spell 
- C -> Activate the protective shield 
- P -> Pause or resume the game 
- Enter -> Start or restart the game 
- Esc -> Close the application 

Mouse interaction is also supported:

- Left-clicking during gameplay casts a spell.
- Moving the cursor over interactive buttons changes their visual appearance.
- Clicking the Play or Restart buttons changes the game state.

Keyboard and mouse button states are processed during the game loop, while cursor movement is handled through a GLFW callback.

The application distinguishes between continuous inputs, such as movement, and single-press inputs, such as pausing the game, to prevent unintended repeated actions.

## 4. Geometric Transformations and Animations

Translation, rotation and scaling are implemented using GLM and combined into model matrices that are passed to the vertex shaders.

### Translation

Translation is used to animate the positions of several game elements:

- The wizard moves according to keyboard input.
- Falling objects move vertically across the playing field.
- Spells travel upwards from the player's position.
- The protective shield follows the player's movement.
- The Golden Snitch combines vertical movement with a sinusoidal horizontal trajectory.

### Rotation

Falling objects continuously rotate around different three-dimensional axes while moving across the screen.

The wizard also rotates slightly when moving horizontally, simulating the inclination of the broomstick. This rotation is smoothly interpolated to avoid abrupt changes in orientation.

### Scaling

Scaling transformations are used to assign different dimensions to game objects. For example, the Golden Snitch is smaller than the Bludger, making it more challenging to collect.

Each object's model matrix is constructed by combining translation, rotation and scaling:

**M = T × R × S**

The resulting matrix is combined with the view and projection matrices to determine the final position of each vertex.

Animations and movement are updated using delta time, making them independent of the frame rate.

## 5. Geometry, Textures and Rendering

The application uses simple geometric primitives rather than complex three-dimensional models.

Falling objects are represented by textured cubes, while other elements, such as the wizard, spells and background, are rendered using textured planar geometry.

Each game object has a dedicated texture that makes it visually recognizable and consistent with the Quidditch theme.

The rendering system also includes:

- Texture mapping using UV coordinates.
- Vertex and fragment shaders.
- Depth testing for correct object visibility.
- Alpha blending for transparent elements.
- Text rendering through FreeType.
- A heads-up display showing the current score, remaining lives, level and shield status.

The protective shield is rendered as a transparent element, while the wizard temporarily blinks after receiving damage to provide visual feedback.
