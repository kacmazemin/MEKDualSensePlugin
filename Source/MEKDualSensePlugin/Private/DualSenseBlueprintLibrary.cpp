#include "DualSenseBlueprintLibrary.h"
#include "DualSensePlugin.h"

FDualSenseInputDevice* UDualSenseBlueprintLibrary::GetDevice()
{
	if (FDualSensePluginModule* Module = FModuleManager::GetModulePtr<FDualSensePluginModule>("MEKDualSensePlugin"))
	{
		return Module->GetInputDevice();
	}
	return nullptr;
}

bool UDualSenseBlueprintLibrary::IsDualSenseConnected()
{
	FDualSenseInputDevice* Device = GetDevice();
	return Device != nullptr && Device->IsGamepadAttached();
}

void UDualSenseBlueprintLibrary::SetAdaptiveTrigger(bool bLeftTrigger, const FDualSenseTriggerEffect& Effect)
{
	if (FDualSenseInputDevice* Device = GetDevice())
	{
		Device->SetAdaptiveTrigger(bLeftTrigger, Effect);
	}
}

void UDualSenseBlueprintLibrary::ClearAdaptiveTrigger(bool bLeftTrigger)
{
	FDualSenseTriggerEffect NoEffect;
	NoEffect.Mode = EDualSenseTriggerMode::NoResistance;
	SetAdaptiveTrigger(bLeftTrigger, NoEffect);
}

void UDualSenseBlueprintLibrary::SetLightBarColor(FLinearColor Color)
{
	if (FDualSenseInputDevice* Device = GetDevice())
	{
		Device->SetLightBarColor(Color);
	}
}

void UDualSenseBlueprintLibrary::DisableLightBar()
{
	SetLightBarColor(FLinearColor::Black);
}

void UDualSenseBlueprintLibrary::SetHapticFeedback(float LeftIntensity, float RightIntensity)
{
	if (FDualSenseInputDevice* Device = GetDevice())
	{
		Device->SetHapticFeedback(LeftIntensity, RightIntensity);
	}
}

void UDualSenseBlueprintLibrary::SetPlayerLEDs(int32 PlayerIndex)
{
	if (FDualSenseInputDevice* Device = GetDevice())
	{
		Device->SetPlayerLEDs(PlayerIndex);
	}
}

void UDualSenseBlueprintLibrary::ResetDualSenseOutput()
{
	if (FDualSenseInputDevice* Device = GetDevice())
	{
		Device->ResetOutputState();
	}
}