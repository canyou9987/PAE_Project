// Copyright Epic Games, Inc. All Rights Reserved.

using System;
using System.Collections.Generic;
using UnrealBuildTool;

public class PAE_ProjectEditorTarget : TargetRules
{
    public PAE_ProjectEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;

        ExtraModuleNames.AddRange(new string[]
        {
            "PAECore",
            "PAEInventory",
            "PAECombat",
            "PAE_Project"
        });
    }
}
