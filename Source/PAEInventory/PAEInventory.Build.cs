using UnrealBuildTool;

public class PAEInventory : ModuleRules
{
    public PAEInventory(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "GameplayTags",
            "NetCore",
            "PAECore"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
        });
    }
}
