#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "UndertowInteractable.generated.h"

class AUndertowCharacter;

UINTERFACE(BlueprintType, Blueprintable)
class UNDERTOW_API UUndertowInteractable : public UInterface
{
	GENERATED_BODY()
};

// Implement on any placed actor (C++ or Blueprint) the player can use with E.
class UNDERTOW_API IUndertowInteractable
{
	GENERATED_BODY()

public:
	// Text for the HUD prompt, e.g. "Open wardrobe".
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractionText() const;

	// False hides the prompt and blocks use.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanInteract(AUndertowCharacter* Player) const;

	// Called once per valid E press.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Interact(AUndertowCharacter* Player);
};
