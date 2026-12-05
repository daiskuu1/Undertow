#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "UndertowViewHand.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class UPointLightComponent;

// First-person right arm holding the flashlight. Built from shaped parts at runtime,
// attached to the camera. Raises when the light is on, lowers when off, and sways/bobs.
UCLASS(ClassGroup = (Undertow), meta = (BlueprintSpawnableComponent))
class UNDERTOW_API UUndertowViewHand : public USceneComponent
{
	GENERATED_BODY()

public:
	UUndertowViewHand();
	virtual void OnRegister() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetRaised(bool bInRaised) { bRaised = bInRaised; }
	// Where the beam should come from (lens front, world space).
	FTransform GetLensTransform() const;

private:
	UStaticMeshComponent* Part(const TCHAR* Shape, const FVector& Loc, const FVector& Size,
		UMaterialInterface* Mat, const FRotator& Rot = FRotator::ZeroRotator, USceneComponent* Parent = nullptr);

	UPROPERTY() TObjectPtr<USceneComponent> Rig;
	UPROPERTY() TObjectPtr<USceneComponent> Torch;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Lens;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> CareMesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> CareFill;
	bool bBuilt = false;
	bool bRaised = false;
	float Raise = 0.f;
	float BobTime = 0.f;
	FRotator LastView = FRotator::ZeroRotator;
	FVector2D Sway = FVector2D::ZeroVector;
};
