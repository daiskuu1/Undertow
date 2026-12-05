#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UndertowInteractable.h"
#include "UndertowCareHome.generated.h"

class AUndertowCharacter;
class UAudioComponent;
class UBoxComponent;
class USoundAttenuation;
class USoundBase;

UENUM()
enum class ECareClue : uint8
{
	Chart,
	Letter,
	Tape,
	Return,
	Garden,
	Ledger,
	EchoLedger,
};

UCLASS(NotPlaceable)
class AUndertowCareClue : public AActor, public IUndertowInteractable
{
	GENERATED_BODY()

public:
	AUndertowCareClue();
	void Configure(ECareClue InClue);
	virtual FText GetInteractionText_Implementation() const override;
	virtual bool CanInteract_Implementation(AUndertowCharacter* Player) const override;
	virtual void Interact_Implementation(AUndertowCharacter* Player) override;

private:
	UPROPERTY() TObjectPtr<UBoxComponent> Focus;
	ECareClue Clue = ECareClue::Chart;
};

UCLASS(NotPlaceable)
class AUndertowCareHome : public AActor
{
	GENERATED_BODY()

public:
	AUndertowCareHome();
	static AUndertowCareHome* Get(const UObject* Context);
	static void Open(const UObject* Context);
	virtual void Tick(float DeltaSeconds) override;
	void Read(ECareClue Clue);
	void CloseNote();
	void PlayerStep(const FVector& Location, bool bHurrying);
	bool IsEnding() const { return EndingAge >= 0.f; }
	bool InCredits() const { return EndingAge >= 18.f; }
	bool HasNote() const { return !NoteTitle.IsEmpty(); }
	bool AtOpening() const { return QuietAge < 2.8f; }
	float GetOpeningAge() const { return QuietAge; }
	float GetBlackout() const;
	float GetGlyphStrength() const { return GlyphStrength; }
	FText GetNoteTitle() const { return NoteTitle; }
	FText GetNoteBody() const { return NoteBody; }
	FText GetMorningLine() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
#if !UE_BUILD_SHIPPING
	void TickSmokeTest(AUndertowCharacter& Player);
	void TickWalkTest(AUndertowCharacter& Player, float DeltaSeconds);
	TArray<FVector> WalkTest;
	TMap<int32, FName> WalkTestStops;
	FName WalkTestPendingUse;
	FString WalkTestScreenshot;
	bool bWalkUsePressed = false;
	int32 WalkTestIndex = 0;
	float WalkTestSegmentAge = 0.f;
	FName WalkTestClue;
	bool bSmokeTest = false;
	float NextSmokeAction = 4.f;
	int32 SmokePhase = 0;
	FVector SmokeStart = FVector::ZeroVector;
#endif

	void DiscoverMarkers();
	void UpdatePressure(AUndertowCharacter& Player, float DeltaSeconds);
	void UpdateAudio(const AUndertowCharacter& Player, float DeltaSeconds);
	void MutateBehindPlayer(const AUndertowCharacter& Player);
	void UpdateEnding(float DeltaSeconds);
	void CrossThreshold(AUndertowCharacter& Player);
	void RevealMorning();
	void ReplaceNightSurfaces(const FVector& Origin);
	void PlayBuildingSound(USoundBase* Sound, const FVector& Position, float Volume, float Pitch = 1.f);
	void SetNote(const TCHAR* Title, const TCHAR* Body);
	bool OutOfSight(const AUndertowCharacter& Player, const FVector& Position) const;

	UPROPERTY() TObjectPtr<UAudioComponent> Rain;
	UPROPERTY() TObjectPtr<UAudioComponent> Heart;
	UPROPERTY() TObjectPtr<UAudioComponent> Breath;
	UPROPERTY() TObjectPtr<USoundAttenuation> RoomAudio;
	UPROPERTY() TObjectPtr<USoundBase> Knock;
	UPROPERTY() TObjectPtr<USoundBase> ChairCreak;
	UPROPERTY() TObjectPtr<USoundBase> Radio;
	UPROPERTY() TArray<TObjectPtr<USoundBase>> Footsteps;
	TArray<FVector> QuietPlaces;
	TArray<FVector> SoundLocations;
	TArray<TWeakObjectPtr<AActor>> Repeats;
	TArray<TWeakObjectPtr<AActor>> Altered;
	TWeakObjectPtr<AActor> MorningMarker;
	TWeakObjectPtr<AActor> MorningTelevision;
	TWeakObjectPtr<AActor> Threshold;
	TWeakObjectPtr<AActor> ThresholdExit;
	FTransform OpeningTransform;
	FVector MorningVoiceOrigin = FVector::ZeroVector;
	FText NoteTitle;
	FText NoteBody;
	float QuietAge = 0.f;
	float StillAge = 0.f;
	float Pressure = 0.02f;
	float Noise = 0.f;
	float CueIn = 14.f;
	float GlyphStrength = 0.f;
	float EndingAge = -1.f;
	float BlinkUntil = 0.f;
	uint8 ReadClues = 0;
	int32 StepIndex = 0;
	bool bMorningShown = false;
};
