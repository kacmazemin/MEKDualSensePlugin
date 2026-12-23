#include "DualSensePlugin.h"
#include "DualSenseInputDevice.h"
#include "Modules/ModuleManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"

#define LOCTEXT_NAMESPACE "FDualSensePluginModule"

FDualSensePluginModule& FDualSensePluginModule::Get()
{
	return FModuleManager::LoadModuleChecked<FDualSensePluginModule>("MEKDualSensePlugin");
}

void FDualSensePluginModule::StartupModule()
{
#if WITH_DUALSENSE
	// Load DS5W explicitly before any DS5W symbol is touched.
	// This pre-empts the delay-load stub so it never has to search the DLL search path cold.
	TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("MEKDualSensePlugin"));
	if (Plugin.IsValid())
	{
		FString DllPath = FPaths::Combine(
			Plugin->GetBaseDir(),
			TEXT("ThirdParty/DualSenseWindows/lib/Win64/DS5W_x64.dll"));

		DllHandle = FPlatformProcess::GetDllHandle(*DllPath);
		if (DllHandle == nullptr)
		{
			// A packaged game has it beside the exe (RuntimeDependencies), not in the plugin.
			DllHandle = FPlatformProcess::GetDllHandle(TEXT("DS5W_x64.dll"));
		}
		if (DllHandle == nullptr)
		{
			UE_LOG(LogTemp, Error,
				TEXT("MEKDualSensePlugin: Failed to load DS5W_x64.dll from '%s'. "
				     "Make sure the file exists in ThirdParty/DualSenseWindows/lib/Win64/."),
				*DllPath);
		}
		else
		{
			UE_LOG(LogTemp, Log, TEXT("MEKDualSensePlugin: DS5W_x64.dll loaded."));
		}
	}
#endif

	IInputDeviceModule::StartupModule();
}

void FDualSensePluginModule::ShutdownModule()
{
	InputDevice.Reset();
	IInputDeviceModule::ShutdownModule();

#if WITH_DUALSENSE
	if (DllHandle != nullptr)
	{
		FPlatformProcess::FreeDllHandle(DllHandle);
		DllHandle = nullptr;
	}
#endif
}

TSharedPtr<IInputDevice> FDualSensePluginModule::CreateInputDevice(
	const TSharedRef<FGenericApplicationMessageHandler>& InMessageHandler)
{
	InputDevice = MakeShared<FDualSenseInputDevice>(InMessageHandler);
	return InputDevice;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FDualSensePluginModule, MEKDualSensePlugin)