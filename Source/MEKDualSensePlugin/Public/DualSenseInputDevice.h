#pragma once

#include "CoreMinimal.h"
#include "IInputDevice.h"
#include "GenericPlatform/GenericApplicationMessageHandler.h"

#include "DualSenseInputDevice.generated.h"

UENUM(BlueprintType)
enum class EDualSenseTriggerMode : uint8
{
	NoResistance     UMETA(DisplayName = "No Resistance"),
	Continuous       UMETA(DisplayName = "Continuous Resistance"),
	Section          UMETA(DisplayName = "Section Resistance"),
	Vibration        UMETA(DisplayName = "Vibration"),
};

USTRUCT(BlueprintType)
struct MEKDUALSENSEPLUGIN_API FDualSenseTriggerEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DualSense|Trigger")
	EDualSenseTriggerMode Mode = EDualSenseTriggerMode::NoResistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DualSense|Trigger", meta = (ClampMin = 0, ClampMax = 9))
	int32 StartPosition = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DualSense|Trigger", meta = (ClampMin = 0, ClampMax = 9))
	int32 EndPosition = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DualSense|Trigger", meta = (ClampMin = 0, ClampMax = 8))
	int32 Strength = 4;
};

struct MEKDUALSENSEPLUGIN_API FDualSenseKeys
{
	static const FKey DualSense_TouchpadButton;
	static const FKey DualSense_MicButton;
	static const FKey DualSense_TouchpadX;
	static const FKey DualSense_TouchpadY;
	static const FKey DualSense_GyroX;
	static const FKey DualSense_GyroY;
	static const FKey DualSense_GyroZ;
};

class MEKDUALSENSEPLUGIN_API FDualSenseInputDevice : public IInputDevice
{
public:
	FDualSenseInputDevice(const TSharedRef<FGenericApplicationMessageHandler>& InMessageHandler);
	virtual ~FDualSenseInputDevice();

	// IInputDevice
	virtual void Tick(float DeltaTime) override;
	virtual void SendControllerEvents() override;
	virtual void SetMessageHandler(const TSharedRef<FGenericApplicationMessageHandler>& InMessageHandler) override;
	virtual bool Exec(UWorld* InWorld, const TCHAR* Cmd, FOutputDevice& Ar) override;
	virtual void SetChannelValue(int32 ControllerId, FForceFeedbackChannelType ChannelType, float Value) override;
	virtual void SetChannelValues(int32 ControllerId, const FForceFeedbackValues& Values) override;
	virtual bool IsGamepadAttached() const override;

	// DualSense output API
	void SetAdaptiveTrigger(bool bLeftTrigger, const FDualSenseTriggerEffect& Effect);
	void SetLightBarColor(FLinearColor Color);
	void SetHapticFeedback(float LeftIntensity, float RightIntensity);
	void SetPlayerLEDs(int32 PlayerIndex);
	void ResetOutputState();

private:
	void TryConnect();
	void Disconnect();
	void ProcessInputState();
	/** Presses, releases and repeats, as XInput sends them. */
	void SendButton(bool bDown, const FName& KeyName, FPlatformUserId User, FInputDeviceId Device);
	void FlushOutputState();

	TSharedRef<FGenericApplicationMessageHandler> MessageHandler;
	FThreadSafeBool bConnected;
	FThreadSafeBool bConnecting;
	int32 RetryCounter = 120;

	/** The buttons held now, each with the time of its next repeat. */
	TMap<FName, double> HeldButtons;

	/** How long polling takes, logged once: DS5W reads and writes on the calling thread. */
	double PollSeconds = 0.0;
	int32 PollCount = 0;
	static const int32 ControllerIndex = 0;

	// DS5W platform types are hidden here to keep Windows headers out of this file
	struct FPlatformData;
	TUniquePtr<FPlatformData> PlatformData;
};