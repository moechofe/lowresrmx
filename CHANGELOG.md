###

- Flutter: The editor drawer shows the token count and ROM size.
- Flutter: Fix `=TIMER`.
- Fix the buzz sound with a decaying sine.
- Fix a fast decay to a sustain of 0 that could leave a voice at a negative volume.
- Zed extension with a tree-sitter grammar: highlighting, outline, brackets and indentation.

### 1.0_84

- Flutter: Fix string colouring.
- Flutter: iOS keeps a Drive sync running after the app is put in background.
- Flutter: Add symbols keys in the keyboard topbar.
- Flutter: Setting to change the text size of the offline manual.
- Flutter: Can copy and paste ROM entries.
- Flutter: Lists ROM entries in the outline.
- Flutter: Colorize ROM entries.

### 1.0_83

- Flutter: errors stay in a banner above the code until the code changes; a failed Run jumps straight to the error, and tapping 🐞 shows its message.
- Flutter: fix `KEYBOARD ON` no longer opening the keyboard after it was closed by hand.
- GFX: Allow to show cells attributes: priority, flip, palette and character numbers.
- Manual: Add doubled layer in display attributes.

### 1.0_82

- GFX: Faster infinite renderer.
- GFX: Resize the loaded background from the file menu.
- Flutter: the outline lists `'''` marker comments.

### 1.0_81

- Flutter: Allow dot, dash and underscore in filename.
- Flutter: Add space around program items.
- Flutter: Fix Android "Open with" and share sheet missing the app for `.rmx` files.

### 1.0_80

- Flutter: setting to add padding the right of the code editor.
- Flutter: the code editor reopens where it was left, per program, across a run.
- Desktop: `[T]` saves the program's thumbnail as a 180x180 PNG next to its `.rmx`.
- iOS: "Capture program Icon" lets the program draw its own icon through ON THUMBNAIL.
- Flutter: "Save thumbnail" lets the program draw its own icon through ON THUMBNAIL.
- Flutter: no Drive sync while a program runs; backgrounding mid-run only uploads.
- Flutter: when Google Drive replaces a program the editor or a running program still holds, ask which version to keep.

### 1.0_79

- Language: add the `ASSERT` keyword.
- Add an automated engine test suite: `test.suite/`.
- Flutter: fix library grid to fit tablet.

### 1.0_78

- Flutter: receive an `.rmx` shared or opened from another app — Android share sheet and "Open with", iOS "Copy to" and share sheet.
- Flutter: open a `lowresrmx:` link on iOS.

### 1.0_77

- Flutter: share a program as text file.
- Flutter: replace the markdown manual by an html version.
- Flutter: fix "Failed to start audio playback".

### 1.0_76

- iOS: fix crash when undoing after an indent, a search-and-replace or a text coloration change.
- Flutter: share a program with the community from the library long-press menu.

### 1.0_73, 1.0_74, 1.0_75

- Flutter: add a `List` display mode to the program library: small thumbnail left, name right.
- Flutter: connect a Google account from the program list drawer, and stay connected across launches without a sign-in popup.
- Flutter: sync Google Drive.

### 1.0_72

- Fix `=TAP` missing taps on the frames where the program does not run, for instance while a text window scrolls.
- iOS: fix long press acting on the wrong program while iCloud updates the list.
- Flutter: fix the back button not returning to the program list from the editor.
- Flutter: fix the editor outline drawer listing nothing, and jump to the tapped declaration.
- Flutter: import a shared rmx from any page and show a snackbar.
- Flutter: fix the blurry fantasy screen, rendering it at the device resolution.
- Flutter: fix "Save thumbnail" failing while the native texture is in use.
- Flutter: fix `=KEYBOARD` always returning 0 instead of the height the device keyboard occludes.

### 1.0_70

- GFX: fix bg file detection.
- iOS: fix crash while openning an rmx from a cold boot.
- iOS: can import rmx from the Files app.
- Desktop: fix skewed screenshots on Windows.

### 1.0_69

- Package desktop app

### 1.0_67

- Web: add public page that list user's published program.

### 1.0_66

- Android export: support 'HAPTIC' now.
- GFX: can edit the 256 characters at once.
- GFX: can undo with character and spritesheet editors.
- GFX: allow to only paint palette, or flip, or character, or...
- iOS: fix manual not showning after a while, (killed by OS).
- iOS: fix monospace bg color in dark mode.

### 1.0_65

- GFX: bg editor support undo.
- GFX: fix overloading file loading.
- GFX: fix floating bar drag when bottom bar is folded.
- GFX: fix copying brush outside on grid view.
- GFX: fix pasting now clip instead of wraping on grid view.
- GFX: fix wrong palette shown when switch from/to grid view.
- GFX: bg tool that touch outside of the bg will pan.
- GFX: can draw bg with rectangle.
- GFX: fix bg scroll bug after creating new bg.
- Fix crash with 'SKIP'.
- iOS: fix a couple of dropped frames the first time a program plays a sound.

- Redo the desktop Development Menu.

    - Support window resize.
    - Scroll it by dragging with the mouse or with the wheel.
    - Editor programs are a plain list, up to 16 of them instead of 4.


### 1.0_64

- Reduce CPU usage during video rendering.
- Reduce CPU usage during syntax coloring.
- Reduce CPU usage during sidebar indexing.
- GFX: Recycling unused variables.

### 1.0_60, 1.0_61

- GFX: Collection of fixes with the control.
- GFX: Loading different BG was crashing.
- GFX: Fix energy save during files listing.
- Fix error reporting with `ON n GOTO/GOSUB/RESTORE`.
- Fix inverted RGB component on android.

### 1.0_59

- Fix rendering with COMPAT mode.

    LowRes NX modified editor are back.

- Reuse the pulse width to filter the noise waveform:

    - A width of 7 is the unfiltered.
    - Lower values apply a lowpass.
    - Higher values apply a highpass.
    - The LFO width amount now sweeps the noise filter.
    - The LFO invert flag chooses the side of the sweep.
    - All noise is 5.2 dB quieter, to make every width equally loud.

- Replace the sawtooth waveform by a sine waveform:

- Reuse the pulse width to add intervals to the sine waveform:

    - A width of 7 is the bare sine.
    - Lower values add one or two partials under the played note.
    - Higher values add one or two partials over the played note.
    - The LFO width amount now steps through the intervals.
    - The LFO invert flag chooses the direction of the steps.

### 1.0_58

- Add a zoomable screenshot to the About page.

- Add a table of contents for the website documentation.

- Prevent SDL from changing the player title HTML tag.

- Add two links to the program and the thumbnail.

- Add Markdown backtick parsing to allow monospace font and unparsed Markdown.

- Add Markdown triple backtick parsing to allow code blocks.

- Cache variables (and arrays) with tokens to reduce lookup impact on CPU.

- Fix missing 4.1 dB in all generated sounds.

- Change how pulse width affects the square waveform:

    - Remove symmetry.
    - Prevent 0% duty.
    - Prevent extreme values.
    - A pulse width of 15 is the new square wave.

- Use pulse width to shape the triangle waveform:

    - A width of 7 is an exact triangle wave.
    - The LFO width amount now modulates the triangle as well.

- GFX: Remove flashing selected color border.

- GFX: Re-enable energy saving mode.

### 1.0_57

- Allow seed stored in PRAM to be saved when using:

        RANDOMIZE seed, address
        RND address
        RND(max, address)

- Website now anonymously tracks website activity: page views per type and API calls.

    1. counters are stored in redis,
    2. a prometheus node exporter gathers them,
    3. and they are shown in grafana.

- Fix a typo in an error message: "needed" -> "seeded".

- Prevent rejected promises from being logged in the browser console when the user is not signed in.

- Prevent robots from crawling `share.html` and `setting.html`.

- Fix discord embedded "play" and "thumbnail" links.

- Allow `/replace` API call to update the creation date after a week, allowing the post to rise in rank again.

- Allow `/replace` API call to trigger a notification for subscribed users.

- Replace `clang-format` with `uncrustify` for the `c` backend and frontend.

- Fix typo for `BG TINT` in documentation.

- Add a "beta" frieze on Apple Store link.
