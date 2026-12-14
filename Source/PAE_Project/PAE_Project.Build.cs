// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class PAE_Project : ModuleRules
{
    public PAE_Project(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "GameplayTags",
            "AIModule",
            "NavigationSystem",
            "UMG",
            "Slate",
            "SlateCore",
            "Niagara",
            "OnlineSubsystem",
            "OnlineSubsystemUtils",
            "PAECore",
            "PAEInventory",
            "PAECombat"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
        });
    }
}
