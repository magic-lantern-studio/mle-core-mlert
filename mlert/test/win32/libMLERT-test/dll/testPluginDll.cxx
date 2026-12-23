// The program and the plugin DLL use the one class registry of mlert.dll.

#include <windows.h>

#include <gtest/gtest.h>

#include "mle/MleActor.h"
#include "mle/MleActorClass.h"

TEST(RehearsalDllTest, TheProgramFindsAClassThatAPluginRegisters)
{
    ASSERT_TRUE(MleActorClass::find("PluginActor") == NULL);

    // The plugin is not unloaded: the registry points into it.
    HMODULE plugin = LoadLibraryA(MLERT_PLUGIN_DLL);
    ASSERT_TRUE(plugin != NULL) << "error " << GetLastError();
    auto registerClass = reinterpret_cast<MleActorClass *(*)()>(
        GetProcAddress(plugin, "registerPluginClass"));
    ASSERT_TRUE(registerClass != NULL);

    MleActorClass *registered = registerClass();

    EXPECT_EQ(registered, MleActorClass::find("PluginActor"));
}
