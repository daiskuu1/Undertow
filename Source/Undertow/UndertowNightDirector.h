#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UndertowNightDirector.generated.h"

class AUndertowCharacter;
class AUndertowStoryInteract;

UENUM(BlueprintType)
enum class EUndertowEnding : uint8
{
	None,
	Open4B,
	LeaveInVan
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnObjectiveChanged, const FText&, Objective);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStoryText, FName, Key, const FText&, Text);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNightChanged, int32, Night);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnding, EUndertowEnding, Ending);

// Drives the three nights: objectives, story interactions on UT_ markers, transitions, endings.
// Spawned by the game mode; finds markers by tag so the map binary needs no edits.
UCLASS(NotPlaceable)
class UNDERTOW_API AUndertowNightDirector : public AActor
{
	GENERATED_BODY()

public:
	AUndertowNightDirector();

	// ---- Read-only for UMG ----
	UFUNCTION(BlueprintPure, Category = "Night")
	int32 GetNight() const { return Night; }

	UFUNCTION(BlueprintPure, Category = "Night")
	FText GetObjective() const { return Objective; }
	bool GetWaypoint(FVector& Out) const { Out = Waypoint; return bHasWaypoint; }

	UPROPERTY(BlueprintAssignable, Category = "Night")
	FOnObjectiveChanged OnObjectiveChanged;

	// Card / voicemail / ending lines for a text panel. Key is "card", "voicemail", "death"...
	UPROPERTY(BlueprintAssignable, Category = "Night")
	FOnStoryText OnStoryText;

	UPROPERTY(BlueprintAssignable, Category = "Night")
	FOnNightChanged OnNightChanged;

	// Fires once at an ending: show credits or return to menu.
	UPROPERTY(BlueprintAssignable, Category = "Night")
	FOnEnding OnEnding;

	// ---- Called by story interactables ----
	FText GetPromptFor(FName Key) const;
	bool IsAvailable(FName Key) const;
	bool IsEndingSequence() const { return bEnded; }
	void HandleInteract(FName Key, AUndertowCharacter* Player);

	// Restart the current night from the lobby (used by death).
	UFUNCTION(BlueprintCallable, Category = "Night")
	void RestartNight();

	static AUndertowNightDirector* Get(const UObject* WorldContext);

	// ---- Tenant hooks ----
	void OnPlayerCaught();   // fade line + restart night
	void OnTenantPassed();   // hunt survived, route opens again
	void PlayEnding(EUndertowEnding Ending);
	virtual void Tick(float DeltaSeconds) override;
private:
	bool bQAStory = false;
	bool bIgnoreCheckpointWrite = false;
	int32 QAStep = 0;
	float QATime = 0.f;
	void QAUse(FName Key);
	void QAExpect(bool bOk, const TCHAR* What);
	FString QABranch;
	void QATeleport(FName Tag, const FVector& Offset);

protected:
	virtual void BeginPlay() override;

private:
	void SpawnTargets();
	void SpawnTarget(FName Tag, FName Key, const FVector& HalfExtent, const FVector& Offset);
	void StartNight(int32 NewNight, int32 RestoredStep = 0);
	void AdvanceTo(int32 NextStep, const FText& NextObjective);
	void SetObjective(const FText& Text);
	void SaveNight() const;
	int32 LoadNight() const;
	int32 LoadCheckpointStep() const;
	void UpdateDoors(bool bSnap = false);
	void TickDoors(float DeltaSeconds);
	void TeleportPlayerToLobby() const;
	bool BuildVanShot(FTransform& OutCamera);

	int32 Night = 1;
	// Each night has its own sequence. A checkpoint stores the next safe beat.
	int32 Step = 0;
	FText Objective;
	FVector Waypoint = FVector::ZeroVector;
	bool bHasWaypoint = false;
	FTimerHandle BusIntroTimer;
	FTimerHandle LiftChaseTimer;
	// Runtime animation state (members, not function statics: safe across reloads and worlds).
	struct FSwingPart { TWeakObjectPtr<AActor> Actor; FTransform Closed; };
	struct FLamp { TWeakObjectPtr<class UPointLightComponent> L; float Base = 0.f; float Seed = 0.f; };
	struct FTree { TWeakObjectPtr<AActor> A; FRotator Base; float Seed = 0.f; };
	bool bSwingInit = false; TArray<FSwingPart> SwingParts; FVector SwingHinge = FVector::ZeroVector; float SwingOpen = 0.f;
	bool bAmbInit = false; TArray<FLamp> AmbLamps; TArray<FTree> AmbTrees; float AmbTime = 0.f;
	bool bEnded = false;
	bool bRestarting = false;
	EUndertowEnding CompletedEnding = EUndertowEnding::None;
	FTimerHandle CatchTimer;

	UPROPERTY()
	TArray<TObjectPtr<AUndertowStoryInteract>> Targets;

	UPROPERTY()
	TObjectPtr<class AUndertowTenant> Tenant;

	void StageTenantForNight();
	void UpdatePackedProps() const;
	bool MarkerTransform(FName Tag, FTransform& Out) const;
	bool bHuntDone = false;
	bool bIntakeClosed = false;
	TSet<FName> FoundExtras;

	struct FDoorMotion
	{
		TWeakObjectPtr<AActor> Actor;
		FTransform Closed;
		float Progress = 0.f;
		bool bHinged = false;
		bool bReceiver = false;
		bool bOpen = false;
	};
	TArray<FDoorMotion> Doors;
};
