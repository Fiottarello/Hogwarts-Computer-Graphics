// Button.h
// Un pulsante cliccabile, come quello "Start" del template del corso.
// Contiene solo dove sta, quanto e' grande e in che stato e':
//  - selected = il mouse ci sta sopra (si disegna l'immagine "selezionata")
//  - clicked  = il tasto del mouse e' premuto sopra al pulsante
// Il disegno lo fa la classe Game con lo SpriteRenderer.

#ifndef BUTTON_H
#define BUTTON_H

class Button
{
public:
    Button() {}
    Button(float x, float y, float width, float height)
        : x(x), y(y), width(width), height(height) {}

    // true se il punto (mx, my) e' dentro al pulsante
    bool contains(float mx, float my) const
    {
        return mx > x && mx < x + width && my > y && my < y + height;
    }

    float x = 0.0f;        // angolo in basso a sinistra (in pixel)
    float y = 0.0f;
    float width = 1.0f;
    float height = 1.0f;
    bool selected = false;
    bool clicked = false;
};

#endif
