' SNAKE - Arrow keys, WASD, swipe, or the on-screen arrows.
' Game loop runs in BASIC. Graphics use Android's Canvas.

cols = 18
rows = 12
cell = SCREENWIDTH() / cols
btnh = SCREENHEIGHT() / 8
IF cell > (SCREENHEIGHT() - btnh - 12) / rows THEN cell = (SCREENHEIGHT() - btnh - 12) / rows ENDIF
IF cell < 8 THEN cell = 8 ENDIF
originx = (SCREENWIDTH() - cols * cell) / 2
top = (SCREENHEIGHT() - btnh - rows * cell) / 2

DIM SX(500)
DIM SY(500)
length = 5
FOR i = 0 TO length - 1
    SX(i) = 8 - i
    SY(i) = 7
NEXT i
direction = 4
foodx = 13
foody = 7
score = 0
alive = 1

WHILE alive = 1
    key = WAITKEY(135)
    IF key = 6 THEN alive = 0 ENDIF
    IF key = 1 AND direction <> 2 THEN direction = 1 ENDIF
    IF key = 2 AND direction <> 1 THEN direction = 2 ENDIF
    IF key = 3 AND direction <> 4 THEN direction = 3 ENDIF
    IF key = 4 AND direction <> 3 THEN direction = 4 ENDIF

    nx = SX(0)
    ny = SY(0)
    IF direction = 1 THEN ny = ny - 1 ENDIF
    IF direction = 2 THEN ny = ny + 1 ENDIF
    IF direction = 3 THEN nx = nx - 1 ENDIF
    IF direction = 4 THEN nx = nx + 1 ENDIF

    IF nx < 0 OR nx >= cols OR ny < 0 OR ny >= rows THEN alive = 0 ENDIF
    FOR i = 0 TO length - 1
        IF SX(i) = nx AND SY(i) = ny THEN alive = 0 ENDIF
    NEXT i

    IF nx = foodx AND ny = foody THEN
        length = length + 1
        score = score + 10
        foodx = ANDROID_RANDOM(cols)
        foody = ANDROID_RANDOM(rows)
        ANDROID_VIBRATE(35)
    ENDIF

    FOR i = length - 1 TO 1 STEP -1
        SX(i) = SX(i - 1)
        SY(i) = SY(i - 1)
    NEXT i
    SX(0) = nx
    SY(0) = ny

    GFX_CLS(-15724528)
    GFX_TEXT(8, 24, "SNAKE   SCORE " + ANDROID_STR(score), -1, 18)
    FOR i = 0 TO length - 1
        GFX_RECT(originx + SX(i) * cell + 1, top + SY(i) * cell + 1, cell - 2, cell - 2, -11480500)
    NEXT i
    GFX_RECT(originx + foodx * cell + 3, top + foody * cell + 3, cell - 6, cell - 6, -65536)
    btnw = SCREENWIDTH() / 4 - 8
    btny = SCREENHEIGHT() - btnh - 4
    VIRTUAL_BUTTON(1, 4, btny, btnw, btnh, "UP")
    VIRTUAL_BUTTON(2, btnw + 12, btny, btnw, btnh, "DOWN")
    VIRTUAL_BUTTON(3, btnw * 2 + 20, btny, btnw, btnh, "LEFT")
    VIRTUAL_BUTTON(4, btnw * 3 + 28, btny, btnw, btnh, "RIGHT")
WEND

GFX_TEXT(16, SCREENHEIGHT() / 2, "GAME OVER - SCORE " + ANDROID_STR(score), -1, 22)
GFX_TEXT(16, SCREENHEIGHT() / 2 + 34, "Press Run to play again", -1, 16)
ANDROID_BEEP()
