using UnrealBuildTool;
using System.IO;

public class MEKDualSensePlugin : ModuleRules
{
	public MEKDualSensePlugin(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"InputCore",
			"ApplicationCore",
			"InputDevice",
			"Projects",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
		});

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			string ThirdPartyPath = Path.Combine(ModuleDirectory, "../../ThirdParty/DualSenseWindows");

			PublicIncludePaths.Add(Path.Combine(ThirdPartyPath, "include"));

			string LibPath = Path.Combine(ThirdPartyPath, "lib", "Win64");
			PublicAdditionalLibraries.Add(Path.Combine(LibPath, "DS5W_x64.lib"));

			string DllPath = Path.Combine(LibPath, "DS5W_x64.dll");
			// Copy DLL to the binary output dir so the editor can find it at runtime
			RuntimeDependencies.Add("$(BinaryOutputDir)/DS5W_x64.dll", DllPath);
			PublicDelayLoadDLLs.Add("DS5W_x64.dll");

			PublicDefinitions.Add("WITH_DUALSENSE=1");
		}
		else
		{
			PublicDefinitions.Add("WITH_DUALSENSE=0");
		}
	}
}