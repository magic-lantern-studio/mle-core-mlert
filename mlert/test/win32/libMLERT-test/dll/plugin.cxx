// A plugin DLL that registers an actor class through mlert.dll.

#include "mle/MleActor.h"
#include "mle/MleActorClass.h"

static MleActor *createActor()
{
    return nullptr;
}

extern "C" __declspec(dllexport) MleActorClass *registerPluginClass()
{
    // The registry keeps the class: it lives as long as the program.
    return new MleActorClass("PluginActor", createActor, "MleActor");
}
