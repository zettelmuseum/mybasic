# MY-BASIC Android controls

The play area can be expanded to immersive full screen with the ⛶ control in its upper-right corner. Tap × or press Android Back to return to the editor.

## BASIC-drawn virtual buttons

Virtual controls are drawn by the program, not supplied by a fixed Android gamepad:

    ' id, x, y, width, height, label, optional ARGB color
    VIRTUAL_BUTTON(1, 8, SCREENHEIGHT() - 54, 72, 46, "LEFT")
    VIRTUAL_BUTTON(2, 88, SCREENHEIGHT() - 54, 72, 46, "RIGHT")

Call VIRTUAL_BUTTON on every frame after GFX_CLS, because drawing commands are replaced when the next frame is cleared. Button positions and sizes are in pixels relative to the game surface. When pressed, the button's id is returned by WAITKEY.

## Touch input

- TOUCHX() and TOUCHY() return the current touch position in game-surface pixels.
- TOUCHSTARTX() and TOUCHSTARTY() return the position where the current gesture began.
- TOUCHDOWN() is 1 while a finger is on the play surface.
- A tap generates key 5; a swipe generates 1 (up), 2 (down), 3 (left) or 4 (right).
- Escape / Android Back outside full-screen mode generates key 6.

Virtual-button IDs can be any integer from 1 to 255. The program chooses the meaning of each ID.
