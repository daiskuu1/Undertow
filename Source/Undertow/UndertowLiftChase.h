#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UndertowLiftChase.generated.h"

class AUndertowTenant;
class UStaticMeshComponent;
class UPointLightComponent;

// End of the first street: the Tenant hunts the player to the service lift.
// Once the player is inside, the doors slam, the car drops, and the Tenant
// throws itself at the closing gap and claws at the car before falling away.
UCLASS(NotPlaceable)
class UNDERTOW_API AUndertowLiftChase : public AActor
{
	GENERATED_BODY()

public:
	AUndertowLiftChase();
	static AUndertowLiftChase* Begin(UObject* WorldContext, AUndertowTenant* Tenant);
	virtual void Tick(float DeltaSeconds) override;
	bool IsFinished() const { return Phase == EPhase::Done; }
	bool WasCaught() const { return bCaught; }

protected:
	virtual void BeginPlay() override;

private:
	enum class EPhase : uint8 { Chase, DoorsClose, Grab, Descend, Done };

	bool FindTagged(FName Tag, TArray<AActor*>& Out) const;
	void SetPhase(EPhase P);
	void Shake(float Scale);

	EPhase Phase = EPhase::Chase;
	float PhaseTime = 0.f;
	float Drop = 0.f;
	bool bCaught = false;

	TWeakObjectPtr<AUndertowTenant> Tenant;
	TArray<TWeakObjectPtr<AActor>> Car;
	TArray<FVector> CarStart;
	TWeakObjectPtr<AActor> DoorL, DoorR;
	FVector DoorLOpen, DoorROpen;
	FVector Inside, Call;

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ArmL;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ArmR;
	UPROPERTY() TObjectPtr<UPointLightComponent> Alarm;
};
