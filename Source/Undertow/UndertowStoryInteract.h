#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UndertowInteractable.h"
#include "UndertowStoryInteract.generated.h"

class UBoxComponent;
class AUndertowNightDirector;

// Invisible, query-only interaction volume spawned on a UT_ marker by the night director.
// It blocks Visibility only (never the pawn) and forwards use to the director.
UCLASS(NotPlaceable)
class UNDERTOW_API AUndertowStoryInteract : public AActor, public IUndertowInteractable
{
	GENERATED_BODY()

public:
	AUndertowStoryInteract();

	void Setup(AUndertowNightDirector* InDirector, FName InKey, const FVector& HalfExtent);

	virtual FText GetInteractionText_Implementation() const override;
	virtual bool CanInteract_Implementation(AUndertowCharacter* Player) const override;
	virtual void Interact_Implementation(AUndertowCharacter* Player) override;

	FName GetKey() const { return Key; }

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY()
	TObjectPtr<AUndertowNightDirector> Director;

	FName Key;
};
