' 2048 - Use arrow buttons, swipe, or keyboard arrows.
DIM BOARD(16)
DIM CELLS(4)
DIM TEMP(4)
score = 0
gameover = 0

DEF MERGE_LINE()
    FOR i = 0 TO 3
        TEMP(i) = 0
    NEXT i
    pos = 0
    merged = 0
    FOR i = 0 TO 3
        IF CELLS(i) <> 0 THEN
            canmerge = 0
            IF pos > 0 THEN
                IF TEMP(pos - 1) = CELLS(i) AND merged = 0 THEN canmerge = 1 ENDIF
            ENDIF
            IF canmerge = 1 THEN
                TEMP(pos - 1) = TEMP(pos - 1) * 2
                score = score + TEMP(pos - 1)
                merged = 1
            ELSE
                TEMP(pos) = CELLS(i)
                pos = pos + 1
                merged = 0
            ENDIF
        ENDIF
    NEXT i
    FOR i = 0 TO 3
        CELLS(i) = TEMP(i)
    NEXT i
    RETURN 0
ENDDEF

DEF ADD_TILE()
    placed = 0
    tries = 0
    WHILE placed = 0 AND tries < 40
        at = ANDROID_RANDOM(16)
        IF BOARD(at) = 0 THEN
            BOARD(at) = 2
            placed = 1
        ENDIF
        tries = tries + 1
    WEND
    RETURN placed
ENDDEF

ADD_TILE()
ADD_TILE()
btnh = SCREENHEIGHT() / 8
cell = SCREENWIDTH() / 5
IF cell > (SCREENHEIGHT() - btnh - 70) / 4 THEN cell = (SCREENHEIGHT() - btnh - 70) / 4 ENDIF
originx = (SCREENWIDTH() - cell * 4) / 2
top = (SCREENHEIGHT() - btnh - cell * 4) / 2 - 12

WHILE gameover = 0
    key = WAITKEY(150)
    direction = key
    IF key = 6 THEN gameover = 1 ENDIF
    IF direction = 1 OR direction = 2 OR direction = 3 OR direction = 4 THEN
        FOR line = 0 TO 3
            FOR i = 0 TO 3
                IF direction = 3 THEN at = line * 4 + i ENDIF
                IF direction = 4 THEN at = line * 4 + (3 - i) ENDIF
                IF direction = 1 THEN at = i * 4 + line ENDIF
                IF direction = 2 THEN at = (3 - i) * 4 + line ENDIF
                CELLS(i) = BOARD(at)
            NEXT i
            MERGE_LINE()
            FOR i = 0 TO 3
                IF direction = 3 THEN at = line * 4 + i ENDIF
                IF direction = 4 THEN at = line * 4 + (3 - i) ENDIF
                IF direction = 1 THEN at = i * 4 + line ENDIF
                IF direction = 2 THEN at = (3 - i) * 4 + line ENDIF
                BOARD(at) = CELLS(i)
            NEXT i
        NEXT line
        ADD_TILE()
    ENDIF

    GFX_CLS(-15724528)
    GFX_TEXT(12, 26, "2048   SCORE " + ANDROID_STR(score), -1, 20)
    FOR y = 0 TO 3
        FOR x = 0 TO 3
            value = BOARD(y * 4 + x)
            tilecolor = -8947849
            IF value = 2 THEN tilecolor = -3355444 ENDIF
            IF value = 4 THEN tilecolor = -26368 ENDIF
            IF value = 8 THEN tilecolor = -256 ENDIF
            IF value = 16 THEN tilecolor = -65536 ENDIF
            IF value = 32 THEN tilecolor = -3407872 ENDIF
            IF value >= 64 THEN tilecolor = -10053249 ENDIF
            GFX_RECT(originx + x * cell + 2, top + y * cell + 2, cell - 4, cell - 4, tilecolor)
            IF value > 0 THEN
                GFX_TEXT(originx + x * cell + 8, top + y * cell + cell / 2, ANDROID_STR(value), -1, 22)
            ENDIF
        NEXT x
    NEXT y
    GFX_TEXT(12, SCREENHEIGHT() - btnh - 12, "Swipe or use the controls", -1, 15)
    btnw = SCREENWIDTH() / 4 - 8
    btny = SCREENHEIGHT() - btnh - 4
    VIRTUAL_BUTTON(1, 4, btny, btnw, btnh, "UP")
    VIRTUAL_BUTTON(2, btnw + 12, btny, btnw, btnh, "DOWN")
    VIRTUAL_BUTTON(3, btnw * 2 + 20, btny, btnw, btnh, "LEFT")
    VIRTUAL_BUTTON(4, btnw * 3 + 28, btny, btnw, btnh, "RIGHT")
WEND
