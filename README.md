# Korean Text API

[English](#english) · [한국어](#한국어)

## English

> **Using a development build with the old ID?** Close the game and move `local.korean_text.geode` out of the mods folder before installing `ytlaw80.korean_text.geode`. Keep only one copy enabled. The previous v1 event ID remains available for existing clients.

**Add Korean text display and input to a Geode mod.** Korean Text API renders system and imported fonts on the `geode::Label` and `geode::TextInput` objects you choose. It leaves the game's global fonts and other mods' input fields unchanged.

`v1.0.2` · `ytlaw80.korean_text` · Geometry Dash 2.2091 · Geode 6.1.0 · C++23

### Installation for players

1. Close the game. If you downloaded a ZIP bundle, extract it once to get `ytlaw80.korean_text.geode`.
2. Put the **intact .geode file** in the game's `geode/mods/` folder on desktop or the active launcher's `game/geode/mods/` folder on mobile. Install either the universal package or the mobile package.
3. Enable both the API and the mod that uses it, then restart the game. **The API has no separate input menu.** Open a text field in a supported mod.

For example, in **Multi Profile v1.0.0**, open **Settings → Account → More → Multi Profiles → Add Profile** and enter `연습용 2`. Press **Create** and check that the name appears in the list. To change an existing name, use **Rename → Save**.

| Platform | How to enter text |
| --- | --- |
| Apple Silicon Mac | Press **IME** in a supported mod to open the macOS text editor. Press **OK** to confirm, then save in the original window. |
| Windows x64 | Also enable [IME Input](https://github.com/altalk23/IMEInput) (`alk.ime-input` v1.0.5). Press Enter to commit any character still being composed before saving. |
| iOS arm64 · Android ARM 32-bit or 64-bit | The Geode input field receives text confirmed by your device keyboard. Composition behavior varies by keyboard and launcher. |

**If Korean text is still missing**, first check whether the mod uses this API. If Multi Profile shows `Slot 1` in place of a Korean name, make sure both mods are enabled and restart. The saved name stays intact.

### Choose a font

1. Open **Geode → Korean Text API → Settings → Korean Font → Choose**. Use **Prev** and **Next** to compare four samples per page. Mac, iOS and Windows list available fonts that contain “한글”. Android offers system aliases.
2. To use your own font, press **Import** and select a Korean **.ttf** or **.otf** file up to 64 MB. The picker highlights the imported file. You can skip this step for a font already on the list.
3. Press **Use** beside the sample, then **Apply** in Geode. Reopen the supported window, such as Multi Profiles. Later font changes do not require a game restart. **Preview Fonts** shows the saved selection in green.

Import immediately stores a copy under `ytlaw80.korean_text/fonts` in the active Geode config directory. The original stays untouched. A different file with the same name gets a numbered copy. Closing the picker without pressing **Use** keeps the copy for later. Multi Profile v1.0.0 can keep different copies and selections per profile.

For manual entry, select **Custom** in the picker and enter the installed font name in **Custom Font** before pressing **Apply**. Imported fonts need no manual entry.

| Platform | Presets | What to enter for Custom |
| --- | --- | --- |
| Mac | SD Gothic, SD Gothic Bold, SD Gothic Light, Apple Gothic, Apple Myungjo | PostScript name, e.g. `AppleSDGothicNeo-SemiBold` |
| iOS | SD Gothic, SD Gothic Bold, SD Gothic Light, SD Gothic Heavy | PostScript name of an available font |
| Windows | Malgun Gothic, Malgun Bold, Gulim, Dotum, Batang | Installed family name, e.g. `Malgun Gothic` |
| Android | Sans, Sans Bold, Serif, Serif Bold | System family alias, e.g. `sans-serif-medium` |

An empty custom name selects the default. System fallback may make several options look alike if a font or glyph is missing. On Windows, install or import a Korean-capable font. The setting applies to supported characters in Geode labels and input fields. Latin text, the macOS system editor and the device keyboard keep their own fonts.

### Mega Hack 9.3 on Mac

Enable **Mega Hack Font**, select an installed or imported Korean TTF or OTF with **Korean Font**, and press **Apply**. Switch Mega Hack to another language and back to Korean, or restart the game. To restore the original fonts, disable this switch and restart. Font collections and unreadable files fall back to Mega Hack's own selection.

On Apple silicon the bridge redirects Korean font URL requests only in Mega Hack 9.3. It uses [fishhook](https://github.com/facebook/fishhook/tree/aadc161ac3b80db07a9908851839a17ba63a9eb1) under its [BSD license](third_party/fishhook/LICENSE). No fonts are redistributed. The Mega Hack package stays unchanged.

### Eclipse ImGui

1. Open **Korean Text API → Settings → Eclipse Font → Link System Font**. This optional action creates a local symbolic link in the Eclipse configuration folder under `fonts`. It uses a system Hangul font regardless of the Korean Font picker.
2. In Eclipse, go to **Interface → Reload Fonts**. Select **KoreanText-System** under **Font** (or the numbered name shown in the dialog), then choose **Korean** under **Language**. Restart the game if necessary.

The link points to a system font such as Apple SD Gothic Neo or Malgun Gothic. No font is copied or bundled. If the device lacks a compatible font or disallows symbolic links, the action reports an error and does not fall back to copying. Each profile can create its own link. The button leaves existing files, language and theme settings intact. ImGui uses the selected typeface for all languages. Cocos has its own bitmap fonts.

### Developer quick start

#### 1. Include the public headers

Copy the entire `include/KoreanText/` directory from the `KoreanText` project or `ytlaw80.korean_text.geode`. The character checks in `Text.hpp` also require `name-glyphs.hpp`.

This example assumes your mod and `KoreanText` share a parent directory. Replace `MyMod` with your CMake target name.

```cmake
target_compile_features(MyMod PRIVATE cxx_std_23)
target_include_directories(MyMod PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../KoreanText/include")
if(MSVC)
    target_compile_options(MyMod PRIVATE /utf-8)
endif()
```

| Feature | Header | API mod at runtime |
| --- | --- | --- |
| UTF-8 validation, Hangul composition, and truncation by character | `KoreanText/Text.hpp` | Optional |
| Font registration, input setup, Mac editor, and Windows composition previews | `KoreanText/API.hpp` | Required to use these features |

`korean_text::get()` requests a function table through the Geode Dispatch event `ytlaw80.korean_text/api/v1`. No separate link library is required. Since C++ strings and callbacks cross module boundaries, build both mods with compatible SDKs and C++ runtimes for the same platform.

#### 2. Set up an input field and a label

Look up the API on the game thread when creating the UI. Pass valid input and label objects. This example keeps English input available if the API is missing or the fonts fail to load.

```cpp
#include <KoreanText/API.hpp>
#include <KoreanText/Text.hpp>

constexpr char allowedASCII[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -_.";

bool setupNameField(geode::TextInput* input, geode::Label* label) {
    auto api = korean_text::get();
    input->setMaxCharCount(20);
    label->setRichTextEnabled(false);

    if (!api || !api->addFonts(label) || !api->prepareInput(input)) {
        input->setFilter(allowedASCII);
        label->setText("Name");
        return false;
    }

    label->setText("이름");
    return true;
}

std::string validatedName(geode::TextInput* input) {
    return korean_text::normalize(input->getString(), 20, allowedASCII);
}
```

`prepareInput` clears the input filter. When saving, if `validatedName` returns an empty string, keep the previous value and ask the user to try again. **The 20-character limit is specific to this example.** Your mod chooses the allowed ASCII characters and the length limit.

#### 3. Handle platform-specific input

##### Open the system editor on Mac

When the user presses your button, check `hasNativeEditor()` and call `openEditor`. This example passes the confirmed text to the caller's callback.

```cpp
#include <KoreanText/API.hpp>
#include <utility>

bool requestName(std::string const& current, korean_text::Completion onAccept) {
    auto api = korean_text::get();
    if (!api || !api->hasNativeEditor()) return false;
    return api->openEditor("My Mod", "이름 입력", current, std::move(onAccept));
}
```

The return value tells you **whether the editor opened**. The asynchronous callback receives the UTF-8 string only when the user presses **OK**. Canceling skips the callback. Use `geode::Ref` or another lifetime management mechanism for UI objects. Before applying the result, check on the game thread that your window is still open. Keep the original input field available if the editor fails to open.

##### Preview composition on Windows

IME Input already sends committed characters to the Geode input field. Show the text still being composed in a separate label. The function below returns an empty string when the input loses focus, so the label can clear immediately.

```cpp
#include <KoreanText/API.hpp>

std::string compositionHint(geode::TextInput* input) {
    auto api = korean_text::get();
    if (!api || !api->hasPreedit() || !input->isFocused()) return {};
    return api->preedit();
}
```

Call `addFonts` on the preview label before displaying text. Appending the composition string to `input->getString()` can duplicate characters. Wait for composition to finish, then validate and save only the committed text.

### API v1 reference

The v1 API exposes the same function table through both event IDs. The renderer uses Geode's custom node registry for individual Unicode characters. It replaces the label's existing emoji mappings. Call `disableEmojis()` before setup if needed. Calling it or replacing the registry after setup removes the Korean glyphs. Use codepoint indices for cursor operations.


Korean Text API owns the function table. Do not free it. If a lookup fails before the mod has loaded, query again when opening the UI. Avoid permanently caching the failed lookup.

| Call | Return value and usage |
| --- | --- |
| `korean_text::get()` | Returns `APIv1 const*`, or `nullptr` if the provider is absent or does not offer v1. |
| `api->addFonts(label)` | Returns `true` when the system renderer is attached. Call it before setting the label text. |
| `api->prepareInput(input)` | After attaching the renderer, clears the input filter and disables rich text. Returns `true` on success. |
| `api->hasNativeEditor()` | Returns `true` only on Apple Silicon Mac in this release. |
| `api->openEditor(title, hint, initial, onAccept)` | Returns `true` if the system editor opens. It may fail if called off the main thread or if the window already has an attached sheet. |
| `api->hasPreedit()` | Returns `true` on Windows when `alk.ime-input` is loaded. Use `preedit()` to check whether any text is being composed. |
| `api->preedit()` | Returns the current UTF-8 composition string for the focused window on Windows, or an empty string if none is available. |

#### Validate text before saving

You can use `Text.hpp` independently of the Geode UI. `normalize(text, limit, ascii)` checks the allowed characters, combines decomposed modern Hangul jamo into syllables, and trims surrounding spaces. Empty input, invalid UTF-8, unsupported characters, and text beyond the limit all yield an empty string.

```cpp
#include <KoreanText/Text.hpp>
#include <cassert>

int main() {
    using korean_text::normalize;
    using korean_text::prefix;

    assert(normalize("  연습 2  ", 4, " 2") == "연습 2");
    assert(normalize("\u1112\u1161\u11AB", 1, "") == "한");
    assert(normalize("ㄱㅏ", 2, "") == "ㄱㅏ");
    assert(normalize("연습", 1, "").empty());
    assert(normalize("연습!", 3, "").empty());
    assert(prefix(normalize("한글 A", 4, " A"), 2) == "한글");
}
```

Pass **validated text** to `prefix(validated, count)`. It takes the first characters without splitting UTF-8 sequences in the supported character set. `normalize` combines modern Hangul jamo but keeps compatibility jamo such as `ㄱㅏ` as two characters. Its scope is limited to the supported character set and excludes emoji.

### Build and test

Run these commands on a Mac with the build tools installed. The `all` target creates the universal package at `build/ytlaw80.korean_text.geode`. The `mobile` target bundles iOS and Android. Other targets are `mac`, `windows`, `ios`, `android`, `android32`, and `android64`.

```sh
cd ~/Source/KoreanText
./build.sh all
python3 tests/dispatch/run.py
```

- Prepare `.deps` with Geode SDK 6.1.0, bindings at `c6ebc0888048bebfb55dabb91b9676604317208e`, Codegen, the CPM cache, Android NDK r29, and Windows build tools. The source ZIP excludes the tool cache. On a Windows PC, prepare the Visual Studio x64 tools, SDK, and bindings, then run `.\build-windows.ps1`.
- `tests/text.cpp` checks composition of all 11,172 modern Hangul syllables, length limits, allowed characters, and malformed UTF-8. These tests passed on Mac and in the Windows x64 build under Wine.
- After the Mac build, `tests/dispatch/run.py` uses the Geode SDK event code and a test module to check missing providers, late registration, UTF-8 transfer, and version mismatches. In-game input and rendering, physical mobile devices, and native Windows builds still need verification.

### Rendering and coverage

With Korean Text API enabled, Geode automatically displays Hangul in the Description and Changelog tabs and in the large mod list’s short descriptions. Write Korean directly in `about.md`, `changelog.md`, or the `description` field of `mod.json`. No special heading, mod ID registration, or extra metadata is required. This displays existing text without translating it.

Core Text on Apple devices, DirectWrite on Windows, and Android Canvas draw characters on demand. The renderer caches up to 384 glyph textures per active font and clears them on a font change or texture reload. The mod ships no bitmap atlases or font files. Validation retains the v1 repertoire of 11,172 modern Hangul syllables, jamo, kana, and 8,138 Han characters. The device determines actual glyph coverage.

---

### License

Copyright © 2026 ytlaw80. [Read the custom license](LICENSE.txt). Keep the original credit and license when redistributing. Commercial use of unmodified releases is allowed. Modified versions are for noncommercial use unless the author gives separate written permission. Independent programs may use the unchanged API commercially.

## 한국어

> **이전 ID의 개발용 빌드를 사용한 경우** 게임을 종료하고 `local.korean_text.geode`를 mods 폴더 밖으로 옮긴 뒤 `ytlaw80.korean_text.geode`를 설치하세요. 두 버전을 동시에 활성화하지 마세요. 이전 v1 이벤트 ID를 사용하는 모드도 계속 지원합니다.

**Geode 모드에서 한글을 표시하고 입력받기 위한 API입니다.** 개발자가 선택한 `geode::Label`과 `geode::TextInput`에 시스템 글꼴이나 직접 가져온 글꼴을 적용합니다. 게임 전체의 글꼴과 다른 모드의 입력창은 그대로 유지됩니다.

`v1.0.2` · `ytlaw80.korean_text` · Geometry Dash 2.2091 · Geode 6.1.0 · C++23

### 사용자용 설치 안내

1. 게임을 종료합니다. 배포용 ZIP을 받았다면 한 번 풀고 `ytlaw80.korean_text.geode`를 꺼내세요.
2. 데스크톱은 게임의 `geode/mods/`, 모바일은 사용 중인 런처의 `game/geode/mods/`에 **.geode 파일을 그대로** 넣습니다. 통합본과 모바일용 중 하나만 설치하세요.
3. API와 이 기능을 사용하는 모드를 활성화하고 게임을 다시 실행하세요. **이 API의 별도 입력 메뉴는 없습니다.** 지원하는 모드의 입력창을 여세요.

예를 들어 **Multi Profile v1.0.0**에서는 **설정 → Account → More → Multi Profiles → Add Profile**을 열고 `연습용 2`를 입력합니다. **Create**를 눌러 목록에 이름이 보이는지 확인하세요. 기존 이름은 **Rename → Save**로 변경합니다.

| 환경 | 입력 방법 |
| --- | --- |
| Apple Silicon Mac | 지원 모드의 **IME** 버튼으로 macOS 입력창을 엽니다. **OK**로 확정한 뒤 원래 화면에서 저장하세요. |
| Windows x64 | [IME Input](https://github.com/altalk23/IMEInput) (`alk.ime-input` v1.0.5)을 함께 켜세요. 조합 중인 글자가 남으면 Enter로 확정한 뒤 저장합니다. |
| iOS arm64 · Android ARM 32/64비트 | 기기 키보드에서 확정한 글자를 Geode 입력칸이 받습니다. 키보드와 런처에 따라 조합 방식이 달라집니다. |

**설치했는데도 한글이 안 보인다면** 해당 모드가 이 API를 사용하는지 먼저 확인하세요. Multi Profile에서 `Slot 1`이 기존 한글 이름 대신 보이면 두 모드가 활성화됐는지 확인하고 다시 실행하세요. 저장된 이름은 유지됩니다.

### 글꼴 선택

1. **Geode → Korean Text API → 설정 → Korean Font → Choose**를 여세요. **Prev**와 **Next**로 글꼴을 한 페이지에 네 개씩 비교할 수 있습니다. Mac, iOS, Windows는 ‘한글’을 표시할 수 있는 설치 글꼴을 보여 주고 Android는 시스템 글꼴 별칭을 제공합니다.
2. 직접 받은 글꼴을 쓰려면 **Import**를 누르고 한글을 지원하는 **.ttf** 또는 **.otf** 파일을 고르세요. 최대 64MB까지 지원합니다. 가져온 파일이 초록색으로 표시됩니다. 목록에 이미 있는 글꼴은 바로 선택하세요.
3. 원하는 글꼴 옆의 **Use**를 누른 뒤 Geode 설정에서 **Apply**를 누르세요. Multi Profiles 등 사용 중인 창을 다시 열면 반영됩니다. 글꼴을 바꿀 때마다 게임을 재시작할 필요는 없습니다. **Preview Fonts**에서는 저장된 선택이 초록색으로 표시됩니다.

파일을 가져오면 현재 Geode 설정 폴더 아래 `ytlaw80.korean_text/fonts`에 사본이 생깁니다. 원본은 그대로 두고, 이름이 같은 다른 파일에는 번호를 붙입니다. **Use**를 누르지 않고 닫아도 사본은 목록에 남습니다. Multi Profile v1.0.0에서는 프로필별로 글꼴 파일과 선택을 따로 관리할 수 있습니다.

이름을 직접 입력하려면 **Choose**에서 **Custom**을 선택하고 **Custom Font**에 설치된 글꼴의 이름을 입력한 뒤 **Apply**를 누르세요. 파일을 가져온 경우에는 이름을 입력할 필요가 없습니다.

| 플랫폼 | 기본 선택지 | Custom에 입력할 값 |
| --- | --- | --- |
| Mac | SD Gothic, SD Gothic Bold, SD Gothic Light, Apple Gothic, Apple Myungjo | 설치된 글꼴의 PostScript 이름. 예시 `AppleSDGothicNeo-SemiBold` |
| iOS | SD Gothic, SD Gothic Bold, SD Gothic Light, SD Gothic Heavy | 사용 가능한 글꼴의 PostScript 이름 |
| Windows | Malgun Gothic, Malgun Bold, Gulim, Dotum, Batang | 설치된 글꼴 패밀리 이름. 예시 `Malgun Gothic` |
| Android | Sans, Sans Bold, Serif, Serif Bold | 시스템 글꼴 별칭. 예시 `sans-serif-medium` |

Custom Font를 비워 두면 기본 글꼴을 사용합니다. 기기에 원하는 글꼴이나 글자가 없으면 대체 글꼴이 사용돼 여러 선택지가 같아 보일 수 있습니다. Windows에서는 한글을 지원하는 글꼴을 설치하거나 가져오세요. 이 설정은 Geode 라벨과 입력칸의 지원 문자에 적용됩니다. 영문, macOS 시스템 입력창, 기기 키보드의 글꼴은 그대로 유지됩니다.

### Mac용 Mega Hack 9.3

**Mega Hack Font**를 켜고 **Korean Font → Choose**에서 한글을 지원하는 TTF 또는 OTF 글꼴을 선택한 후 **Use → Apply**를 누르세요. Mega Hack에서 다른 언어로 바꿨다가 한국어를 다시 선택하거나 게임을 재시작하세요. 원래 글꼴로 돌아가려면 이 옵션을 끄고 게임을 재시작하세요. 글꼴 모음이나 읽을 수 없는 파일을 선택하면 기존 글꼴을 사용합니다.

Apple Silicon Mac에서 Mega Hack 9.3의 한국어 글꼴 경로 요청에만 적용됩니다. [fishhook](https://github.com/facebook/fishhook)과 [라이선스](third_party/fishhook/LICENSE)를 포함하며 글꼴은 배포하지 않습니다. Mega Hack 원본 파일은 그대로 유지합니다.

### Eclipse ImGui 한글 표시

1. **Korean Text API → 설정 → Eclipse Font → Link System Font**를 누르세요. 버튼을 누를 때만 Eclipse 설정 폴더 안의 `fonts`에 시스템 한글 글꼴을 가리키는 심볼릭 링크를 만듭니다. Korean Font에서 고른 글꼴과 별개로 동작합니다.
2. Eclipse의 **Interface → Reload Fonts**를 누르세요. **Font**에서 **KoreanText-System**을 고른 뒤 **Language → Korean**을 선택하세요. 기존 파일과 이름이 겹치면 안내 창에 표시된 번호가 붙은 이름을 고르세요. 목록에 나타나지 않으면 게임을 다시 시작하세요.

Mac에서는 Apple SD 산돌고딕 Neo, Windows에서는 맑은 고딕 등 기기에 있는 글꼴을 사용합니다. 시스템 글꼴을 복사하거나 배포 파일에 넣지 않습니다. 지원하는 글꼴이 없거나 링크 생성이 차단된 환경에서는 오류를 표시하고 중단합니다. 프로필마다 따로 연결할 수 있습니다. 기존 파일과 Eclipse의 언어 및 테마 설정은 변경하지 않습니다. ImGui에서 선택한 글꼴은 모든 언어에 적용됩니다. Cocos 메뉴는 별도 비트맵 글꼴을 사용합니다.

### 개발자용 빠른 시작

#### 1. 공개 헤더 연결

`KoreanText` 프로젝트 또는 `ytlaw80.korean_text.geode` 안에서 `include/KoreanText/` 디렉터리 전체를 가져오세요. `Text.hpp`가 문자 지원 범위를 확인할 때 `name-glyphs.hpp`도 사용합니다.

아래 예제는 소비 모드와 `KoreanText`가 같은 상위 폴더에 있는 경우입니다. `MyMod`를 실제 CMake 타깃 이름으로 바꾸세요.

```cmake
target_compile_features(MyMod PRIVATE cxx_std_23)
target_include_directories(MyMod PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../KoreanText/include")
if(MSVC)
    target_compile_options(MyMod PRIVATE /utf-8)
endif()
```

| 필요한 기능 | 포함할 헤더 | 실행 시 API 모드 |
| --- | --- | --- |
| UTF-8 검사, 한글 자모 조합, 글자 단위 자르기 | `KoreanText/Text.hpp` | 없어도 동작 |
| 글꼴 등록, 입력칸 설정, Mac 편집기, Windows 조합 문자 조회 | `KoreanText/API.hpp` | 기능 사용 시 필요 |

`korean_text::get()`은 Geode Dispatch 이벤트 `ytlaw80.korean_text/api/v1`을 통해 함수 테이블을 요청합니다. 별도 링크 라이브러리는 필요 없습니다. C++ 문자열과 콜백이 모드 경계를 넘으므로 같은 플랫폼의 호환되는 SDK와 C++ 런타임으로 빌드하세요.

#### 2. 한글 입력칸과 라벨 준비

게임 스레드에서 UI를 만들 때 API를 조회하세요. 아래 코드는 API가 없거나 글꼴을 불러오지 못하면 영문 입력을 유지합니다. 입력칸과 라벨은 생성에 성공한 객체를 전달합니다.

```cpp
#include <KoreanText/API.hpp>
#include <KoreanText/Text.hpp>

constexpr char allowedASCII[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -_.";

bool setupNameField(geode::TextInput* input, geode::Label* label) {
    auto api = korean_text::get();
    input->setMaxCharCount(20);
    label->setRichTextEnabled(false);

    if (!api || !api->addFonts(label) || !api->prepareInput(input)) {
        input->setFilter(allowedASCII);
        label->setText("Name");
        return false;
    }

    label->setText("이름");
    return true;
}

std::string validatedName(geode::TextInput* input) {
    return korean_text::normalize(input->getString(), 20, allowedASCII);
}
```

`prepareInput`은 입력 필터를 비웁니다. 저장할 때 `validatedName`이 빈 문자열을 반환하면 기존 값을 덮어쓰지 말고 입력을 다시 요청하세요. **20자 제한은 예제에서 정한 값**입니다. 모드마다 허용할 ASCII 문자와 글자 수를 정할 수 있습니다.

#### 3. 플랫폼별 입력 처리

##### Mac에서 시스템 편집기 열기

버튼을 누르면 `hasNativeEditor()`를 확인하고 `openEditor`를 호출합니다. 다음 코드는 확인된 값을 호출자에게 전달합니다.

```cpp
#include <KoreanText/API.hpp>
#include <utility>

bool requestName(std::string const& current, korean_text::Completion onAccept) {
    auto api = korean_text::get();
    if (!api || !api->hasNativeEditor()) return false;
    return api->openEditor("My Mod", "이름 입력", current, std::move(onAccept));
}
```

반환값은 **창이 열렸는지**만 알려줍니다. **OK**를 눌러야 UTF-8 문자열이 비동기 콜백에 전달됩니다. 취소하면 콜백을 호출하지 않습니다. UI에 값을 반영할 때는 `geode::Ref` 등으로 객체 수명을 관리하고, 게임 스레드에서 창이 아직 열려 있는지 확인하세요. 창을 열지 못하면 기존 입력칸을 계속 사용할 수 있게 하세요.

##### Windows에서 조합 중인 글자 보여 주기

IME Input이 확정한 문자는 Geode 입력칸에 이미 들어갑니다. 아직 조합 중인 값은 별도 라벨에만 보여 주세요. 아래 함수는 포커스가 사라지면 빈 문자열을 반환하므로 라벨을 바로 비울 수 있습니다.

```cpp
#include <KoreanText/API.hpp>

std::string compositionHint(geode::TextInput* input) {
    auto api = korean_text::get();
    if (!api || !api->hasPreedit() || !input->isFocused()) return {};
    return api->preedit();
}
```

조합 표시용 라벨에도 `addFonts`를 먼저 호출하세요. 조합 문자열을 `input->getString()` 뒤에 직접 붙이면 글자가 중복될 수 있습니다. 조합이 끝난 다음 확정된 입력값만 검증하고 저장하세요.

### API v1 참조

v1 API는 두 이벤트 ID를 통해 같은 함수 테이블을 제공합니다. 렌더러가 유니코드 문자별로 Geode 사용자 정의 노드를 등록하면서 기존 이모지 매핑을 교체합니다. `disableEmojis()`가 필요하다면 글꼴을 적용하기 전에 호출하세요. 적용한 뒤 호출하거나 레지스트리를 교체하면 한글 표시가 사라집니다. 커서 처리에는 코드 포인트 인덱스를 사용하세요.


함수 테이블의 소유자는 Korean Text API입니다. 호출자가 해제하지 마세요. 모드가 아직 로드되지 않은 시점의 조회 실패를 영구적으로 저장하지 말고 UI를 열 때 다시 조회하세요.

| 호출 | 반환값과 주의 사항 |
| --- | --- |
| `korean_text::get()` | `APIv1 const*`를 반환합니다. 제공자가 없거나 v1을 제공하지 않으면 `nullptr`입니다. |
| `api->addFonts(label)` | 시스템 글꼴 렌더러 연결에 성공하면 `true`입니다. 라벨에 텍스트를 넣기 전에 호출하세요. |
| `api->prepareInput(input)` | 글꼴 등록에 성공하면 필터를 비우고 리치 텍스트를 끕니다. 성공 시 `true`입니다. |
| `api->hasNativeEditor()` | 현재 빌드에서는 Apple Silicon Mac에서만 `true`입니다. |
| `api->openEditor(title, hint, initial, onAccept)` | 시스템 입력창을 열면 `true`입니다. 메인 스레드가 아니거나 다른 시트가 열려 있으면 실패할 수 있습니다. |
| `api->hasPreedit()` | Windows에서 `alk.ime-input`이 로드된 경우 `true`입니다. 현재 조합 중인 글자의 유무는 `preedit()`으로 확인하세요. |
| `api->preedit()` | 포커스를 가진 Windows 창의 조합 문자열을 UTF-8로 반환합니다. 값이 없으면 빈 문자열입니다. |

#### 저장용 텍스트 처리

`Text.hpp`는 Geode UI 없이도 사용할 수 있습니다. `normalize(text, limit, ascii)`는 허용 문자를 검사하고 현대 한글의 분리된 자모를 조합한 뒤 앞뒤 공백을 제거합니다. 빈 입력, 잘못된 UTF-8, 미지원 문자, 글자 수 초과는 모두 빈 문자열을 반환합니다.

```cpp
#include <KoreanText/Text.hpp>
#include <cassert>

int main() {
    using korean_text::normalize;
    using korean_text::prefix;

    assert(normalize("  연습 2  ", 4, " 2") == "연습 2");
    assert(normalize("\u1112\u1161\u11AB", 1, "") == "한");
    assert(normalize("ㄱㅏ", 2, "") == "ㄱㅏ");
    assert(normalize("연습", 1, "").empty());
    assert(normalize("연습!", 3, "").empty());
    assert(prefix(normalize("한글 A", 4, " A"), 2) == "한글");
}
```

`prefix(validated, count)`에는 **검증을 통과한 문자열**을 전달하세요. 이 함수는 지원 문자 범위에서 UTF-8 바이트를 자르지 않고 앞쪽 글자를 가져옵니다. `normalize`는 현대 한글 자모를 조합하지만 호환 자모 `ㄱㅏ`는 두 글자로 유지합니다. 모든 유니코드 문자나 이모지를 지원하는 범용 정규화 함수는 아닙니다.

### 빌드와 테스트

도구가 준비된 Mac에서 아래 명령을 실행하세요. `all`은 통합본 `build/ytlaw80.korean_text.geode`를 만듭니다. `mobile`은 iOS와 Android를 묶습니다. `mac`, `windows`, `ios`, `android`, `android32`, `android64`도 선택할 수 있습니다.

```sh
cd ~/Source/KoreanText
./build.sh all
python3 tests/dispatch/run.py
```

- `.deps`에 Geode SDK 6.1.0, 바인딩 `c6ebc0888048bebfb55dabb91b9676604317208e`, Codegen, CPM 캐시, Android NDK r29 및 Windows 도구를 준비합니다. 소스 ZIP에는 도구 캐시가 포함되지 않습니다. Windows PC에서는 Visual Studio x64 도구, SDK와 바인딩을 준비하고 `.\build-windows.ps1`을 실행합니다.
- `tests/text.cpp`는 현대 한글 11,172자의 조합과 길이, 허용 문자, 잘못된 UTF-8을 검사합니다. Mac 네이티브와 Wine의 Windows x64 테스트에서 확인했습니다.
- `tests/dispatch/run.py`는 Mac 빌드 후 Geode SDK 이벤트 코드와 테스트용 모듈을 사용해 API 부재, 늦은 등록, UTF-8 전달과 버전 불일치를 검사합니다. 게임 내 입력과 글꼴 렌더링, 모바일 실기기와 Windows PC 직접 빌드는 검증 전입니다.

### 글꼴 렌더링과 지원 문자

Korean Text API를 켜면 Geode의 설명과 변경 내역 탭, 큰 목록의 짧은 설명에서 한글을 자동으로 감지해 표시합니다. `about.md`, `changelog.md` 또는 `mod.json`의 `description`에 한국어를 그대로 적으면 됩니다. 별도 제목이나 모드 ID 등록, 추가 설정은 필요 없습니다. 원문을 자동 번역하는 기능은 없습니다.

Apple 기기의 Core Text, Windows의 DirectWrite, Android의 Canvas가 필요한 글자를 그립니다. 활성 글꼴에서 최대 384자까지 텍스처를 보관하고 글꼴 변경 또는 텍스처 재로드 시 캐시를 비웁니다. 모드에는 비트맵 글자 이미지와 폰트 파일이 들어 있지 않습니다. 입력 검사는 기존 이름과 호환되도록 한글 완성형 11,172자와 자모, 가나, 한자 8,138자를 계속 허용합니다. 실제 표시는 기기가 제공하는 글꼴에 따라 달라집니다.

### 라이선스

Copyright © 2026 ytlaw80. [라이선스 전문](LICENSE.txt)을 확인하세요. 재배포할 때 원저작자 표시와 라이선스를 유지하세요. 원본의 상업적 이용은 허용합니다. 수정본은 원저작자의 별도 서면 허가가 있어야 상업적으로 이용할 수 있습니다. 별도로 개발한 프로그램에서 변경하지 않은 API를 상업적으로 사용하는 것도 허용합니다.
