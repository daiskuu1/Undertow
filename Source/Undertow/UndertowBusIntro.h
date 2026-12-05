#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "UndertowBusIntro.generated.h"

class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class USpotLightComponent;
class UPointLightComponent;
class UMaterialInterface;

// Opening sequence: the player drives the night bus for ~30 s down a forest road,
// then a cinematic cut shows a pine falling across the road and the bus crashes.
// Afterwards control is handed to the regular on-foot character.
UCLASS()
class UNDERTOW_API AUndertowBusIntro : public APawn
{
	GENERATED_BODY()

public:
	AUndertowBusIntro();

	// Spawns the intro far from the main map and possesses it. Returns null if it could not start.
	static AUndertowBusIntro* Begin(UObject* WorldContext);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

	bool IsFinished() const { return Phase == EPhase::Done; }
	FText GetIntroObjective() const;

private:
	enum class EPhase : uint8 { Driving, TreeCut, Crash, FadeOut, Done };

	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Center, const FVector& Size,
		UMaterialInterface* Material, const TCHAR* Shape = TEXT("Cube"), const FRotator& Rot = FRotator::ZeroRotator,
		bool bCollide = false);
	void BuildRoad();
	void BuildTree();
	void Throttle(float Value) { ThrottleInput = Value; }
	void Steer(float Value) { SteerInput = Value; }
	void Look(float Value) { LookYaw = FMath::Clamp(LookYaw + Value, -70.f, 70.f); }
	void LookUp(float Value) { LookPitch = FMath::Clamp(LookPitch - Value, -30.f, 25.f); }
	void StartTreeCut();
	void FinishIntro();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> DriverCamera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpotLightComponent> HeadlightL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpotLightComponent> HeadlightR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> CabinLight;
	UPROPERTY() TObjectPtr<USceneComponent> RoadRoot;
	UPROPERTY() TObjectPtr<USceneComponent> TreePivot;
	UPROPERTY() TObjectPtr<USceneComponent> Wheel;

	EPhase Phase = EPhase::Driving;
	float PhaseTime = 0.f;
	float DriveTime = 0.f;
	float Speed = 0.f;          // cm/s along the road
	float Lateral = 0.f;        // cm offset from the lane centre
	float ThrottleInput = 0.f;
	float SteerInput = 0.f;
	float LookYaw = 0.f;
	float LookPitch = 0.f;
	float TreeAngle = 0.f;
	float Distance = 0.f;
	FVector TreeBase = FVector::ZeroVector;

	static constexpr float DriveSeconds = 30.f;
	static constexpr float CruiseSpeed = 1500.f;   // ~54 km/h
	static constexpr float RoadLength = 80000.f;
	static constexpr float LaneHalfWidth = 230.f;
};
