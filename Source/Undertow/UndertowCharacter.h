#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "UndertowCharacter.generated.h"

class UCameraComponent;
class USpotLightComponent;

UENUM(BlueprintType)
enum class EFlashlightState : uint8
{
	Off,
	On,
	Dim,   // lit, battery below the low threshold
	Dead   // battery empty; toggle is rejected
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFlashlightStateChanged, EFlashlightState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFocusChanged, AActor*, NewFocus);

UCLASS()
class UNDERTOW_API AUndertowCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AUndertowCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// ---- Read-only state for the HUD ----
	UFUNCTION(BlueprintPure, Category = "Flashlight")
	float GetBatteryPercent() const { return BatteryCapacitySeconds > 0.f ? BatteryRemainingSeconds / BatteryCapacitySeconds : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	float GetBatteryRemainingSeconds() const { return BatteryRemainingSeconds; }

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	EFlashlightState GetFlashlightState() const { return FlashlightState; }

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsFlashlightLit() const { return FlashlightState == EFlashlightState::On || FlashlightState == EFlashlightState::Dim; }

	UPROPERTY(BlueprintAssignable, Category = "Flashlight")
	FOnFlashlightStateChanged OnFlashlightStateChanged;

	// ---- Read-only interaction focus for the HUD ----
	// Currently focused interactable actor, or null.
	UFUNCTION(BlueprintPure, Category = "Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	// Prompt text of the focused actor; empty when nothing is focused.
	UFUNCTION(BlueprintPure, Category = "Interaction")
	FText GetFocusPrompt() const;

	// ---- Hiding (wardrobe) ----
	UFUNCTION(BlueprintPure, Category = "Hiding")
	bool IsHiding() const { return bHiding; }

	// True while hiding and holding breath with meter left.
	UFUNCTION(BlueprintPure, Category = "Hiding")
	bool IsHoldingBreath() const { return bHiding && bBreathKey && Breath > 0.f; }

	UCameraComponent* GetCareCamera() const { return Camera.Get(); }
	bool IsCareHoldingBreath() const { return bCareHome && bBreathKey && Breath > 0.f && !bCareBreathSpent; }
	bool IsCareHurrying() const { return bCareHome && bHurrying && !IsCareHoldingBreath() && CareLimp < 0.35f; }
	void SetCareCameraOffset(float Offset) { CareCameraOffset = Offset; }
	void SetCarePace(float Pace);
	void SetCareLimp(float L) { CareLimp = L; }
	float GetCareLimp() const { return CareLimp; }

	void ResetForNight();
	bool TryRechargeFlashlight(float ExtraSeconds);

	UFUNCTION(BlueprintPure, Category = "Hiding")
	float GetBreathPercent() const { return Breath; }

	// Enter: move into Inside and lock movement. Exit: move to Exit and unlock.
	void SetHiding(bool bInHiding, const FTransform& Where);

	// Fires whenever focus changes (NewFocus is null when focus is lost).
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnFocusChanged OnFocusChanged;

	// PIE console (~): "UndertowBattery 10" sets a 10 s test battery (refilled).
	// "UndertowBattery 0" restores the production default.
	UFUNCTION(Exec)
	void UndertowBattery(float CapacitySeconds);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpotLightComponent> Flashlight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UUndertowViewHand> ViewHand;

	UPROPERTY(VisibleAnywhere, Category = "Flashlight")
	TObjectPtr<class UPointLightComponent> Lantern;
	float LanternFlicker = 0.f;
	float HeadBobPhase = 0.f;
	float HeadBobBlend = 0.f;

	// Seconds of lit time on a full battery (production default).
	UPROPERTY(EditAnywhere, Category = "Flashlight", meta = (ClampMin = "1"))
	float BatteryCapacitySeconds = 360.f;

	// Below this charge fraction the light dims.
	UPROPERTY(EditAnywhere, Category = "Flashlight", meta = (ClampMin = "0", ClampMax = "1"))
	float LowBatteryFraction = 0.15f;

	UPROPERTY(EditAnywhere, Category = "Flashlight")
	float FullIntensity = 1800.f;

	UPROPERTY(EditAnywhere, Category = "Flashlight", meta = (ClampMin = "0", ClampMax = "1"))
	float DimIntensityScale = 0.45f;

	UPROPERTY(EditAnywhere, Category = "Input")
	float LookSensitivity = 1.f;

	// Max reach of the E interaction trace, from the camera (cm).
	UPROPERTY(EditAnywhere, Category = "Interaction", meta = (ClampMin = "10"))
	float InteractDistance = 225.f;

private:
	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void ToggleFlashlight();
	void Blink();
	void SetFlashlightState(EFlashlightState NewState);

	// Interaction
	void OnInteractPressed();
	void OnPausePressed();
	void OnReadObjectivePressed();
	AActor* TraceForInteractable() const;
	void UpdateFocus();
	void SetFocus(AActor* NewFocus);
	TWeakObjectPtr<AActor> FocusedActor;

	// QA-only scripted run, active only with the -UndertowQA command-line flag.
	void TickQA(float DeltaSeconds);
	void QAShot(const TCHAR* Name);
	bool bQARun = false;
	// QA-only interaction run (-UndertowQAInteract).
	void TickQAInteract(float DeltaSeconds);
	void QAFace(float Yaw);
	bool bQAInteract = false;
	// QA-only walking route through the staging map (-UndertowQARoute).
	void TickQARoute(float DeltaSeconds);
	void QAProbe(const TCHAR* Label) const;
	bool bQARoute = false;
	bool bQAWorld = false;
	int32 QARIndex = 0;
	int32 QARPhase = 0;
	float QARTime = 0.f;
	float QARSegTime = 0.f;
	int32 QAIStep = 0;
	float QAITime = 0.f;
	int32 QAStep = 0;
	float QATime = 0.f;
	float QAChargeAtOff = 0.f;

	void StartHurry() { bHurrying = bCareHome; }
	void StopHurry() { bHurrying = false; }
	bool CareMovementLocked() const;
	float StepDistance = 0.f;
	float CareCameraOffset = 0.f;
	float CareLimp = 0.f;
	bool bCareHome = false;
	bool bHurrying = false;
	bool bCareBreathSpent = false;
	bool bHiding = false;
	bool bBreathKey = false;
	float Breath = 1.f;
public:
	void BreathPressed() { bBreathKey = true; }
	void BreathReleased() { bBreathKey = false; bCareBreathSpent = false; }
private:
	float DefaultCapacitySeconds = 90.f;
	float BatteryRemainingSeconds = 90.f;
	EFlashlightState FlashlightState = EFlashlightState::Off;
};
