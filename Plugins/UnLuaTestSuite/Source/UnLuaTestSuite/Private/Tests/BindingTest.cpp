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

#include "Engine.h"
#include "UnLuaTestHelpers.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

static void Run(TFunction<void(lua_State*, UWorld*)> Test)
{
    // SetUp
    UnLua::Startup();
    const auto L = UnLua::GetState();

    const auto World = UWorld::CreateWorld(EWorldType::Game, false, "UnLuaTest");
    FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
    WorldContext.SetCurrentWorld(World);

    const FURL URL;
    World->InitializeActorsForPlay(URL);
    World->BeginPlay();
    World->SetBegunPlay(true);

    UnLua::PushUObject(L, World);
    lua_setglobal(L, "World");

    // Perform Test
    Test(L, World);

    // TearDown
    World->EndPlay(EEndPlayReason::Quit);
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    UnLua::Shutdown();
}

static void CheckActorBinding(FAutomationTestBase& Test, lua_State* L, UWorld* World, const char* SpawnChunk)
{
    if (!Test.TestTrue(TEXT("Spawn test actor"), UnLua::RunChunk(L, SpawnChunk)))
        return;

    lua_getglobal(L, "G_Actor");
    auto* Actor = Cast<AActor>(UnLua::GetUObject(L, -1));
    lua_pop(L, 1);
    if (!Test.TestNotNull(TEXT("Bound actor"), Actor))
        return;

    // UE 5.9 can compile the fixture Blueprint without Tick because only Lua implements it.
    if (!Actor->PrimaryActorTick.bCanEverTick)
    {
        Actor->RegisterAllActorTickFunctions(false, false);
        Actor->PrimaryActorTick.bCanEverTick = true;
        Actor->RegisterAllActorTickFunctions(true, false);
    }
    World->Tick(LEVELTICK_All, 1.0f / 60.0f);

    if (!Test.TestTrue(TEXT("Run Lua binding checks"), UnLua::RunChunk(L, "return G_Actor:RunTest()")))
        return;
    const char* Error = lua_tostring(L, -1);
    if (Test.TestNotNull(TEXT("Lua result"), Error))
        Test.TestEqual(TEXT("Binding errors"), FString(UTF8_TO_TCHAR(Error)), FString());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUnLuaTest_StaticBinding, TEXT("UnLua.API.Binding.Static 静态绑定，继承UnLuaInterface::GetModuleName指定脚本路径"),
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter);

bool FUnLuaTest_StaticBinding::RunTest(const FString& Parameters)
{
    Run([this](lua_State* L, UWorld* World)
    {
        const char* Chunk1 = R"(
                    local ActorClass = UE.UClass.Load('/UnLuaTestSuite/Tests/Binding/BP_UnLuaTestActor_StaticBinding.BP_UnLuaTestActor_StaticBinding_C')
                    G_Actor = World:SpawnActor(ActorClass)
                )";
        CheckActorBinding(*this, L, World, Chunk1);
    });

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUnLuaTest_DynamicBinding, TEXT("UnLua.API.Binding.Dynamic 动态绑定，SpawnActor时指定脚本路径"), EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter);

bool FUnLuaTest_DynamicBinding::RunTest(const FString& Parameters)
{
    Run([this](lua_State* L, UWorld* World)
    {
        const char* Chunk1 = R"(
                    local ActorClass = UE.UClass.Load('/UnLuaTestSuite/Tests/Binding/BP_UnLuaTestActor_DynamicBinding.BP_UnLuaTestActor_DynamicBinding_C')
                    local Transform = UE.FTransform()
                    G_Actor = World:SpawnActor(ActorClass, Transform, UE.ESpawnActorCollisionHandlingMethod.AlwaysSpawn, nil, nil, 'Tests.Binding.BP_UnLuaTestActor')
                )";
        CheckActorBinding(*this, L, World, Chunk1);
    });
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUnLuaTest_ConflictedBinding, TEXT("UnLua.API.Binding.Priority 绑定冲突：静态绑定优先于动态绑定"), EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter);

bool FUnLuaTest_ConflictedBinding::RunTest(const FString& Parameters)
{
    Run([this](lua_State* L, UWorld* World)
    {
        AddExpectedError(TEXT("conflicts"), EAutomationExpectedErrorFlags::Contains);

        const char* Chunk1 = R"(
                    local ActorClass = UE.UClass.Load('/UnLuaTestSuite/Tests/Binding/BP_UnLuaTestActor_StaticBinding.BP_UnLuaTestActor_StaticBinding_C')
                    local Transform = UE.FTransform()
                    G_Actor = World:SpawnActor(ActorClass, Transform, UE.ESpawnActorCollisionHandlingMethod.AlwaysSpawn, nil, nil, 'Tests.Binding.Foo')
                )";
        CheckActorBinding(*this, L, World, Chunk1);
    });
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUnLuaTest_MultipleBinding, TEXT("UnLua.API.Binding.Multiple 多重绑定：同一个Lua脚本绑定到不同类"), EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter);

bool FUnLuaTest_MultipleBinding::RunTest(const FString& Parameters)
{
    Run([this](lua_State* L, UWorld* World)
    {
        const char* Chunk1 = R"(
                    local ActorClass = UE.UClass.Load('/UnLuaTestSuite/Tests/Binding/BP_UnLuaTestActor_StaticBindingChild.BP_UnLuaTestActor_StaticBindingChild_C')
                    G_Actor = World:SpawnActor(ActorClass)
                )";
        CheckActorBinding(*this, L, World, Chunk1);
    });

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUnLuaTest_Overridden, TEXT("UnLua.API.Binding.Overridden 覆写：同一个Lua脚本绑定到不同类"), EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter);

bool FUnLuaTest_Overridden::RunTest(const FString& Parameters)
{
    Run([this](lua_State* L, UWorld* World)
    {
        const char* Chunk = R"(
                    local ActorClass = UE.UClass.Load('/UnLuaTestSuite/Tests/Binding/BP_UnLuaTestActor_StaticBindingChild.BP_UnLuaTestActor_StaticBindingChild_C')
                    G_Actor = World:SpawnActor(ActorClass)
                    return G_Actor:Greeting('ABC')
                )";
        UnLua::RunChunk(L, Chunk);

        World->Tick(LEVELTICK_All, SMALL_NUMBER);

        const auto Actual = lua_tostring(L, -1);
        TEST_EQUAL(FString(UTF8_TO_TCHAR(Actual)), TEXT("BP ABC Lua"));
    });

    return true;
}

#endif
