package de.zettelmuseum.mybasic;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.view.MotionEvent;
import android.view.View;

public final class GameView extends View {
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private float downX, downY;
    private static final int BACKGROUND = Color.rgb(13, 18, 27);

    public GameView(Context context) {
        super(context);
        setFocusable(true);
        setBackgroundColor(BACKGROUND);
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        NativeBridge.setScreen(w, h, getResources().getDisplayMetrics().density);
    }

    private int number(String value, int fallback) {
        try { return Integer.parseInt(value); } catch (Exception e) { return fallback; }
    }
    private float decimal(String value, float fallback) {
        try { return Float.parseFloat(value); } catch (Exception e) { return fallback; }
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        canvas.drawColor(BACKGROUND);
        String commands = NativeBridge.getFrame();
        if (commands == null || commands.length() == 0) return;

        String[] lines = commands.split("\n");
        for (String line : lines) {
            String[] p = line.split("\\|", 7);
            if (p.length == 0) continue;
            try {
                switch (p[0]) {
                    case "C":
                        canvas.drawColor(number(p[1], Color.BLACK));
                        break;
                    case "R":
                        paint.setStyle(Paint.Style.FILL);
                        paint.setColor(number(p[5], Color.WHITE));
                        canvas.drawRect(decimal(p[1], 0), decimal(p[2], 0),
                                decimal(p[1], 0) + decimal(p[3], 0),
                                decimal(p[2], 0) + decimal(p[4], 0), paint);
                        break;
                    case "L":
                        paint.setStyle(Paint.Style.STROKE);
                        paint.setStrokeWidth(Math.max(1, decimal(p.length > 6 ? p[6] : "2", 2)));
                        paint.setColor(number(p[5], Color.WHITE));
                        canvas.drawLine(decimal(p[1], 0), decimal(p[2], 0),
                                decimal(p[3], 0), decimal(p[4], 0), paint);
                        paint.setStyle(Paint.Style.FILL);
                        break;
                    case "O":
                        paint.setStyle(Paint.Style.FILL);
                        paint.setColor(number(p[4], Color.WHITE));
                        canvas.drawCircle(decimal(p[1], 0), decimal(p[2], 0),
                                Math.max(0, decimal(p[3], 0)), paint);
                        break;
                    case "T":
                        paint.setStyle(Paint.Style.FILL);
                        paint.setColor(number(p[4], Color.WHITE));
                        paint.setTextSize(Math.max(8, decimal(p[3], 18)));
                        canvas.drawText(p.length > 5 ? p[5] : "", decimal(p[1], 0),
                                decimal(p[2], 0), paint);
                        break;
                    default:
                        break;
                }
            } catch (RuntimeException ignored) {
                // Ignore a malformed drawing command and keep the game frame alive.
            }
        }
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        float x = event.getX();
        float y = event.getY();
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN) {
            downX = x;
            downY = y;
            NativeBridge.sendTouch(x, y, 1);
            return true;
        }
        if (action == MotionEvent.ACTION_MOVE) {
            NativeBridge.sendTouch(x, y, 2);
            return true;
        }
        if (action == MotionEvent.ACTION_UP) {
            NativeBridge.sendTouch(x, y, 0);
            float dx = x - downX;
            float dy = y - downY;
            if (Math.abs(dx) > Math.abs(dy) && Math.abs(dx) > 28) {
                NativeBridge.sendKey(dx > 0 ? 4 : 3);
            } else if (Math.abs(dy) > 28) {
                NativeBridge.sendKey(dy > 0 ? 2 : 1);
            } else {
                NativeBridge.sendKey(5);
            }
            return true;
        }
        if (action == MotionEvent.ACTION_CANCEL) {
            NativeBridge.sendTouch(x, y, 0);
            return true;
        }
        return true;
    }
}
