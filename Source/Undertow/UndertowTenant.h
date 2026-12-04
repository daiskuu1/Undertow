#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UndertowTenant.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UCapsuleComponent;
class USkeletalMeshComponent;

UENUM(BlueprintType)
enum class ETenantState : uint8
{
	Dormant,   // not in play this night
	Glimpse,   // stands far away, vanishes when looked at for a moment (night 1)
	Stalk,     // follows slowly while unseen, stops when watched (night 2)
	Hunt,      // walks straight at the player (night 2, after the radio)
	Search,    // lost the player (hidden): drifts to last seen point, then leaves
};

// The Tenant follows the authored doorway route and keeps its feet on the floor.
UCLASS(NotPlaceable)
class UNDERTOW_API AUndertowTenant : public AActor
{
	GENERATED_BODY()

public:
	AUndertowTenant();
	virtual void Tick(float DeltaSeconds) override;

	void SetState(ETenantState NewState);
	ETenantState GetState() const { return State; }
	// True during the fixed listening pause at the hiding spot.
	bool IsListening() const { return State == ETenantState::Search && AtSpotTime > 0.f; }
	static bool AnyListening(const UObject* Ctx);

	// Place on a floor point facing the given yaw.
	void PlaceAt(const FVector& FloorLocation, float Yaw);

protected:
	virtual void BeginPlay() override;

private:
	bool PlayerCanSeeMe(float& OutDistance) const;
	bool PlayerIsHidden() const;
	FVector FloorPosition() const;
	FVector PursuitTarget(const FVector& Target) const;
	void Face(const FVector& Target, float DeltaSeconds);
	void MoveToward(const FVector& Target, float Speed, float DeltaSeconds);
	void FlickerLights(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> WalkingMesh;

	ETenantState State = ETenantState::Dormant;
	float StateTime = 0.f;
	float WatchedTime = 0.f;
	FVector LastSeenPlayer = FVector::ZeroVector;
	int32 SearchWaypoint = 0;
	float AtSpotTime = 0.f;
	float StepDistance = 0.f;

	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> PressureLights;
	TArray<float> BaseIntensity;
};
