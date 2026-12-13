# UnLua

**한국어** · [English](README_EN.md) · [简体中文](README_CN.md)

UnLua는 언리얼 엔진의 게임플레이 로직을 Lua로 작성할 수 있는 플러그인입니다. 블루프린트 액터에 Lua 모듈을 연결하면 같은 액터의 프로퍼티를 읽고 쓰거나 `BeginPlay`, 입력, 네트워크 복제 알림 같은 이벤트를 Lua에서 처리할 수 있습니다.

## 엔진 버전 선택

프로젝트에서 사용하는 엔진에 맞춰 브랜치를 선택하세요. 두 브랜치 모두 **Lua 5.5.1**을 포함합니다.

| 언리얼 엔진 | 브랜치 | 검증 환경 |
| --- | --- | --- |
| UE 5.9 | [ue-5.9](https://github.com/mazelines/UnLua/tree/ue-5.9) | UE 5.9.0 릴리즈, Win64 Development Editor |
| UE 5.5.4 | [ue-5.5.4](https://github.com/mazelines/UnLua/tree/ue-5.5.4) | UE 5.5.4 소스 빌드, Win64 Development Editor |

기존 C++ 프로젝트에 설치하려면 선택한 브랜치의 [Plugins/UnLua](Plugins/UnLua) 폴더를 프로젝트의 `Plugins` 아래에 복사하세요. 에디터의 **편집 → 플러그인**에서 UnLua를 활성화하고 프로젝트의 에디터 타깃을 빌드합니다.

## 첫 예제 실행

1. 선택한 브랜치에서 [TPSProject.uproject](TPSProject.uproject)를 해당 버전의 언리얼 에디터로 엽니다. 프로젝트 모듈 빌드를 요청하면 빌드를 진행합니다.
2. 콘텐츠 브라우저에서 `Content/Tutorials/01_HelloWorld` 폴더의 **HelloWorld** 맵을 엽니다.
3. **플레이**를 누르면 화면과 출력 로그에 `Hello World!`가 표시됩니다. 메시지를 바꾸려면 [01_HelloWorld.lua](Content/Script/Tutorials/01_HelloWorld.lua)의 `Initialize` 함수를 수정하세요.

## 내 블루프린트에 Lua 연결하기

1. 액터 블루프린트를 열고 **UnLua → Bind**를 선택합니다.
2. 블루프린트의 `GetModuleName` 반환값을 `Actors.BP_Greeter`로 설정하고 컴파일한 뒤 저장합니다.
3. **UnLua → Create Lua Template**을 선택합니다. 모듈 이름의 점은 폴더 구분자에 대응하므로 스크립트는 `Content/Script/Actors/BP_Greeter.lua`에 생성됩니다.
4. 스크립트에 아래 코드를 저장하고, 해당 블루프린트 액터를 레벨에 배치한 뒤 플레이합니다. 출력 로그에 액터 이름이 표시됩니다.

```lua
local M = UnLua.Class()

function M:ReceiveBeginPlay()
    print("Hello from " .. self:GetName())
end

return M
```

## 기능별 예제

| 하고 싶은 작업 | 예제 |
| --- | --- |
| 블루프린트 이벤트를 Lua에서 구현하고 원래 함수 호출하기 | [블루프린트 이벤트 재정의](Content/Script/Tutorials/02_OverrideBlueprintEvents.lua) |
| 액터를 생성할 때 Lua 모듈 지정하기 | [동적 바인딩](Content/Script/Tutorials/04_DynamicBinding.lua) |
| 델리게이트에 콜백을 연결하고 해제하기 | [델리게이트 바인딩](Content/Script/Tutorials/05_BindDelegates.lua) |
| Lua에서 언리얼의 `TArray`, `TSet`, `TMap` 다루기 | [네이티브 컨테이너](Content/Script/Tutorials/06_NativeContainers.lua) |
| Lua 코루틴에서 잠복 함수(Latent Function) 호출하기 | [잠복 함수 호출](Content/Script/Tutorials/07_CallLatentFunction.lua) |
| C++에서 Lua 함수를 호출하거나 리플렉션 밖의 C++ 타입을 Lua에 노출하기 | [C++에서 Lua 호출](Content/Script/Tutorials/08_CppCallLua.lua) · [정적 바인딩](Content/Script/Tutorials/09_StaticExport.lua) |
| 프로퍼티 복제 알림이나 애니메이션 노티파이 처리하기 | [네트워크 복제](Content/Script/Tutorials/10_Replications.lua) · [발소리 노티파이](Content/Script/Tutorials/AN_FootStep.lua) |

## 참고 문서

- [프로그래밍 가이드 (영문)](Docs/EN/UnLua_Programming_Guide.md)
- [Lua API 레퍼런스 (영문)](Docs/EN/API.md)
- [자주 묻는 질문 (영문)](Docs/EN/FAQ.md)
- [플러그인 설정 (중문)](Docs/CN/Settings.md)

UnLua는 [MIT 라이선스](LICENSE.TXT)로 배포됩니다.
