' TETRIS - Arrow keys or on-screen arrows. Z rotates the piece.
cols = 10
rows = 16
btnh = SCREENHEIGHT() / 8
cell = (SCREENHEIGHT() - btnh - 40) / rows
IF cell > SCREENWIDTH() / 12 THEN cell = SCREENWIDTH() / 12 ENDIF
IF cell < 8 THEN cell = 8 ENDIF
originx = (SCREENWIDTH() - cols * cell) / 2
top = (SCREENHEIGHT() - btnh - rows * cell) / 2

DIM BOARD(160)
DIM PX(4)
DIM PY(4)
score = 0
alive = 1

DEF COLLIDES(testx, testy)
    hit = 0
    FOR k = 0 TO 3
        ax = testx + PX(k)
        ay = testy + PY(k)
        IF ax < 0 OR ax >= 10 OR ay >= 16 THEN hit = 1 ENDIF
        IF ax >= 0 AND ax < 10 AND ay >= 0 AND ay < 16 THEN
            IF BOARD(ay * 10 + ax) <> 0 THEN hit = 1 ENDIF
        ENDIF
    NEXT k
    RETURN hit
ENDDEF

WHILE alive = 1
    piece = ANDROID_RANDOM(3)
    IF piece = 0 THEN
        PX(0)=0
        PY(0)=0
        PX(1)=1
        PY(1)=0
        PX(2)=0
        PY(2)=1
        PX(3)=1
        PY(3)=1
    ENDIF
    IF piece = 1 THEN
        PX(0)=0
        PY(0)=0
        PX(1)=1
        PY(1)=0
        PX(2)=2
        PY(2)=0
        PX(3)=3
        PY(3)=0
    ENDIF
    IF piece = 2 THEN
        PX(0)=1
        PY(0)=0
        PX(1)=0
        PY(1)=1
        PX(2)=1
        PY(2)=1
        PX(3)=2
        PY(3)=1
    ENDIF

    piece_x = 3
    piece_y = 0
    IF COLLIDES(piece_x, piece_y) = 1 THEN alive = 0 ENDIF
    falling = 1
    WHILE falling = 1 AND alive = 1
        key = WAITKEY(330)
        IF key = 6 THEN
            alive = 0
            falling = 0
        ENDIF
        tx = piece_x
        ty = piece_y
        IF key = 3 THEN tx = piece_x - 1 ENDIF
        IF key = 4 THEN tx = piece_x + 1 ENDIF
        IF key = 2 THEN ty = piece_y + 1 ENDIF
        IF key = 8 THEN
            FOR k = 0 TO 3
                oldx = PX(k)
                PX(k) = 2 - PY(k)
                PY(k) = oldx
            NEXT k
            IF COLLIDES(piece_x, piece_y) = 1 THEN
                FOR k = 0 TO 3
                    oldx = PX(k)
                    PX(k) = PY(k)
                    PY(k) = 2 - oldx
                NEXT k
            ENDIF
        ENDIF
        IF COLLIDES(tx, ty) = 0 THEN
            piece_x = tx
            piece_y = ty
        ELSE
            IF ty > piece_y OR key = 2 THEN falling = 0 ENDIF
        ENDIF

        IF falling = 1 THEN
            IF COLLIDES(piece_x, piece_y + 1) = 0 THEN
                piece_y = piece_y + 1
            ELSE
                falling = 0
            ENDIF
        ENDIF

        GFX_CLS(-15724528)
        GFX_TEXT(8, 22, "TETRIS   SCORE " + ANDROID_STR(score), -1, 17)
        GFX_RECT(originx - 2, top - 2, cols * cell + 4, rows * cell + 4, -8947849)
        GFX_RECT(originx, top, cols * cell, rows * cell, -15198184)
        FOR yy = 0 TO rows - 1
            FOR xx = 0 TO cols - 1
                IF BOARD(yy * 10 + xx) <> 0 THEN
                    GFX_RECT(originx + xx * cell + 1, top + yy * cell + 1, cell - 2, cell - 2, -10053249)
                ENDIF
            NEXT xx
        NEXT yy
        FOR k = 0 TO 3
            GFX_RECT(originx + (piece_x + PX(k)) * cell + 1, top + (piece_y + PY(k)) * cell + 1, cell - 2, cell - 2, -256)
        NEXT k
        btnw = SCREENWIDTH() / 4 - 8
        btny = SCREENHEIGHT() - btnh - 4
        VIRTUAL_BUTTON(3, 4, btny, btnw, btnh, "LEFT")
        VIRTUAL_BUTTON(4, btnw + 12, btny, btnw, btnh, "RIGHT")
        VIRTUAL_BUTTON(2, btnw * 2 + 20, btny, btnw, btnh, "DOWN")
        VIRTUAL_BUTTON(8, btnw * 3 + 28, btny, btnw, btnh, "ROTATE")
    WEND

    FOR k = 0 TO 3
        ax = piece_x + PX(k)
        ay = piece_y + PY(k)
        IF ay >= 0 AND ay < rows AND ax >= 0 AND ax < cols THEN BOARD(ay * 10 + ax) = 1 ENDIF
    NEXT k

    row = rows - 1
    WHILE row >= 0
        full = 1
        FOR xx = 0 TO cols - 1
            IF BOARD(row * 10 + xx) = 0 THEN full = 0 ENDIF
        NEXT xx
        IF full = 1 THEN
            FOR yy = row TO 1 STEP -1
                FOR xx = 0 TO cols - 1
                    BOARD(yy * 10 + xx) = BOARD((yy - 1) * 10 + xx)
                NEXT xx
            NEXT yy
            FOR xx = 0 TO cols - 1
                BOARD(xx) = 0
            NEXT xx
            score = score + 100
            ANDROID_VIBRATE(45)
        ELSE
            row = row - 1
        ENDIF
    WEND
WEND

GFX_CLS(-15724528)
GFX_TEXT(20, SCREENHEIGHT() / 2, "GAME OVER", -1, 24)
GFX_TEXT(20, SCREENHEIGHT() / 2 + 34, "Score " + ANDROID_STR(score), -1, 18)
