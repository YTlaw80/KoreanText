# Korean Text API

Adds Korean text support to labels and input fields in mods that use this API. Other game text stays unchanged.

## Choose a font

Open **Settings > Korean Font > Choose** to compare samples. Press **Import** for a Korean TTF or OTF file up to 64 MB. Each profile keeps a local copy. To use an installed font by name, select **Custom** and fill in **Custom Font**.

Press **Use** next to a font, then **Apply**. Reopen the text window to see the change. **Preview Fonts** marks the saved selection in green. Missing characters may use a fallback font. Use Multi Profile **v1.0.0** or newer.

## Using a supported mod

Enable this mod and restart the game. In **Multi Profile**, open **Settings > Account > More > Multi Profiles** and choose **Add Profile** or **Rename**.

- **Mac** - Press **IME**, type in the system editor, and confirm with **OK**. Save the name in the original window.
- **Windows** - Enable **IME Input** as well. Finish composing the last character before saving.
- **iOS and Android** - Confirm the text with your device keyboard.

## For mod developers

The package includes C++ headers in **include/KoreanText**. Use **API.hpp** for font registration and IME tools. Query the API when creating your UI and keep a fallback for users who do not have it installed.

Use **Text.hpp** for supported character checks, Hangul composition, and text length limits. These helpers also work offline without the API mod loaded.

System fonts are rendered on demand. Use the v1 API to attach the renderer to a label. Do not reset the emoji registry after attaching the renderer.
