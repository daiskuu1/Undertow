#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UndertowAudioDirector.generated.h"

class USoundBase;
class UAudioComponent;

// Ambient pressure: rain bed, distant building sounds at UT_ markers, footsteps,
// delayed "copied" footsteps (night 2+), and heartbeat/breath driven by threat 0..1.
UCLASS(NotPlaceable)
class UNDERTOW_API AUndertowAudioDirector : public AActor
{
	GENERATED_BODY()

public:
	AUndertowAudioDirector();
	virtual void Tick(float DeltaSeconds) override;

	static AUndertowAudioDirector* Get(const UObject* WorldContext);

	// 0 = calm, 1 = the Tenant is right here. Drives heartbeat and breath volume.
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void SetThreat(float InThreat) { Threat = FMath::Clamp(InThreat, 0.f, 1.f); }

	UFUNCTION(BlueprintPure, Category = "Audio")
	float GetThreat() const { return Threat; }

	// Called by the player on each footstep.
	void PlayerStep(const FVector& Location);

	// Short local radio sting in 3B (voicemail beat).
	void PlayRadioAt(const FVector& Location);

	void SetNight(int32 InNight) { Night = InNight; }

protected:
	virtual void BeginPlay() override;

private:
	USoundBase* Load(const TCHAR* Name) const;
	bool MarkerLocation(FName Tag, FVector& Out) const;
	void PlayAt(USoundBase* Sound, const FVector& Loc, float Volume, float Pitch = 1.f) const;

	UPROPERTY() TObjectPtr<UAudioComponent> RainBed;
	UPROPERTY() TObjectPtr<UAudioComponent> HeartLoop;
	UPROPERTY() TObjectPtr<UAudioComponent> BreathLoop;
	UPROPERTY() TArray<TObjectPtr<USoundBase>> Steps;
	UPROPERTY() TObjectPtr<USoundBase> Foghorn;
	UPROPERTY() TObjectPtr<USoundBase> Pipe;
	UPROPERTY() TObjectPtr<USoundBase> Lift;
	UPROPERTY() TObjectPtr<USoundBase> RadioStatic;
	UPROPERTY() TObjectPtr<USoundBase> RadioMelody;

	float Threat = 0.f;
	float SmoothedThreat = 0.f;
	int32 Night = 1;
	int32 StepIndex = 0;
	float FoghornTimer = 12.f;
	float PipeTimer = 25.f;
	float LiftTimer = 40.f;

	// Copied footsteps: queue of (time, location) replayed with a short delay.
	TArray<TPair<float, FVector>> EchoQueue;
	float Clock = 0.f;
};
