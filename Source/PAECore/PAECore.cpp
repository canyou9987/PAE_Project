#include "PAECore.h"
#include "Tags/PAEGameplayTags.h"

void FPAECoreModule::StartupModule()
{
    FPAEGameplayTags::InitalzieNativeTags();
}

void FPAECoreModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(FPAECoreModule, PAECore)
