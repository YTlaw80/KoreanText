# Korean Text API

Adds Korean text support to labels and input fields in mods that use this API. Other game text stays unchanged.

## Choose a font

Open **Settings > Korean Font > Choose** to compare samples. Press **Import** for a Korean TTF or OTF file up to 64 MB. Each profile keeps a local copy. To use an installed font by name, select **Custom** and fill in **Custom Font**.

Press **Use** next to a font, then **Apply**. Reopen the text window to see the change. **Preview Fonts** marks the saved selection in green. Missing characters may use a fallback font. Use Multi Profile **v1.0.0** or newer.

## Eclipse ImGui

Press **Link System Font** to make the device's Hangul font available to Eclipse ImGui. Open **Interface → Reload Fonts**, choose **KoreanText-System**, then select **Korean**. This requires symbolic link support. No font is copied or bundled. Cocos uses separate bitmap fonts.

## Using a supported mod

Enable this mod and restart the game. In **Multi Profile**, open **Settings > Account > More > Multi Profiles** and choose **Add Profile** or **Rename**.

- **Mac** - Press **IME**, type in the system editor, and confirm with **OK**. Save the name in the original window.
- **Windows** - Enable **IME Input** as well. Finish composing the last character before saving.
- **iOS and Android** - Confirm the text with your device keyboard.

<mod:alk.ime-input>

## For mod developers

The package includes C++ headers in **include/KoreanText**. Use **API.hpp** for font registration and IME tools. Query the API when creating your UI and keep a fallback for users who do not have it installed.

Use **Text.hpp** for supported character checks, Hangul composition, and text length limits. These helpers also work offline without the API mod loaded.

System fonts are rendered on demand. Use the v1 API to attach the renderer to a label. Do not reset the emoji registry after attaching the renderer.

# 한국어

**Korean Text API**를 사용하는 모드에서 한글을 표시하고 입력할 수 있습니다. 게임의 다른 문구는 그대로 유지됩니다.

## 글꼴 선택

1. **Settings → Korean Font → Choose**에서 글꼴별 미리보기를 비교하세요.
2. 원하는 글꼴 옆의 **Use**를 누른 뒤 **Apply**로 저장하세요.
3. 글자가 표시되는 창을 다시 여세요. **Preview Fonts**에서 저장한 글꼴은 초록색으로 표시됩니다.

**Import**를 누르면 최대 64MB의 한글 TTF 또는 OTF 파일을 가져올 수 있습니다. 가져온 파일은 프로필마다 따로 저장됩니다. 기기에 설치된 글꼴을 이름으로 지정하려면 **Custom**을 선택한 뒤 **Custom Font**에 이름을 입력하세요. 선택한 글꼴에 없는 문자는 다른 글꼴로 표시될 수 있습니다.

Multi Profile과 함께 사용할 때는 **Multi Profile v1.0.0** 이상을 사용하세요.

## Eclipse ImGui 글꼴

1. **Link System Font**를 눌러 기기의 한글 시스템 글꼴을 Eclipse ImGui에 연결하세요.
2. Eclipse에서 **Interface → Reload Fonts**를 실행하고 **KoreanText-System**을 선택하세요.
3. 언어를 **Korean**으로 설정하세요.

이 기능을 사용하려면 기기에서 심볼릭 링크를 지원해야 합니다. 글꼴 파일은 복사하거나 모드에 포함하지 않습니다. Cocos 화면은 별도의 비트맵 글꼴을 사용합니다.

## 지원 모드에서 한글 입력

Korean Text API를 켜고 게임을 다시 시작하세요. **Multi Profile**에서는 **설정 → 계정 → 더 보기 → Multi Profiles**를 열고 **Add Profile** 또는 **Rename**을 선택하세요.

- **Mac**에서는 **IME**를 눌러 시스템 입력 창에서 한글을 입력하세요. **OK**를 누르고 원래 창에서 이름을 저장하세요.
- **Windows**에서는 **IME Input**도 켜세요. 마지막 글자의 조합을 마친 뒤 이름을 저장하세요.
- **iOS와 Android**에서는 기기 키보드의 완료 버튼을 누르세요.

## 모드 개발자 안내

패키지의 `include/KoreanText`에 C++ 헤더가 있습니다. 글꼴 등록과 IME 기능은 `API.hpp`를 사용하세요. UI를 만들 때 API 사용 가능 여부를 확인하고, 설치하지 않은 사용자도 기본 기능을 쓸 수 있도록 처리하세요.

`Text.hpp`는 지원 문자 확인, 한글 조합과 글자 수 제한에 사용합니다. 이 기능은 API 모드가 로드되지 않아도 오프라인에서 동작합니다.

시스템 글꼴은 필요할 때 렌더링합니다. v1 API로 라벨에 렌더러를 연결한 뒤에는 이모지 등록 정보를 초기화하지 마세요.
