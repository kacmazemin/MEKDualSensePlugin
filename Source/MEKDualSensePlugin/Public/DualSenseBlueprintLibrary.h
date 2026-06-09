#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DualSenseInputDevice.h"
#include "DualSenseBlueprintLibrary.generated.h"

UCLASS()
class MEKDUALSENSEPLUGIN_API UDualSenseBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// Returns true if a DualSense controller is currently connected.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "DualSense")
	static bool IsDualSenseConnected();

	// Sets adaptive trigger effect on the left or right trigger.
	// bLeftTrigger: true = L2, false = R2
	UFUNCTION(BlueprintCallable, Category = "DualSense|Triggers")
	static void SetAdaptiveTrigger(bool bLeftTrigger, const FDualSenseTriggerEffect& Effect);

	// Clears adaptive trigger effect, returning the trigger to normal.
	UFUNCTION(BlueprintCallable, Category = "DualSense|Triggers")
	static void ClearAdaptiveTrigger(bool bLeftTrigger);

	// Sets the lightbar color.
	UFUNCTION(BlueprintCallable, Category = "DualSense|Lightbar")
	static void SetLightBarColor(FLinearColor Color);

	// Turns off the lightbar.
	UFUNCTION(BlueprintCallable, Category = "DualSense|Lightbar")
	static void DisableLightBar();

	// Sets rumble motors directly (0.0–1.0 range).
	// UE5's standard Force Feedback also works; use this for direct control.
	UFUNCTION(BlueprintCallable, Category = "DualSense|Haptics")
	static void SetHapticFeedback(float LeftIntensity, float RightIntensity);

	// Sets the player indicator LEDs on the controller (0 = off, 1–4 = player slots).
	UFUNCTION(BlueprintCallable, Category = "DualSense|Lightbar")
	static void SetPlayerLEDs(int32 PlayerIndex);

	// Resets all output (triggers, haptics, lightbar) to defaults.
	UFUNCTION(BlueprintCallable, Category = "DualSense")
	static void ResetDualSenseOutput();

private:
	static FDualSenseInputDevice* GetDevice();
};