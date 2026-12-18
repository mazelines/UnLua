// Tencent is pleased to support the open source community by making UnLua available.
// 
// Copyright (C) 2019 Tencent. All rights reserved.
//
// Licensed under the MIT License (the "License"); 
// you may not use this file except in compliance with the License. You may obtain a copy of the License at
//
// http://opensource.org/licenses/MIT
//
// Unless required by applicable law or agreed to in writing, 
// software distributed under the License is distributed on an "AS IS" BASIS, 
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. 
// See the License for the specific language governing permissions and limitations under the License.


#include "UnLuaEditorFunctionLibrary.h"
#include "Modules/ModuleManager.h"
#include "DirectoryWatcherModule.h"
#include "IDirectoryWatcher.h"
#include "SocketSubsystem.h"
#include "UnLua.h"
#include "UnLuaEditorSettings.h"
#include "UnLuaFunctionLibrary.h"
#include "Common/UdpSocketBuilder.h"
#include "Interfaces/IPluginManager.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

void UUnLuaEditorFunctionLibrary::WatchScriptDirectory()
{
    FDirectoryWatcherModule& DirectoryWatcherModule = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>("DirectoryWatcher");
    IDirectoryWatcher* DirectoryWatcher = DirectoryWatcherModule.Get();
    if (DirectoryWatcher)
    {
        const auto& Delegate = IDirectoryWatcher::FDirectoryChanged::CreateStatic(&UUnLuaEditorFunctionLibrary::OnLuaFilesModified);
        const auto& ScriptRootPath = UUnLuaFunctionLibrary::GetScriptRootPath();
        DirectoryWatcher->RegisterDirectoryChangedCallback_Handle(ScriptRootPath, Delegate, DirectoryWatcherHandle);
    }
}

namespace
{
    constexpr int32 MaxVersionBytes = 256;

    bool ParseVersion(const FString& Text, uint32 (&Parts)[3])
    {
        int32 Pos = 0;
        for (int32 Index = 0; Index < 3; ++Index)
        {
            const int32 Start = Pos;
            uint32 Value = 0;
            while (Pos < Text.Len() && Text[Pos] >= '0' && Text[Pos] <= '9')
            {
                const uint32 Digit = Text[Pos++] - '0';
                if (Value > (MAX_uint32 - Digit) / 10)
                    return false;
                Value = Value * 10 + Digit;
            }
            if (Pos == Start)
                return false;
            Parts[Index] = Value;
            if (Index < 2 && (Pos == Text.Len() || Text[Pos++] != '.'))
                return false;
        }
        return Pos == Text.Len();
    }

    bool IsNewerVersion(const FString& Current, const uint8* Bytes, int32 Size, FString& Remote)
    {
        if (Size <= 0 || Size > MaxVersionBytes)
            return false;
        if (Bytes[Size - 1] == 0)
            --Size;

        Remote.Reset(Size);
        for (int32 Index = 0; Index < Size; ++Index)
        {
            if (Bytes[Index] == 0 || Bytes[Index] > 127)
                return false;
            Remote.AppendChar(static_cast<TCHAR>(Bytes[Index]));
        }
        Remote.TrimStartAndEndInline();

        uint32 LocalParts[3], RemoteParts[3];
        if (!ParseVersion(Current.TrimStartAndEnd(), LocalParts) || !ParseVersion(Remote, RemoteParts))
            return false;
        for (int32 Index = 0; Index < 3; ++Index)
        {
            if (RemoteParts[Index] != LocalParts[Index])
                return RemoteParts[Index] > LocalParts[Index];
        }
        return false;
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUnLuaUpdateVersionTest, "UnLua.Editor.UpdateVersion",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FUnLuaUpdateVersionTest::RunTest(const FString& Parameters)
{
    FString Remote;
    const auto Check = [&](const ANSICHAR* Data, int32 Size)
    {
        return IsNewerVersion(TEXT("2.3.6"), reinterpret_cast<const uint8*>(Data), Size, Remote);
    };
    TestFalse(TEXT("Older version"), Check("2.1.3", 5));
    TestFalse(TEXT("Same version"), Check("2.3.6", 5));
    TestTrue(TEXT("Larger patch"), Check("2.3.10", 6));
    TestTrue(TEXT("Larger minor"), Check("2.4.0", 5));
    TestTrue(TEXT("Larger major with whitespace and terminal NUL"), Check(" 3.0.0\r\n", 9));
    TestEqual(TEXT("Display trimmed version"), Remote, FString(TEXT("3.0.0")));
    TestFalse(TEXT("No data"), Check("", 0));
    TestFalse(TEXT("Error response"), Check("error", 5));
    TestFalse(TEXT("Embedded NUL"), Check("3.0.0\0x", 7));
    TestFalse(TEXT("Missing component"), Check("3..0", 4));
    TestFalse(TEXT("Trailing component"), Check("3.0.0.1", 7));
    TestFalse(TEXT("Overflow"), Check("3.0.4294967296", 14));
    TestTrue(TEXT("Largest component"), Check("3.0.4294967295", 14));
    uint8 Boundary[MaxVersionBytes + 1];
    FMemory::Memset(Boundary, ' ', sizeof(Boundary));
    FMemory::Memcpy(Boundary, "2.3.7", 5);
    TestTrue(TEXT("Exact length limit"), IsNewerVersion(TEXT("2.3.6"), Boundary, MaxVersionBytes, Remote));
    TestFalse(TEXT("Oversized datagram"), IsNewerVersion(TEXT("2.3.6"), Boundary, sizeof(Boundary), Remote));
    TestFalse(TEXT("Invalid local version"), IsNewerVersion(TEXT("2.3.x"), Boundary, 5, Remote));
    return true;
}
#endif

void UUnLuaEditorFunctionLibrary::FetchNewVersion()
{
    Async(EAsyncExecution::ThreadPool, []
    {
        const auto RemoteAddr = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
        bool bIsValid;
        RemoteAddr->SetIp(TEXT("101.226.141.148"), bIsValid);
        RemoteAddr->SetPort(8080);

        const auto Client = FUdpSocketBuilder(TEXT("Client")).Build();
        if (!Client->Connect(RemoteAddr.Get()))
        {
            UE_LOG(LogUnLua, Verbose, TEXT("Unable to fetch latest version, could not connect to server."));
            return;
        }

        PRAGMA_DISABLE_DEPRECATION_WARNINGS
        const FString Msg = FString::Printf(TEXT("cmd=3&tag=glcoud.unlua.update&version=%s&engine=%s&user_name=%s"),
                                            *GetCurrentVersion(),
                                            *FEngineVersion::Current().ToString(),
                                            *FPlatformMisc::GetHashedMacAddressString()
        );
        PRAGMA_ENABLE_DEPRECATION_WARNINGS
        const FTCHARToUTF8 Converted(*Msg);
        int32 Sent;
        if (!Client->Send((uint8*)Converted.Get(), Converted.Length(), Sent))
        {
            UE_LOG(LogUnLua, Warning, TEXT("Unable to fetch latest version, data sending error."));
            Client->Close();
            return;
        }

        // One extra byte distinguishes a full valid reply from a truncated datagram.
        uint8 Bytes[MaxVersionBytes + 1];
        bool bReceived = false;
        int32 Read = 0;
        for (int Tried = 0; Tried < 10; ++Tried)
        {
            FPlatformProcess::Sleep(0.5f);
            bReceived = Client->Recv(Bytes, sizeof(Bytes), Read);
            if (bReceived)
                break;
        }

        Client->Close();
        if (!bReceived || Read <= 0)
        {
            UE_LOG(LogUnLua, Warning, TEXT("Unable to fetch latest version, data receiving timeout."));
            return;
        }

        FString Received;
        if (!IsNewerVersion(GetCurrentVersion(), Bytes, Read, Received))
            return;

        UE_LOG(LogUnLua, Log, TEXT("New version available: %s."), *Received);
    });
}

FString UUnLuaEditorFunctionLibrary::GetCurrentVersion()
{
    auto& PluginManager = IPluginManager::Get();
    auto Plugins = PluginManager.GetDiscoveredPlugins();
    for (const auto& Plugin : Plugins)
    {
        if (Plugin->GetName() == "UnLua")
        {
            const auto Descriptor = Plugin->GetDescriptor();
            return Descriptor.VersionName;
        }
    }
    return "";
}

void UUnLuaEditorFunctionLibrary::OnLuaFilesModified(const TArray<FFileChangeData>& FileChanges)
{
    const auto& Settings = *GetDefault<UUnLuaEditorSettings>();
    if (Settings.HotReloadMode != EHotReloadMode::Auto)
        return;
    UUnLuaFunctionLibrary::HotReload();
}

FDelegateHandle UUnLuaEditorFunctionLibrary::DirectoryWatcherHandle;
