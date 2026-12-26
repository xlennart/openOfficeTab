# openOfficeTab

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [Français](README.fr.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md) · **한국어** · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md)

**Word, Excel, PowerPoint 문서를 브라우저처럼 탭으로 관리합니다.**

무료 오픈 소스(MIT)입니다. 64비트 Windows에서 32비트 및 64비트 데스크톱 Office를 지원합니다. 관리 센터는 64비트입니다.

[다운로드 v0.3.3](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.3) · [CNB](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.3.3) · [릴리스 정보](docs/release-notes-v0.3.3.md)

0.3.3에서는 문서 목록을 파일 이름으로 검색할 수 있습니다. 측면 탭 높이와 창 가장자리의 표시 영역을 늘리고 탭 메뉴 모서리를 둥글게 다듬었습니다.

0.3.2에서는 탭 표시줄을 왼쪽이나 오른쪽에 배치하고, 너비를 조절하거나 접을 수 있습니다. 설정을 켜면 창 가장자리에 마우스를 올렸을 때 잠시 펼쳐집니다. 관리 센터에서 탭 옵션을 한곳에서 관리하고 설정을 JSON으로 내보내거나 가져올 수 있습니다. Word의 지원되는 표시 모드에서는 탭 표시줄 색상이 작업 영역 배경과 어울리도록 조정됩니다.

## 설치 및 업데이트

1. 문서를 저장하고 Word, Excel, PowerPoint 및 openOfficeTab 관리 센터를 종료합니다.
2. `openOfficetab-0.3.3-setup-x64.exe`를 실행하고 설치할 Office 구성 요소를 선택합니다. ZIP을 받았다면 전체 압축을 푼 뒤 `Install.cmd`를 실행합니다.
3. Office 문서를 다시 열면 리본 아래에 탭 표시줄이 나타납니다. 설치 프로그램이 Office의 비트 버전에 맞는 추가 기능을 설치합니다.
4. 제거하려면 관리 센터에서 제거를 선택하거나 ZIP에 포함된 `Uninstall.cmd`를 실행합니다. 기본적으로 설정과 로그가 유지됩니다.

받은 설치 파일의 SHA-256을 릴리스의 `SHA256SUMS.txt`와 비교할 수 있습니다.

```powershell
Get-FileHash .\openOfficetab-0.3.3-setup-x64.exe -Algorithm SHA256
```

## 기본 사용법

- 탭을 클릭해 문서를 전환하고, 끌어 순서를 바꾸고, 마우스 가운데 버튼으로 닫습니다. 탭 표시줄의 **＋**로 문서를 만들 수 있습니다.
- 탭을 마우스 오른쪽 버튼으로 클릭한 후 **이 그룹을 파일 이름순으로 정렬**을 선택합니다. 현재 그룹만 바뀌며, 파일 이름 끝의 숫자도 1, 2, 10 순으로 정렬됩니다.
- 탭이 많아지면 여러 줄로 표시됩니다. 탭의 오른쪽 가장자리를 끌어 너비를 조정할 수 있습니다. 관리 센터에서 한 줄 스크롤, 분리형 탭 표시줄 색상, 바로 가기 키를 설정할 수 있습니다.
- 리본이나 탭 메뉴에서 문서를 별도 창으로 보낼 수 있습니다. Word, Excel, PowerPoint 문서를 하나의 그룹에 직접 추가할 수 있습니다. 그룹은 현재 세션에서만 유지됩니다.
- 일반 PPTX 및 Strict PPTX는 열어 둔 상태에서 이름을 바꿀 수 있습니다. 다른 지원 형식은 다시 열리며 실행 취소 기록이 초기화될 수 있습니다.

## 표시 언어

관리 센터에서 **한국어** 또는 **Windows 설정 사용**을 선택할 수 있습니다. 설치 프로그램, 업데이트 창과 Office 추가 기능이 언어 설정을 공유합니다. 실제 파일 이름과 경로, 문서 내용은 원문 그대로 표시됩니다.

중국어 간체, 영어, 프랑스어 이외의 화면에서는 글자가 잘리거나 줄바꿈 또는 번역이 어색할 수 있습니다. 문제가 있는 언어와 페이지 또는 메뉴를 알려 주세요. 가능하면 화면 캡처도 첨부해 주세요.

[문제 신고](https://github.com/xlennart/openOfficeTab/issues/new?template=bug_report.yml) · [설치 가이드 (English)](docs/installation.en.md) · [MIT](LICENSE)
