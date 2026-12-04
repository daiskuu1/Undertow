#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UndertowInteractable.h"
#include "UndertowQATarget.generated.h"

class UStaticMeshComponent;

// Simple reusable interaction target for QA maps. Counts valid uses in the log.
UCLASS()
class UNDERTOW_API AUndertowQATarget : public AActor, public IUndertowInteractable
{
	GENERATED_BODY()

public:
	AUndertowQATarget();

	virtual FText GetInteractionText_Implementation() const override { return PromptText; }
	virtual bool CanInteract_Implementation(AUndertowCharacter* Player) const override { return bAvailable; }
	virtual void Interact_Implementation(AUndertowCharacter* Player) override;

	UFUNCTION(BlueprintPure, Category = "QA")
	int32 GetUseCount() const { return UseCount; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "Interaction")
	FText PromptText = NSLOCTEXT("Undertow", "QATargetPrompt", "Use QA target");

	UPROPERTY(EditAnywhere, Category = "Interaction")
	bool bAvailable = true;

private:
	int32 UseCount = 0;
};
