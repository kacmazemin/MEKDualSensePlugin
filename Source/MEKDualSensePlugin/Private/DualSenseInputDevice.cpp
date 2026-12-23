#include "DualSenseInputDevice.h"
#include "DualSensePlugin.h"
#include "InputCoreTypes.h"
#include "GenericPlatform/GenericApplicationMessageHandler.h"
#include "Async/Async.h"

#if WITH_DUALSENSE
#include "Windows/AllowWindowsPlatformTypes.h"
#include "Windows/PreWindowsApi.h"
#include "ds5w.h"
#include "Windows/PostWindowsApi.h"
#include "Windows/HideWindowsPlatformTypes.h"
#endif

// ─── Platform data ────────────────────────────────────────────────────────────

struct FDualSenseInputDevice::FPlatformData
{
#if WITH_DUALSENSE
	DS5W::DeviceContext  DeviceContext;
	DS5W::DS5OutputState Output;
	DS5W::DS5OutputState SentOutput;
	bool bOutputSent = false;
#endif
};

// ─── Custom key definitions ───────────────────────────────────────────────────

const FKey FDualSenseKeys::DualSense_TouchpadButton(TEXT("DualSense_TouchpadButton"));
const FKey FDualSenseKeys::DualSense_MicButton(TEXT("DualSense_MicButton"));
const FKey FDualSenseKeys::DualSense_TouchpadX(TEXT("DualSense_TouchpadX"));
const FKey FDualSenseKeys::DualSense_TouchpadY(TEXT("DualSense_TouchpadY"));
const FKey FDualSenseKeys::DualSense_GyroX(TEXT("DualSense_GyroX"));
const FKey FDualSenseKeys::DualSense_GyroY(TEXT("DualSense_GyroY"));
const FKey FDualSenseKeys::DualSense_GyroZ(TEXT("DualSense_GyroZ"));

// ─── Constructor / Destructor ─────────────────────────────────────────────────

FDualSenseInputDevice::FDualSenseInputDevice(
	const TSharedRef<FGenericApplicationMessageHandler>& InMessageHandler)
	: MessageHandler(InMessageHandler)
	, PlatformData(MakeUnique<FPlatformData>())
{
	EKeys::AddKey(FKeyDetails(FDualSenseKeys::DualSense_TouchpadButton,
		NSLOCTEXT("MEKDualSensePlugin", "DualSense_TouchpadButton", "DualSense Touchpad Button"),
		FKeyDetails::GamepadKey | FKeyDetails::NotBlueprintBindableKey));

	EKeys::AddKey(FKeyDetails(FDualSenseKeys::DualSense_MicButton,
		NSLOCTEXT("MEKDualSensePlugin", "DualSense_MicButton", "DualSense Mic Button"),
		FKeyDetails::GamepadKey | FKeyDetails::NotBlueprintBindableKey));

	EKeys::AddKey(FKeyDetails(FDualSenseKeys::DualSense_TouchpadX,
		NSLOCTEXT("MEKDualSensePlugin", "DualSense_TouchpadX", "DualSense Touchpad X"),
		FKeyDetails::GamepadKey | FKeyDetails::Axis1D));

	EKeys::AddKey(FKeyDetails(FDualSenseKeys::DualSense_TouchpadY,
		NSLOCTEXT("MEKDualSensePlugin", "DualSense_TouchpadY", "DualSense Touchpad Y"),
		FKeyDetails::GamepadKey | FKeyDetails::Axis1D));

	EKeys::AddKey(FKeyDetails(FDualSenseKeys::DualSense_GyroX,
		NSLOCTEXT("MEKDualSensePlugin", "DualSense_GyroX", "DualSense Gyro X"),
		FKeyDetails::GamepadKey | FKeyDetails::Axis1D));

	EKeys::AddKey(FKeyDetails(FDualSenseKeys::DualSense_GyroY,
		NSLOCTEXT("MEKDualSensePlugin", "DualSense_GyroY", "DualSense Gyro Y"),
		FKeyDetails::GamepadKey | FKeyDetails::Axis1D));

	EKeys::AddKey(FKeyDetails(FDualSenseKeys::DualSense_GyroZ,
		NSLOCTEXT("MEKDualSensePlugin", "DualSense_GyroZ", "DualSense Gyro Z"),
		FKeyDetails::GamepadKey | FKeyDetails::Axis1D));

#if WITH_DUALSENSE
	FMemory::Memzero(&PlatformData->SentOutput, sizeof(PlatformData->SentOutput));
	FMemory::Memzero(&PlatformData->Output,    sizeof(PlatformData->Output));
	// TryConnect is NOT called here — DS5W::enumDevices blocks the main thread during startup.
	// RetryCounter starts at threshold so the first Tick() triggers it after the engine is up.
#endif
}

FDualSenseInputDevice::~FDualSenseInputDevice()
{
	Disconnect();
}

// ─── IInputDevice ─────────────────────────────────────────────────────────────

void FDualSenseInputDevice::Tick(float DeltaTime)
{
#if WITH_DUALSENSE
	if (!bConnected)
	{
		if (++RetryCounter >= 120)
		{
			RetryCounter = 0;
			TryConnect();
		}
	}
#endif
}

void FDualSenseInputDevice::SendControllerEvents()
{
#if WITH_DUALSENSE
	if (!bConnected) return;
	const double Start = FPlatformTime::Seconds();
	ProcessInputState();
	if (bConnected)
	{
		FlushOutputState();
	}
	if (PollCount < 600)
	{
		PollSeconds += FPlatformTime::Seconds() - Start;
		if (++PollCount == 600)
		{
			UE_LOG(LogTemp, Log, TEXT("MEKDualSensePlugin: a poll takes %.2f ms of the game thread."), PollSeconds / PollCount * 1000.0);
		}
	}
#endif
}

void FDualSenseInputDevice::SetMessageHandler(
	const TSharedRef<FGenericApplicationMessageHandler>& InMessageHandler)
{
	MessageHandler = InMessageHandler;
}

bool FDualSenseInputDevice::Exec(UWorld* InWorld, const TCHAR* Cmd, FOutputDevice& Ar)
{
	return false;
}

void FDualSenseInputDevice::SetChannelValue(int32 InControllerId, FForceFeedbackChannelType ChannelType, float Value)
{
#if WITH_DUALSENSE
	if (!bConnected) return;
	switch (ChannelType)
	{
	case FForceFeedbackChannelType::LEFT_LARGE:
	case FForceFeedbackChannelType::LEFT_SMALL:
		PlatformData->Output.leftRumble  = static_cast<uint8>(FMath::Clamp(Value, 0.f, 1.f) * 255.f);
		break;
	case FForceFeedbackChannelType::RIGHT_LARGE:
	case FForceFeedbackChannelType::RIGHT_SMALL:
		PlatformData->Output.rightRumble = static_cast<uint8>(FMath::Clamp(Value, 0.f, 1.f) * 255.f);
		break;
	}
#endif
}

void FDualSenseInputDevice::SetChannelValues(int32 InControllerId, const FForceFeedbackValues& Values)
{
#if WITH_DUALSENSE
	if (!bConnected) return;
	PlatformData->Output.leftRumble  = static_cast<uint8>(FMath::Clamp(FMath::Max(Values.LeftLarge,  Values.LeftSmall),  0.f, 1.f) * 255.f);
	PlatformData->Output.rightRumble = static_cast<uint8>(FMath::Clamp(FMath::Max(Values.RightLarge, Values.RightSmall), 0.f, 1.f) * 255.f);
#endif
}

bool FDualSenseInputDevice::IsGamepadAttached() const
{
	return bConnected;
}

// ─── DualSense output API ─────────────────────────────────────────────────────

void FDualSenseInputDevice::SetAdaptiveTrigger(bool bLeftTrigger, const FDualSenseTriggerEffect& Effect)
{
#if WITH_DUALSENSE
	DS5W::TriggerEffect& Target = bLeftTrigger
		? PlatformData->Output.leftTriggerEffect
		: PlatformData->Output.rightTriggerEffect;
	FMemory::Memzero(&Target, sizeof(Target));

	switch (Effect.Mode)
	{
	case EDualSenseTriggerMode::NoResistance:
		Target.effectType = DS5W::TriggerEffectType::NoResitance;
		break;
	case EDualSenseTriggerMode::Continuous:
		Target.effectType               = DS5W::TriggerEffectType::ContinuousResitance;
		Target.Continuous.startPosition = static_cast<uint8>(Effect.StartPosition);
		Target.Continuous.force         = static_cast<uint8>(Effect.Strength);
		break;
	case EDualSenseTriggerMode::Section:
		Target.effectType             = DS5W::TriggerEffectType::SectionResitance;
		Target.Section.startPosition  = static_cast<uint8>(Effect.StartPosition);
		Target.Section.endPosition    = static_cast<uint8>(Effect.EndPosition);
		break;
	case EDualSenseTriggerMode::Vibration:
		// EffectEx: begin/middle/endForce map to Strength; frequency controls vibration speed
		Target.effectType                = DS5W::TriggerEffectType::EffectEx;
		Target.EffectEx.startPosition    = static_cast<uint8>(Effect.StartPosition);
		Target.EffectEx.keepEffect       = true;
		Target.EffectEx.beginForce       = static_cast<uint8>(Effect.Strength);
		Target.EffectEx.middleForce      = static_cast<uint8>(Effect.Strength);
		Target.EffectEx.endForce         = static_cast<uint8>(Effect.Strength);
		Target.EffectEx.frequency        = 10;
		break;
	}
#endif
}

void FDualSenseInputDevice::SetLightBarColor(FLinearColor Color)
{
#if WITH_DUALSENSE
	PlatformData->Output.lightbar.r  = static_cast<uint8>(FMath::Clamp(Color.R, 0.f, 1.f) * 255.f);
	PlatformData->Output.lightbar.g  = static_cast<uint8>(FMath::Clamp(Color.G, 0.f, 1.f) * 255.f);
	PlatformData->Output.lightbar.b  = static_cast<uint8>(FMath::Clamp(Color.B, 0.f, 1.f) * 255.f);
	PlatformData->Output.disableLeds = false;
#endif
}

void FDualSenseInputDevice::SetHapticFeedback(float LeftIntensity, float RightIntensity)
{
#if WITH_DUALSENSE
	PlatformData->Output.leftRumble  = static_cast<uint8>(FMath::Clamp(LeftIntensity,  0.f, 1.f) * 255.f);
	PlatformData->Output.rightRumble = static_cast<uint8>(FMath::Clamp(RightIntensity, 0.f, 1.f) * 255.f);
#endif
}

void FDualSenseInputDevice::SetPlayerLEDs(int32 PlayerIndex)
{
#if WITH_DUALSENSE
	// PS5 player indicator convention using the five LEDs
	switch (PlayerIndex)
	{
	case 1:
		PlatformData->Output.playerLeds.bitmask = DS5W_OSTATE_PLAYER_LED_MIDDLE;
		break;
	case 2:
		PlatformData->Output.playerLeds.bitmask = DS5W_OSTATE_PLAYER_LED_MIDDLE_LEFT
		                                         | DS5W_OSTATE_PLAYER_LED_MIDDLE_RIGHT;
		break;
	case 3:
		PlatformData->Output.playerLeds.bitmask = DS5W_OSTATE_PLAYER_LED_LEFT
		                                         | DS5W_OSTATE_PLAYER_LED_MIDDLE
		                                         | DS5W_OSTATE_PLAYER_LED_RIGHT;
		break;
	case 4:
		PlatformData->Output.playerLeds.bitmask = DS5W_OSTATE_PLAYER_LED_LEFT
		                                         | DS5W_OSTATE_PLAYER_LED_MIDDLE_LEFT
		                                         | DS5W_OSTATE_PLAYER_LED_MIDDLE
		                                         | DS5W_OSTATE_PLAYER_LED_MIDDLE_RIGHT
		                                         | DS5W_OSTATE_PLAYER_LED_RIGHT;
		break;
	default:
		PlatformData->Output.playerLeds.bitmask = 0;
		break;
	}
#endif
}

void FDualSenseInputDevice::ResetOutputState()
{
#if WITH_DUALSENSE
	FMemory::Memzero(&PlatformData->Output, sizeof(PlatformData->Output));
#endif
}

// ─── Private helpers ──────────────────────────────────────────────────────────

void FDualSenseInputDevice::TryConnect()
{
#if WITH_DUALSENSE
	// If the DLL failed to load at startup, don't even try — DS5W calls would crash.
	if (!FDualSensePluginModule::Get().IsDllLoaded()) return;

	// Guard against overlapping connection attempts
	if (bConnecting) return;
	bConnecting = true;

	// DS5W::enumDevices blocks the calling thread (synchronous HID scan).
	// Run it on a background thread so the game thread is never stalled.
	AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [this]()
	{
		DS5W::DeviceEnumInfo Infos[4];
		unsigned int Count = 0;

		DS5W_ReturnValue Result = DS5W::enumDevices(Infos, 4, &Count);
		if (DS5W_FAILED(Result) || Count == 0)
		{
			bConnecting = false;
			return;
		}

		Result = DS5W::initDeviceContext(&Infos[0], &PlatformData->DeviceContext);
		if (DS5W_FAILED(Result))
		{
			UE_LOG(LogTemp, Warning, TEXT("MEKDualSensePlugin: Failed to init device context (code %d)"), (int32)Result);
			bConnecting = false;
			return;
		}

		bConnected = true;
		bConnecting = false;
		UE_LOG(LogTemp, Log, TEXT("MEKDualSensePlugin: DualSense connected."));
	});
#endif
}

void FDualSenseInputDevice::Disconnect()
{
#if WITH_DUALSENSE
	if (bConnected)
	{
		PlatformData->bOutputSent = false;
		bConnected = false; // clear first so Tick/SendControllerEvents stop using the context
		DS5W::freeDeviceContext(&PlatformData->DeviceContext);
		UE_LOG(LogTemp, Log, TEXT("MEKDualSensePlugin: DualSense disconnected."));
	}
#endif
}

void FDualSenseInputDevice::ProcessInputState()
{
#if WITH_DUALSENSE
	DS5W::DS5InputState Input;
	FMemory::Memzero(&Input, sizeof(Input));
	if (DS5W_FAILED(DS5W::getDeviceInputState(&PlatformData->DeviceContext, &Input)))
	{
		// Go on with an empty state, so nothing stays held after the cable is pulled.
		FMemory::Memzero(&Input, sizeof(Input));
		Disconnect();
	}

	// Resolve UE5 5.1+ platform user and device IDs
	FPlatformUserId PlatformUserId;
	FInputDeviceId  DeviceId;
	IPlatformInputDeviceMapper::Get().RemapControllerIdToPlatformUserAndDevice(
		ControllerIndex, PlatformUserId, DeviceId);

	// ── Analog sticks (with dead zone to suppress hardware resting noise) ────────
	// Raw range: int8 (-127..127). Dead zone applied before rescaling so output
	// is exactly 0 within the zone and spans the full 0..1 range outside it.
	constexpr float StickDeadZone = 0.1f;
	auto NormalizeStick = [](int8 Val, float DeadZone) -> float
	{
		const float Raw = FMath::Clamp(static_cast<float>(Val) / 127.f, -1.f, 1.f);
		if (FMath::Abs(Raw) < DeadZone) return 0.f;
		return FMath::Sign(Raw) * (FMath::Abs(Raw) - DeadZone) / (1.f - DeadZone);
	};

	MessageHandler->OnControllerAnalog(FGamepadKeyNames::LeftAnalogX,  PlatformUserId, DeviceId, NormalizeStick(Input.leftStick.x,  StickDeadZone));
	MessageHandler->OnControllerAnalog(FGamepadKeyNames::LeftAnalogY,  PlatformUserId, DeviceId, NormalizeStick(Input.leftStick.y,  StickDeadZone));
	MessageHandler->OnControllerAnalog(FGamepadKeyNames::RightAnalogX, PlatformUserId, DeviceId, NormalizeStick(Input.rightStick.x, StickDeadZone));
	MessageHandler->OnControllerAnalog(FGamepadKeyNames::RightAnalogY, PlatformUserId, DeviceId, NormalizeStick(Input.rightStick.y, StickDeadZone));

	// ── Triggers (with dead zone to suppress resting byte noise ~1-4/255) ────────
	constexpr float TriggerDeadZone = 0.02f;
	auto NormalizeTrigger = [](uint8 Val, float DeadZone) -> float
	{
		const float Raw = static_cast<float>(Val) / 255.f;
		if (Raw < DeadZone) return 0.f;
		return (Raw - DeadZone) / (1.f - DeadZone);
	};

	MessageHandler->OnControllerAnalog(FGamepadKeyNames::LeftTriggerAnalog,  PlatformUserId, DeviceId, NormalizeTrigger(Input.leftTrigger,  TriggerDeadZone));
	MessageHandler->OnControllerAnalog(FGamepadKeyNames::RightTriggerAnalog, PlatformUserId, DeviceId, NormalizeTrigger(Input.rightTrigger, TriggerDeadZone));

	// ── Gyroscope ─────────────────────────────────────────────────────────────
	constexpr float GyroScale = 1.f / 32767.f;
	MessageHandler->OnControllerAnalog(FDualSenseKeys::DualSense_GyroX.GetFName(), PlatformUserId, DeviceId, Input.gyroscope.x * GyroScale);
	MessageHandler->OnControllerAnalog(FDualSenseKeys::DualSense_GyroY.GetFName(), PlatformUserId, DeviceId, Input.gyroscope.y * GyroScale);
	MessageHandler->OnControllerAnalog(FDualSenseKeys::DualSense_GyroZ.GetFName(), PlatformUserId, DeviceId, Input.gyroscope.z * GyroScale);

	// ── Touchpad (x: 0-2000, y: 0-2048, 0 when idle) ─────────────────────────
	MessageHandler->OnControllerAnalog(FDualSenseKeys::DualSense_TouchpadX.GetFName(), PlatformUserId, DeviceId,
		static_cast<float>(Input.touchPoint1.x) / 2000.f);
	MessageHandler->OnControllerAnalog(FDualSenseKeys::DualSense_TouchpadY.GetFName(), PlatformUserId, DeviceId,
		static_cast<float>(Input.touchPoint1.y) / 2048.f);

	// ── Button helper ─────────────────────────────────────────────────────────
	auto Send = [&](bool bDown, const FName& KeyName)
	{
		SendButton(bDown, KeyName, PlatformUserId, DeviceId);
	};

	// ── Sticks as buttons (Gamepad_LeftStick_Up and so on), at the threshold XInput uses ─────────────
	constexpr int32 LeftStickButton  = 7849 / 256;
	constexpr int32 RightStickButton = 8689 / 256;
	Send(Input.leftStick.y  >  LeftStickButton,  FGamepadKeyNames::LeftStickUp);
	Send(Input.leftStick.y  < -LeftStickButton,  FGamepadKeyNames::LeftStickDown);
	Send(Input.leftStick.x  < -LeftStickButton,  FGamepadKeyNames::LeftStickLeft);
	Send(Input.leftStick.x  >  LeftStickButton,  FGamepadKeyNames::LeftStickRight);
	Send(Input.rightStick.y >  RightStickButton, FGamepadKeyNames::RightStickUp);
	Send(Input.rightStick.y < -RightStickButton, FGamepadKeyNames::RightStickDown);
	Send(Input.rightStick.x < -RightStickButton, FGamepadKeyNames::RightStickLeft);
	Send(Input.rightStick.x >  RightStickButton, FGamepadKeyNames::RightStickRight);

	// ── Face buttons (upper nibble of buttonsAndDpad) ─────────────────────────
	Send(Input.buttonsAndDpad & DS5W_ISTATE_BTX_CROSS, FGamepadKeyNames::FaceButtonBottom);
	Send(Input.buttonsAndDpad & DS5W_ISTATE_BTX_CIRCLE, FGamepadKeyNames::FaceButtonRight);
	Send(Input.buttonsAndDpad & DS5W_ISTATE_BTX_SQUARE, FGamepadKeyNames::FaceButtonLeft);
	Send(Input.buttonsAndDpad & DS5W_ISTATE_BTX_TRIANGLE, FGamepadKeyNames::FaceButtonTop);

	// ── D-Pad (lower nibble of buttonsAndDpad) ────────────────────────────────
	Send(Input.buttonsAndDpad & DS5W_ISTATE_DPAD_LEFT, FGamepadKeyNames::DPadLeft);
	Send(Input.buttonsAndDpad & DS5W_ISTATE_DPAD_RIGHT, FGamepadKeyNames::DPadRight);
	Send(Input.buttonsAndDpad & DS5W_ISTATE_DPAD_UP, FGamepadKeyNames::DPadUp);
	Send(Input.buttonsAndDpad & DS5W_ISTATE_DPAD_DOWN, FGamepadKeyNames::DPadDown);

	// ── Shoulders / trigger clicks (buttonsA) ─────────────────────────────────
	Send(Input.buttonsA & DS5W_ISTATE_BTN_A_LEFT_BUMPER, FGamepadKeyNames::LeftShoulder);
	Send(Input.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_BUMPER, FGamepadKeyNames::RightShoulder);
	Send(Input.buttonsA & DS5W_ISTATE_BTN_A_LEFT_TRIGGER, FGamepadKeyNames::LeftTriggerThreshold);
	Send(Input.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_TRIGGER, FGamepadKeyNames::RightTriggerThreshold);

	// ── Stick clicks (buttonsA) ───────────────────────────────────────────────
	Send(Input.buttonsA & DS5W_ISTATE_BTN_A_LEFT_STICK, FGamepadKeyNames::LeftThumb);
	Send(Input.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_STICK, FGamepadKeyNames::RightThumb);

	// ── Options / Create / PS / Pad / Mic (buttonsA + buttonsB) ───────────────
	Send(Input.buttonsA & DS5W_ISTATE_BTN_A_MENU, FGamepadKeyNames::SpecialRight); // Options
	Send(Input.buttonsA & DS5W_ISTATE_BTN_A_SELECT, FGamepadKeyNames::SpecialLeft);  // Create
	Send(Input.buttonsB & DS5W_ISTATE_BTN_B_PAD_BUTTON, FDualSenseKeys::DualSense_TouchpadButton.GetFName());
	Send(Input.buttonsB & DS5W_ISTATE_BTN_B_MIC_BUTTON, FDualSenseKeys::DualSense_MicButton.GetFName());
#endif
}

void FDualSenseInputDevice::SendButton(bool bDown, const FName& KeyName, FPlatformUserId User, FInputDeviceId Device)
{
	// The engine's own defaults for a held pad button.
	constexpr double FirstRepeatSeconds = 0.2;
	constexpr double RepeatSeconds = 0.1;

	const double Now = FPlatformTime::Seconds();
	double* NextRepeat = HeldButtons.Find(KeyName);
	if (bDown && !NextRepeat)
	{
		HeldButtons.Add(KeyName, Now + FirstRepeatSeconds);
		MessageHandler->OnControllerButtonPressed(KeyName, User, Device, false);
	}
	else if (bDown && *NextRepeat <= Now)
	{
		*NextRepeat = Now + RepeatSeconds;
		MessageHandler->OnControllerButtonPressed(KeyName, User, Device, true);
	}
	else if (!bDown && NextRepeat)
	{
		HeldButtons.Remove(KeyName);
		MessageHandler->OnControllerButtonReleased(KeyName, User, Device, false);
	}
}

void FDualSenseInputDevice::FlushOutputState()
{
#if WITH_DUALSENSE
	// Only what changed: a write waits for the device.
	if (!PlatformData->bOutputSent || FMemory::Memcmp(&PlatformData->Output, &PlatformData->SentOutput, sizeof(PlatformData->Output)) != 0)
	{
		if (DS5W_FAILED(DS5W::setDeviceOutputState(&PlatformData->DeviceContext, &PlatformData->Output)))
		{
			Disconnect();
		}
		else
		{
			FMemory::Memcpy(&PlatformData->SentOutput, &PlatformData->Output, sizeof(PlatformData->Output));
			PlatformData->bOutputSent = true;
		}
	}
	// Clear one-shot rumble so it doesn't latch
	PlatformData->Output.leftRumble  = 0;
	PlatformData->Output.rightRumble = 0;
#endif
}
