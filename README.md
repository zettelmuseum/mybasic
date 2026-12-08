# MY-BASIC for Android

A lightweight Android IDE/runtime for [MY-BASIC](https://github.com/paladin-t/my_basic). The real upstream C interpreter is embedded through JNI; this is not a reimplementation.

## Android build

- APK: arm64-v8a only
- Minimum Android: 6.0 (API 23)
- Target Android: API 35
- NDK: 28.0.13004108 (16 KiB ELF LOAD alignment)
- No Termux, root, network permission, or third-party runtime dependency required

GitHub Actions builds `app/build/outputs/apk/release/app-release.apk` on pushes to `main`. The workflow caches Gradle, Android NDK/CMake, and native build intermediates, removes previous Actions artifacts, verifies APK alignment, and uploads a short-lived APK artifact.

## Included

- Plain multi-line BASIC editor with Run and Stop
- Open and save `.bas` files through Android's Storage Access Framework
- Last source saved privately and restored on next start
- Live native interpreter output and Android Canvas graphics
- Arrow buttons, keyboard controls, swipes, touch coordinates, and timed key waits
- Android vibration, beep, toast, screen size/density, monotonic clock, and app-private BASIC file storage
- Three editable programs: Snake, Tetris, and 2048

## Android BASIC functions

| Function | Purpose |
|---|---|
| `GFX_CLS([color])` | Clear the graphics surface |
| `GFX_RECT(x,y,w,h,color)` | Filled rectangle |
| `GFX_LINE(x1,y1,x2,y2,color[,width])` | Line |
| `GFX_CIRCLE(x,y,r,color)` | Filled circle |
| `GFX_TEXT(x,y,text,color[,size])` | Draw text |
| `WAITKEY([milliseconds])` | Wait for input; 0 means no timeout |
| `SCREENWIDTH()`, `SCREENHEIGHT()` | Current graphics view dimensions in pixels |
| `DENSITY()` | Android display density |
| `TOUCHX()`, `TOUCHY()`, `TOUCHDOWN()` | Current touch position/state |
| `ANDROID_RANDOM(max)` | Random integer from 0 through max-1 |
| `MILLIS()`, `SLEEP(milliseconds)` | Monotonic time and delay |
| `ANDROID()` | Returns `"Android"` |
| `ANDROID_VIBRATE([ms])`, `ANDROID_BEEP()`, `ANDROID_TOAST(text)` | Android feedback |
| `READFILE(name)`, `WRITEFILE(name,text)` | Read/write app-private `files/mybasic` files |
| `FILEEXISTS(name)`, `DELETEFILE(name)` | App-private file operations |

`INPUT` and `PRINT` are connected to the app console. File functions accept plain filenames (no path separators or parent-directory traversal).

### Controls

The four on-screen arrows, keyboard arrows/WASD, and swipe gestures send directions: 1=up, 2=down, 3=left, 4=right. Z sends 8 (rotate), X sends 9, Enter sends 5, Space sends 7, and Escape sends 6.

## Upstream

MY-BASIC source is copied from `paladin-t/my_basic` at commit `ff5bed781187309396b6ec7bf0d5fe9222085d19`. The upstream MIT license is included in this repository at `LICENSE-MY-BASIC`.
