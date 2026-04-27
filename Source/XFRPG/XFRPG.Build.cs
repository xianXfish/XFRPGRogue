// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class XFRPG : ModuleRules
{
	public XFRPG(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        //关闭代码优化
        OptimizeCode = CodeOptimization.Never;


        PublicIncludePaths.AddRange(new string[] {
                "XFRPG",
                "XFRPG/AbilitySystem",
                "XFRPG/AbilitySystem/Abilities",
                "XFRPG/AbilitySystem/Attributes",
                "XFRPG/Character",
                "XFRPG/Component",
                "XFRPG/Combat",
                "XFRPG/DamageActor",
                "XFRPG/Feedback",
                "XFRPG/Feedback/NumberPopComponent",
                "XFRPG/GameMode",
                "XFRPG/Item",
                "XFRPG/Player",
                "XFRPG/System",
                "XFRPG/UI",
                "XFRPG/UI/Common",
                "XFRPG/UI/Core",
                "XFRPG/UI/Damage",
                "XFRPG/UI/Equipment",
                "XFRPG/UI/Inventory",
        });
        PublicDependencyModuleNames.AddRange(new string[] {  
            "Core",
            "CoreUObject",
            "Engine",
            "DeveloperSettings",
            "InputCore",
            "EnhancedInput",
            "GameplayAbilities",
            "GameplayTasks",
            "GameplayTags",
            "AIModule",
            "Slate",
            "SlateCore",
            "HTTP",
            "JsonUtilities",
            "Json",
            "ModularGameplay",
            "UMG"
        });
	}
}
