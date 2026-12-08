package de.zettelmuseum.mybasic;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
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

    private void drawVirtualButton(Canvas canvas, String[] p) {
        if (p.length < 8) return;
        float x = decimal(p[2], 0);
        float y = decimal(p[3], 0);
        float w = decimal(p[4], 0);
        float h = decimal(p[5], 0);
        int color = number(p[6], Color.rgb(54, 75, 100));
        String label = p[7];
        RectF rect = new RectF(x, y, x + w, y + h);

        paint.setStyle(Paint.Style.FILL);
        paint.setColor(color);
        canvas.drawRoundRect(rect, 9, 9, paint);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(1.5f);
        paint.setColor(Color.argb(150, 255, 255, 255));
        canvas.drawRoundRect(rect, 9, 9, paint);

        paint.setStyle(Paint.Style.FILL);
        paint.setColor(Color.WHITE);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTextSize(Math.max(11, Math.min(20, h * 0.40f)));
        canvas.drawText(label, x + w / 2,
                y + h / 2 - (paint.ascent() + paint.descent()) / 2, paint);
        paint.setTextAlign(Paint.Align.LEFT);
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        canvas.drawColor(BACKGROUND);
        String commands = NativeBridge.getFrame();
        if (commands == null || commands.length() == 0) return;

        String[] lines = commands.split("\n");
        for (String line : lines) {
            String[] p = line.split("\\|", 8);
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
                    case "B":
                        drawVirtualButton(canvas, p);
                        break;
                    default:
                        break;
                }
            } catch (RuntimeException ignored) {
                // Ignore a malformed drawing command and keep the game frame alive.
            }
        }
        paint.setStyle(Paint.Style.FILL);
    }

    private int virtualButtonAt(float x, float y) {
        String commands = NativeBridge.getFrame();
        if (commands == null || commands.length() == 0) return 0;
        for (String line : commands.split("\n")) {
            String[] p = line.split("\\|", 8);
            if (p.length < 8 || !"B".equals(p[0])) continue;
            float left = decimal(p[2], 0);
            float top = decimal(p[3], 0);
            float right = left + decimal(p[4], 0);
            float bottom = top + decimal(p[5], 0);
            if (x >= left && x <= right && y >= top && y <= bottom) {
                return number(p[1], 0);
            }
        }
        return 0;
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
            int virtualKey = virtualButtonAt(x, y);
            if (virtualKey > 0) {
                NativeBridge.sendKey(virtualKey);
                return true;
            }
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
