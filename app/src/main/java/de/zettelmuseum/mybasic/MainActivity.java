package de.zettelmuseum.mybasic;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Color;
import android.media.AudioManager;
import android.media.ToneGenerator;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.text.InputType;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.Spinner;
import android.widget.TextView;
import android.widget.Toast;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;

public final class MainActivity extends Activity {
    private static final int REQUEST_OPEN = 10;
    private static final int REQUEST_SAVE = 11;
    private static volatile MainActivity active;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private EditText editor;
    private EditText input;
    private TextView console;
    private GameView gameView;
    private HorizontalScrollView barScroll;
    private TextView gameTitle;
    private ScrollView outputScroll;
    private LinearLayout inputRow;
    private FrameLayout gameContainer;
    private Button fullScreenButton;
    private boolean fullScreen = false;
    private Button runButton;
    private volatile boolean running = false;
    private Uri currentDocument;
    private ToneGenerator tone;

    private final Runnable refresh = new Runnable() {
        @Override public void run() {
            if (console != null) {
                String text = NativeBridge.getOutput();
                if (text != null && !text.equals(console.getText().toString())) {
                    console.setText(text);
                    if (console.getParent() instanceof ScrollView) {
                        ((ScrollView) console.getParent()).post(() -> ((ScrollView) console.getParent()).fullScroll(View.FOCUS_DOWN));
                    }
                }
            }
            if (gameView != null) gameView.invalidate();
            handler.postDelayed(this, 55);
        }
    };

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
        active = this;
        Window window = getWindow();
        window.setStatusBarColor(Color.rgb(13, 18, 27));
        window.setNavigationBarColor(Color.rgb(13, 18, 27));
        window.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
        tone = new ToneGenerator(AudioManager.STREAM_MUSIC, 45);
        buildUi();
        loadLastProgram();
        handler.post(refresh);
    }

    private int dp(float value) {
        return (int) (value * getResources().getDisplayMetrics().density + 0.5f);
    }

    private TextView label(String value, int size) {
        TextView t = new TextView(this);
        t.setText(value);
        t.setTextColor(Color.WHITE);
        t.setTextSize(size);
        t.setGravity(Gravity.CENTER_VERTICAL);
        return t;
    }

    private Button button(String text, int color) {
        Button b = new Button(this);
        b.setText(text);
        b.setTextSize(12);
        b.setTextColor(Color.WHITE);
        b.setAllCaps(false);
        b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(color));
        return b;
    }

    private void buildUi() {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.rgb(13, 18, 27));
        setContentView(root);

        barScroll = new HorizontalScrollView(this);
        barScroll.setHorizontalScrollBarEnabled(false);
        LinearLayout bar = new LinearLayout(this);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setPadding(dp(4), dp(2), dp(4), dp(2));
        bar.setBackgroundColor(Color.rgb(22, 30, 43));
        String[] names = {"Snake", "Tetris", "2048", "Match-3"};
        Spinner examples = new Spinner(this);
        ArrayAdapter<String> adapter = new ArrayAdapter<>(this,
                android.R.layout.simple_spinner_item, names);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        examples.setAdapter(adapter);
        final boolean hasSavedProgram = new File(getFilesDir(), "last.bas").isFile();
        examples.setOnItemSelectedListener(new android.widget.AdapterView.OnItemSelectedListener() {
            boolean initialSelection = true;
            @Override public void onItemSelected(android.widget.AdapterView<?> parent, View view, int position, long id) {
                if (initialSelection) {
                    initialSelection = false;
                    if (hasSavedProgram) return;
                }
                loadExample(position);
            }
            @Override public void onNothingSelected(android.widget.AdapterView<?> parent) {}
        });
        bar.addView(examples, new LinearLayout.LayoutParams(dp(112), dp(44)));
        Button open = button("Open", Color.rgb(54, 75, 100));
        open.setOnClickListener(v -> chooseOpen());
        bar.addView(open);
        Button save = button("Save", Color.rgb(54, 75, 100));
        save.setOnClickListener(v -> chooseSave());
        bar.addView(save);
        runButton = button("Run", Color.rgb(28, 132, 90));
        runButton.setOnClickListener(v -> runProgram());
        bar.addView(runButton);
        Button stop = button("Stop", Color.rgb(150, 55, 55));
        stop.setOnClickListener(v -> stopProgram());
        bar.addView(stop);
        barScroll.addView(bar);
        root.addView(barScroll, new LinearLayout.LayoutParams(-1, dp(48)));

        editor = new EditText(this);
        editor.setGravity(Gravity.TOP | Gravity.START);
        editor.setTextColor(Color.rgb(230, 235, 242));
        editor.setHintTextColor(Color.GRAY);
        editor.setTextSize(13);
        editor.setTypeface(android.graphics.Typeface.MONOSPACE);
        editor.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE
                | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD);
        editor.setPadding(dp(10), dp(8), dp(10), dp(8));
        editor.setBackgroundColor(Color.rgb(25, 34, 48));
        editor.setHint("Write MY-BASIC code here...");
        root.addView(editor, new LinearLayout.LayoutParams(-1, 0, 0.43f));

        gameTitle = label(" GRAPHICS / TOUCH", 10);
        gameTitle.setPadding(dp(8), 0, 0, 0);
        gameTitle.setBackgroundColor(Color.rgb(22, 30, 43));
        root.addView(gameTitle, new LinearLayout.LayoutParams(-1, dp(22)));

        gameContainer = new FrameLayout(this);
        gameView = new GameView(this);
        gameContainer.addView(gameView, new FrameLayout.LayoutParams(-1, -1));
        fullScreenButton = button("⛶", Color.rgb(54, 75, 100));
        fullScreenButton.setTextSize(20);
        fullScreenButton.setContentDescription("Toggle full-screen game display");
        fullScreenButton.setPadding(0, 0, 0, 0);
        FrameLayout.LayoutParams fullParams = new FrameLayout.LayoutParams(dp(42), dp(40),
                Gravity.END | Gravity.TOP);
        fullParams.setMargins(0, dp(4), dp(4), 0);
        gameContainer.addView(fullScreenButton, fullParams);
        fullScreenButton.setOnClickListener(v -> toggleFullScreen());
        root.addView(gameContainer, new LinearLayout.LayoutParams(-1, 0, 0.32f));

        outputScroll = new ScrollView(this);
        console = new TextView(this);
        console.setTextColor(Color.rgb(192, 220, 199));
        console.setTextSize(11);
        console.setTypeface(android.graphics.Typeface.MONOSPACE);
        console.setPadding(dp(8), dp(5), dp(8), dp(5));
        console.setText("MY-BASIC Android ready. Select an example or type code.\n");
        outputScroll.addView(console);
        root.addView(outputScroll, new LinearLayout.LayoutParams(-1, 0, 0.16f));

        inputRow = new LinearLayout(this);
        inputRow.setGravity(Gravity.CENTER_VERTICAL);
        input = new EditText(this);
        input.setSingleLine(true);
        input.setTextColor(Color.WHITE);
        input.setHintTextColor(Color.GRAY);
        input.setTextSize(12);
        input.setHint("INPUT value");
        input.setPadding(dp(8), 0, dp(8), 0);
        input.setBackgroundColor(Color.rgb(25, 34, 48));
        inputRow.addView(input, new LinearLayout.LayoutParams(0, dp(42), 1));
        Button send = button("Send", Color.rgb(54, 75, 100));
        send.setOnClickListener(v -> submitInput());
        input.setOnEditorActionListener((v, actionId, event) -> { submitInput(); return true; });
        inputRow.addView(send, new LinearLayout.LayoutParams(dp(72), dp(42)));
        root.addView(inputRow, new LinearLayout.LayoutParams(-1, dp(44)));
    }

    private void toggleFullScreen() {
        fullScreen = !fullScreen;
        int visibility = fullScreen ? View.GONE : View.VISIBLE;
        barScroll.setVisibility(visibility);
        editor.setVisibility(visibility);
        gameTitle.setVisibility(visibility);
        outputScroll.setVisibility(visibility);
        inputRow.setVisibility(visibility);

        LinearLayout.LayoutParams params =
                (LinearLayout.LayoutParams) gameContainer.getLayoutParams();
        params.height = 0;
        params.weight = fullScreen ? 1.0f : 0.32f;
        gameContainer.setLayoutParams(params);
        fullScreenButton.setText(fullScreen ? "×" : "⛶");

        if (fullScreen) {
            getWindow().getDecorView().setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        } else {
            getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_VISIBLE);
        }
        gameView.requestLayout();
        gameView.invalidate();
    }

    private void loadExample(int which) {
        String[] samples = {"snake.bas", "tetris.bas", "2048.bas", "match3.bas"};
        if (which < 0 || which >= samples.length) return;
        String name = samples[which];
        try (InputStream in = getAssets().open("examples/" + name)) {
            editor.setText(readAll(in));
            editor.setSelection(0);
        } catch (Exception e) {
            appendConsole("Could not load " + name + ": " + e.getMessage() + "\n");
        }
    }

    private String readAll(InputStream input) throws Exception {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] buffer = new byte[8192];
        int n;
        while ((n = input.read(buffer)) > 0) out.write(buffer, 0, n);
        return new String(out.toByteArray(), StandardCharsets.UTF_8);
    }

    private void loadLastProgram() {
        File last = new File(getFilesDir(), "last.bas");
        if (last.isFile()) {
            try (InputStream in = new java.io.FileInputStream(last)) {
                editor.setText(readAll(in));
            } catch (Exception ignored) {}
        }
    }

    private void persistLastProgram(String code) {
        try (FileOutputStream out = new FileOutputStream(new File(getFilesDir(), "last.bas"))) {
            out.write(code.getBytes(StandardCharsets.UTF_8));
        } catch (Exception ignored) {}
    }

    private void chooseOpen() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_MIME_TYPES, new String[]{"text/plain", "application/x-basic"});
        startActivityForResult(intent, REQUEST_OPEN);
    }

    private void chooseSave() {
        Intent intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("text/plain");
        intent.putExtra(Intent.EXTRA_TITLE, "program.bas");
        startActivityForResult(intent, REQUEST_SAVE);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (resultCode != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        try {
            if (requestCode == REQUEST_OPEN) {
                currentDocument = uri;
                try (InputStream in = getContentResolver().openInputStream(uri)) {
                    editor.setText(readAll(in));
                }
            } else if (requestCode == REQUEST_SAVE) {
                currentDocument = uri;
                writeDocument(uri);
            }
        } catch (Exception e) {
            appendConsole("File error: " + e.getMessage() + "\n");
        }
    }

    private void writeDocument(Uri uri) throws Exception {
        try (OutputStream out = getContentResolver().openOutputStream(uri, "wt")) {
            if (out == null) throw new IllegalStateException("Cannot open destination");
            out.write(editor.getText().toString().getBytes(StandardCharsets.UTF_8));
        }
        persistLastProgram(editor.getText().toString());
        appendConsole("[Saved]\n");
    }

    private void runProgram() {
        if (running) { stopProgram(); return; }
        final String code = editor.getText().toString();
        persistLastProgram(code);
        NativeBridge.clearOutput();
        console.setText("");
        running = true;
        runButton.setText("Running");
        Thread worker = new Thread(() -> {
            NativeBridge.run(code, getFilesDir().getAbsolutePath());
            handler.post(() -> {
                running = false;
                if (runButton != null) runButton.setText("Run");
            });
        }, "MY-BASIC-interpreter");
        worker.start();
    }

    private void stopProgram() {
        NativeBridge.stop();
        running = false;
        if (runButton != null) runButton.setText("Run");
    }

    private void submitInput() {
        String value = input.getText().toString();
        NativeBridge.submitInput(value);
        input.setText("");
    }

    private void appendConsole(String value) {
        if (console != null) console.append(value);
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        switch (keyCode) {
            case KeyEvent.KEYCODE_DPAD_UP: NativeBridge.sendKey(1); return true;
            case KeyEvent.KEYCODE_DPAD_DOWN: NativeBridge.sendKey(2); return true;
            case KeyEvent.KEYCODE_DPAD_LEFT: NativeBridge.sendKey(3); return true;
            case KeyEvent.KEYCODE_DPAD_RIGHT: NativeBridge.sendKey(4); return true;
            case KeyEvent.KEYCODE_ENTER: NativeBridge.sendKey(5); return super.onKeyDown(keyCode, event);
            case KeyEvent.KEYCODE_ESCAPE: NativeBridge.sendKey(6); return true;
            case KeyEvent.KEYCODE_BACK:
                if (fullScreen) { toggleFullScreen(); return true; }
                NativeBridge.sendKey(6);
                return true;
            case KeyEvent.KEYCODE_SPACE: NativeBridge.sendKey(7); return true;
            case KeyEvent.KEYCODE_Z: NativeBridge.sendKey(8); return true;
            case KeyEvent.KEYCODE_X: NativeBridge.sendKey(9); return true;
            case KeyEvent.KEYCODE_W: NativeBridge.sendKey(1); return true;
            case KeyEvent.KEYCODE_S: NativeBridge.sendKey(2); return true;
            case KeyEvent.KEYCODE_A: NativeBridge.sendKey(3); return true;
            case KeyEvent.KEYCODE_D: NativeBridge.sendKey(4); return true;
        }
        return super.onKeyDown(keyCode, event);
    }

    public static void nativeVibrate(int ms) {
        final MainActivity a = active;
        if (a == null) return;
        a.runOnUiThread(() -> {
            try {
                Vibrator v = (Vibrator) a.getSystemService(VIBRATOR_SERVICE);
                if (v != null && v.hasVibrator()) {
                    if (Build.VERSION.SDK_INT >= 26) v.vibrate(VibrationEffect.createOneShot(ms, VibrationEffect.DEFAULT_AMPLITUDE));
                    else v.vibrate(ms);
                }
            } catch (Exception ignored) {}
        });
    }

    public static void nativeBeep() {
        final MainActivity a = active;
        if (a != null) a.runOnUiThread(() -> {
            try { if (a.tone != null) a.tone.startTone(ToneGenerator.TONE_PROP_BEEP, 90); } catch (Exception ignored) {}
        });
    }

    public static void nativeToast(String message) {
        final MainActivity a = active;
        if (a != null) a.runOnUiThread(() -> Toast.makeText(a, message, Toast.LENGTH_SHORT).show());
    }

    @Override
    protected void onPause() {
        super.onPause();
        if (running) stopProgram();
    }

    @Override
    protected void onDestroy() {
        handler.removeCallbacks(refresh);
        if (tone != null) tone.release();
        if (active == this) active = null;
        super.onDestroy();
    }
}
