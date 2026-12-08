' MATCH-3 - Drag a tile to an adjacent cell, or tap two adjacent tiles.
' Touch coordinates are supplied by the Android GameView.
cols = 7
rows = 7
DIM BOARD(49)
DIM MARKED(49)
score = 0
selected = 0
alive = 1

cell = SCREENWIDTH() / cols
IF cell > (SCREENHEIGHT() - 64) / rows THEN cell = (SCREENHEIGHT() - 64) / rows ENDIF
IF cell < 10 THEN cell = 10 ENDIF
originx = (SCREENWIDTH() - cell * cols) / 2
originy = (SCREENHEIGHT() - cell * rows - 38) / 2

' Build a starting board without any immediate horizontal or vertical matches.
FOR y = 0 TO rows - 1
    FOR x = 0 TO cols - 1
        ready = 0
        WHILE ready = 0
            candidate = ANDROID_RANDOM(5) + 1
            ready = 1
            IF x >= 2 THEN
                IF BOARD(y * cols + x - 1) = candidate AND BOARD(y * cols + x - 2) = candidate THEN ready = 0 ENDIF
            ENDIF
            IF y >= 2 THEN
                IF BOARD((y - 1) * cols + x) = candidate AND BOARD((y - 2) * cols + x) = candidate THEN ready = 0 ENDIF
            ENDIF
        WEND
        BOARD(y * cols + x) = candidate
    NEXT x
NEXT y

DEF FIND_MATCHES()
    matches = 0
    FOR i = 0 TO 48
        MARKED(i) = 0
    NEXT i
    FOR y = 0 TO 6
        FOR x = 0 TO 4
            at = y * 7 + x
            value = BOARD(at)
            IF value > 0 THEN
                IF BOARD(at + 1) = value AND BOARD(at + 2) = value THEN
                    MARKED(at) = 1
                    MARKED(at + 1) = 1
                    MARKED(at + 2) = 1
                    matches = matches + 1
                ENDIF
            ENDIF
        NEXT x
    NEXT y
    FOR x = 0 TO 6
        FOR y = 0 TO 4
            at = y * 7 + x
            value = BOARD(at)
            IF value > 0 THEN
                IF BOARD(at + 7) = value AND BOARD(at + 14) = value THEN
                    MARKED(at) = 1
                    MARKED(at + 7) = 1
                    MARKED(at + 14) = 1
                    matches = matches + 1
                ENDIF
            ENDIF
        NEXT y
    NEXT x
    RETURN matches
ENDDEF

WHILE alive = 1
    key = WAITKEY(70)
    IF key = 6 THEN alive = 0 ENDIF

    IF key = 5 OR key = 1 OR key = 2 OR key = 3 OR key = 4 THEN
        IF key = 5 THEN
            tapx = TOUCHX()
            tapy = TOUCHY()
        ELSE
            tapx = TOUCHSTARTX()
            tapy = TOUCHSTARTY()
        ENDIF

        tilex = -1
        tiley = -1
        FOR y = 0 TO rows - 1
            FOR x = 0 TO cols - 1
                IF tapx >= originx + x * cell AND tapx < originx + (x + 1) * cell THEN tilex = x ENDIF
                IF tapy >= originy + y * cell AND tapy < originy + (y + 1) * cell THEN tiley = y ENDIF
            NEXT x
        NEXT y

        IF tilex >= 0 AND tiley >= 0 THEN
            doswap = 0
            targetx = tilex
            targety = tiley
            IF key = 5 THEN
                IF selected = 0 THEN
                    selected = 1
                    selectx = tilex
                    selecty = tiley
                ELSE
                    dx = tilex - selectx
                    dy = tiley - selecty
                    IF (dx = 1 OR dx = -1) AND dy = 0 THEN doswap = 1 ENDIF
                    IF (dy = 1 OR dy = -1) AND dx = 0 THEN doswap = 1 ENDIF
                    IF doswap = 0 THEN
                        selectx = tilex
                        selecty = tiley
                    ENDIF
                ENDIF
            ELSE
                selectx = tilex
                selecty = tiley
                IF key = 1 THEN targety = tiley - 1 ENDIF
                IF key = 2 THEN targety = tiley + 1 ENDIF
                IF key = 3 THEN targetx = tilex - 1 ENDIF
                IF key = 4 THEN targetx = tilex + 1 ENDIF
                IF targetx >= 0 AND targetx < cols AND targety >= 0 AND targety < rows THEN doswap = 1 ENDIF
            ENDIF

            IF doswap = 1 THEN
                first = selecty * cols + selectx
                second = targety * cols + targetx
                temp = BOARD(first)
                BOARD(first) = BOARD(second)
                BOARD(second) = temp

                found = FIND_MATCHES()
                IF found = 0 THEN
                    temp = BOARD(first)
                    BOARD(first) = BOARD(second)
                    BOARD(second) = temp
                    selected = 1
                    selectx = targetx
                    selecty = targety
                ELSE
                    WHILE found > 0
                        FOR i = 0 TO 48
                            IF MARKED(i) = 1 THEN
                                score = score + BOARD(i) * 10
                                BOARD(i) = 0
                            ENDIF
                        NEXT i

                        ' Compact every column downwards and refill the empty spaces.
                        FOR x = 0 TO cols - 1
                            writey = rows - 1
                            FOR y = rows - 1 TO 0 STEP -1
                                at = y * cols + x
                                IF BOARD(at) <> 0 THEN
                                    writeat = writey * cols + x
                                    BOARD(writeat) = BOARD(at)
                                    IF writey <> y THEN BOARD(at) = 0 ENDIF
                                    writey = writey - 1
                                ENDIF
                            NEXT y
                            IF writey >= 0 THEN
                                FOR y = writey TO 0 STEP -1
                                    BOARD(y * cols + x) = ANDROID_RANDOM(5) + 1
                                NEXT y
                            ENDIF
                        NEXT x
                        found = FIND_MATCHES()
                    WEND
                    selected = 0
                    ANDROID_VIBRATE(25)
                ENDIF
            ENDIF
        ENDIF
    ENDIF

    GFX_CLS(-15724528)
    GFX_TEXT(10, 23, "MATCH-3   SCORE " + ANDROID_STR(score), -1, 18)
    GFX_RECT(originx - 3, originy - 3, cell * cols + 6, cell * rows + 6, -8947849)
    FOR y = 0 TO rows - 1
        FOR x = 0 TO cols - 1
            at = y * cols + x
            value = BOARD(at)
            GFX_RECT(originx + x * cell + 1, originy + y * cell + 1, cell - 2, cell - 2, -13882324)
            tilecolor = -65536
            IF value = 2 THEN tilecolor = -256 ENDIF
            IF value = 3 THEN tilecolor = -16711936 ENDIF
            IF value = 4 THEN tilecolor = -16776961 ENDIF
            IF value = 5 THEN tilecolor = -65281 ENDIF
            GFX_CIRCLE(originx + x * cell + cell / 2, originy + y * cell + cell / 2, cell / 2 - 4, tilecolor)
        NEXT x
    NEXT y
    IF selected = 1 THEN
        GFX_LINE(originx + selectx * cell + 2, originy + selecty * cell + 2, originx + (selectx + 1) * cell - 2, originy + selecty * cell + 2, -1, 3)
        GFX_LINE(originx + selectx * cell + 2, originy + (selecty + 1) * cell - 2, originx + (selectx + 1) * cell - 2, originy + (selecty + 1) * cell - 2, -1, 3)
        GFX_LINE(originx + selectx * cell + 2, originy + selecty * cell + 2, originx + selectx * cell + 2, originy + (selecty + 1) * cell - 2, -1, 3)
        GFX_LINE(originx + (selectx + 1) * cell - 2, originy + selecty * cell + 2, originx + (selectx + 1) * cell - 2, originy + (selecty + 1) * cell - 2, -1, 3)
    ENDIF
    GFX_TEXT(8, SCREENHEIGHT() - 10, "Drag a tile or tap two adjacent tiles", -1, 13)
WEND

GFX_TEXT(16, SCREENHEIGHT() / 2, "GAME OVER - SCORE " + ANDROID_STR(score), -1, 22)
