using UnrealBuildTool;

public class PAECore : ModuleRules
{
    public PAECore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        // Public/Private 폴더 없이 기능별 폴더(DataStruct/, Interfaces/ 등)를 직접 참조하도록 루트 경로 노출
        PublicIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "GameplayTags",
            "NetCore",
            "PhysicsCore"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
        });
    }
}
