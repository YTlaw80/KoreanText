# v1.0.2

- Geode now displays Hangul automatically in mod descriptions, changelogs and short descriptions in the large mod list. Any mod can use this without registering its ID or adding metadata.
- Korean text keeps the selected font when switching tabs. Existing emoji remain available, and English-only documents keep their original layout.
- Added font integration for Eclipse ImGui and Mega Hack 9.3 on Mac. See the README for setup and platform requirements.
- Reduced repeated font lookups and reused the selected font when drawing consecutive characters on macOS and iOS.

- Geode의 모드 설명, 변경 내역, 큰 목록의 짧은 설명에서 한글을 자동으로 감지합니다. 모드 ID 등록이나 별도 설정은 필요 없습니다.
- 탭을 오갈 때도 선택한 글꼴을 적용하고 기존 이모지를 유지합니다. 영어만 있는 문서는 원래 배치를 유지합니다.
- Eclipse ImGui와 Mac용 Mega Hack 9.3에 글꼴을 연결할 수 있습니다. 설정 방법과 지원 환경은 README에서 확인하세요.
- 글꼴을 반복해서 찾는 작업을 줄이고 macOS와 iOS에서는 연속으로 글자를 그릴 때 선택한 글꼴을 재사용합니다.

# v1.0.1

- Added the mod icon and Geode index metadata.

- 모드 아이콘과 Geode 등록 정보를 추가했습니다.

# v1.0.0

First public release of Korean Text API.

- Add Korean text to selected Geode labels and input fields through the v1 API.
- Compare Korean samples, select a system font or import a TTF or OTF file for the active profile.
- Render characters on demand on macOS, Windows, iOS and Android.
- Use the native editor on Mac or view composition with IME Input on Windows.
- Include the public C++ headers for Hangul composition, character validation and text length limits.
- Link the system Hangul font to Eclipse ImGui on request without copying font files or changing language and theme settings.
