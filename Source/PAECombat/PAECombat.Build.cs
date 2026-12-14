using UnrealBuildTool;

public class PAECombat : ModuleRules
{
    public PAECombat(ReadOnlyTargetRules Target) : base(Target)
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
            "PhysicsCore",
            "Niagara",
            "PAECore",
            "PAEInventory"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
        });
    }
}
