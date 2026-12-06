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
class UPointLightComponent;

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
	Manifest,
	ArchiveIndex,
	WrongFile,
	Parcel,
	Switchboard,
	CallDesk,
	PlantDiagram,
	FeedValve,
	DrainValve,
	ReturnValve,
	TreatmentRegister,
	LockerNotice,
	WrongLocker,
	Locker31,
	SignalLog,
	SignalLow,
	SignalHigh,
	SignalMid,
	LastLetter,
	Lighter,
	BreakerKey,
	BreakerDoor,
	Breaker,
	Lamp,
	ClosetKey,
	ClosetDoor,
	Piano,
	Fluid,
	Count,
};

struct FCareEcho
{
	USoundBase* Sound = nullptr;
	float At = 0.f;
	float Vol = 0.f;
	float Pitch = 1.f;
	float Dist = 300.f;
};

UCLASS(NotPlaceable)
class AUndertowCareClue : public AActor, public IUndertowInteractable
{
	GENERATED_BODY()

public:
	AUndertowCareClue();
	void Configure(ECareClue InClue);
	ECareClue GetClue() const { return Clue; }
	void SetGlow(float Amount);
	virtual FText GetInteractionText_Implementation() const override;
	virtual bool CanInteract_Implementation(AUndertowCharacter* Player) const override;
	virtual void Interact_Implementation(AUndertowCharacter* Player) override;

private:
	UPROPERTY() TObjectPtr<UBoxComponent> Focus;
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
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
	bool AtOpening() const { return bIntro || QuietAge < OpeningLen; }
	float GetWhiteout() const { return bIntro ? FMath::SmoothStep(22.f, 26.f, IntroAge) : 0.f; }
	float GetOpeningAge() const { return QuietAge; }
	float GetBlackout() const;
	float GetGlyphStrength() const { return GlyphStrength; }
	FText GetNoteTitle() const { return NoteTitle; }
	FText GetNoteBody() const { return NoteBody; }
	FText GetMorningLine() const;
	FText GetObjective() const;
	float GetObjectiveAge() const { return QuietAge - ObjectiveAt; }
	float GetShock() const { return FMath::Clamp(1.f - (QuietAge - ShockAt) / 1.6f, 0.f, 1.f); }
	void StoryBeat();
	bool InCableMenu() const { return bCableMenu; }
	int32 CablePerm(int32 i) const { return CableOrder[i]; }
	bool CableDone(int32 i) const { return CableLinked[i]; }
	void ConnectCable(int32 Left, int32 Right);
	int32 GetTaskKind() const { return QuietAge < TaskUntil ? TaskKind : 0; }
	float GetTaskAlpha() const { return TaskDur > 0.f ? FMath::Clamp(1.f - (TaskUntil - QuietAge) / TaskDur, 0.f, 1.f) : 0.f; }
	void StartTask(int32 K, float D) { TaskKind = K; TaskDur = D; TaskUntil = QuietAge + D; }
	bool bCableMenu = false;
	bool bCablesFixed = false;
	bool CableLinked[4] = {};
	int32 CableOrder[4] = { 2, 0, 3, 1 };
	int32 TaskKind = 0;
	float TaskUntil = -1.f;
	float TaskDur = 0.f;
	float GetSanity() const { return 1.f - Pressure; }
	float GetInsanity() const { return Insanity; }
	float GetTiredness() const { return FMath::Max(Exhaust, FMath::Clamp(RunAge / 7.f, 0.f, 1.f)); }
	bool GetTargetLocation(FVector& Out) const;
	void PlayerBlink();
	float GetDryEye() const { return DryEye; }
	bool ShowBlinkHint() const { return !bBlinkTaught && DryEye > 0.35f; }
	bool bBlinkTaught = false;
	ECareClue GetCurrentTarget() const;
	TArray<TWeakObjectPtr<AUndertowCareClue>> ClueActors;
	void UpdateGlow();
	// 0 = no light, 1 = lighter, 2 = oil lamp.
	int32 GetLightMode() const {
#if !UE_BUILD_SHIPPING
		int32 Forced = 0; if (FParse::Value(FCommandLine::Get(), TEXT("UndertowHandShot="), Forced)) return Forced;
#endif
		return !bIntroGame || StoryClues.Contains(ECareClue::Lamp) ? 2 : StoryClues.Contains(ECareClue::Lighter) ? 1 : 0; }
	void CutPower();
	void RestorePower();
	void HideProp(FName Tag);
	bool bPower = true;
	bool bIntroGame = false;
	TArray<TWeakObjectPtr<ULightComponent>> DarkLights;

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
	void ReadStory(ECareClue Clue);
	void ReadSequence(ECareClue Clue, TConstArrayView<ECareClue> Order, uint8& Position,
		ECareClue Instruction, FName GateTag, const TCHAR* Title, const TCHAR* Reset, const TCHAR* Opened);
	void OpenStoryGate(FName Tag);
	bool HasCompleteStory() const;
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
	float Insanity = 0.f; // builds only while overstressed, decays slowly
	int32 InsanityTier = 0; // last quarter crossed (0..3), for one-shot stings
	FIntPoint LastBoardCell = FIntPoint(INT32_MAX, INT32_MAX);
	float NextBoardCreak = 0.f;
	float Noise = 0.f;
	float CueIn = 14.f;
	float GlyphStrength = 0.f;
	float EndingAge = -1.f;
	float BlinkUntil = 0.f;
	uint8 ReadClues = 0;
	TSet<ECareClue> StoryClues;
	TMap<FName, TWeakObjectPtr<AActor>> StoryGates;
	uint8 ValvePosition = 0;
	uint8 SignalPosition = 0;
	bool bExpandedStory = false;
	int32 StepIndex = 0;
	bool bMorningShown = false;
	void BeginIntro(AUndertowCharacter& Player);
	void UpdateIntro(float DeltaSeconds);
	void EndIntro();
	UPROPERTY() TArray<TObjectPtr<AActor>> IntroNurse;
	TArray<FTransform> IntroNurseStart;
	TWeakObjectPtr<AActor> IntroChair;
	TWeakObjectPtr<AActor> IntroSeat;
	TWeakObjectPtr<AActor> IntroBeam;
	FTransform IntroChairStart;
	float IntroAge = 0.f;
	bool bIntro = false;
	bool bWoke = false;
	float OpeningLen = 2.8f;
	float ShockAt = -100.f;
	float DarkAdapt = 0.f;
	float NextLightning = 25.f;
	float FlashAt = -100.f;
	float ThunderAt = -1.f;
	float MoonPhase = 0.f;
	TArray<TWeakObjectPtr<ULightComponent>> MoonLights;
	TArray<float> MoonBase;
	TWeakObjectPtr<ULightComponent> Lightning;
	void UpdateStorm(const AUndertowCharacter& Player, float DeltaSeconds);
	UPROPERTY() TObjectPtr<UAudioComponent> RadioSong;
	TWeakObjectPtr<AActor> RadioSpot;
	bool bRadioCut = false;
	bool bRadioOn = false;
	float RadioDying = -1.f;
	bool bPianoPlayed = false;
	void UpdateRadio(const AUndertowCharacter& Player);
	TArray<FCareEcho> Echoes;
	float RunAge = 0.f;
	float SinceBlink = 0.f;
	float DryEye = 0.f;
	float NextSwap = 20.f;
	TArray<TWeakObjectPtr<AActor>> Swapped;
	TArray<TWeakObjectPtr<AActor>> Phantoms;
	void UpdateWrongness(const AUndertowCharacter& Player, float DeltaSeconds);
	float ExhaustUntil = -100.f;
	float Exhaust = 0.f;
	void QueueEcho(USoundBase* Sound, float Delay, float Vol, float Pitch, float Dist);
	void UpdateEchoes(const AUndertowCharacter& Player);
	TArray<TWeakObjectPtr<AActor>> Ghosts;
	void UpdateGhosts(const AUndertowCharacter& Player);
	int32 ActiveGhost = -1;
	UPROPERTY() TObjectPtr<UAudioComponent> HeadLoop;
	UPROPERTY() TObjectPtr<UAudioComponent> RoomLoop;
	float NextWheelRoll = 70.f;
	float NextWhisper = 20.f;
	TArray<TWeakObjectPtr<AActor>> PhotoPieces;
	int32 PhotosFound = 0;
	void UpdatePhotos(const AUndertowCharacter& Player);
public:
	int32 GetPhotosFound() const { return PhotosFound; }
private:
	float GhostUntil = 0.f;
	float NextGhostRoll = 40.f;
	float Dizzy = 0.f;
	float ObjectiveAt = 0.f;
	FString LastObjective;
};
