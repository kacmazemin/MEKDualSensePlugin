#pragma once

#include "CoreMinimal.h"
#include "IInputDeviceModule.h"

class FDualSenseInputDevice;

class MEKDUALSENSEPLUGIN_API FDualSensePluginModule : public IInputDeviceModule
{
public:
	static FDualSensePluginModule& Get();

	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	virtual TSharedPtr<IInputDevice> CreateInputDevice(
		const TSharedRef<FGenericApplicationMessageHandler>& InMessageHandler) override;

	// Returns the active input device so Blueprint library can reach it.
	FDualSenseInputDevice* GetInputDevice() const { return InputDevice.Get(); }

	bool IsDllLoaded() const { return DllHandle != nullptr; }

private:
	TSharedPtr<FDualSenseInputDevice> InputDevice;
	void* DllHandle = nullptr;
};