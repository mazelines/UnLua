#pragma once

// Lua's private string type shares its name with Unreal's TString template.
#define TString UnLuaInternalString
#if !LUA_COMPILE_AS_CPP
extern "C" {
#endif
#include "lfunc.h"
#include "lstate.h"
#include "lobject.h"
#if !LUA_COMPILE_AS_CPP
}
#endif
#undef TString
