# Quidditch Hogwarts - Report 

Features introduced for this last deliberable:

## - Implementing a complete lighting model for at least one object

As a simple lighting model we added a light source that illuminates all objects that appear in the scene.
The light is positioned outside the scene (on top of it) and it's a point light source.
It uses the Phong lighting model to simulate the light interaction with the objects.

## - Presenting animated 3D models imported through Assimp

With the Assimp library we imported the game models we made in Blender, such as Boccino. Bolide and Pluffa and used them to replace the placeholder cubes we had in the previous deliberable.
By converting the models in .glb format we were aable to import the objects directly with also their textures in a single file.

## - Including sounds and dynamic text.

For the sounds part we added a background music that plays when you start the game. We also added several sound effects that are played in specific events during the gameplay.
We added sound effects for the following events: uplifting sounds when you catch a Snitch (Boccino) or a Quaffle (Pluffa), a bottle sound when you take any potion and a hit sound when you get hit by a Bludger (Bolide).

The dynamic text is immediately used to show the control and goals of the game at the start.
Constrantly updating text shows the score and lives left of the player.
Pop-up text appear to indicate to the player that a new level has been reached and that the game will get toughter.