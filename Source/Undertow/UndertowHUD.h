#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UndertowHUD.generated.h"

// Minimal fallback HUD: prompt, objective, story text. Replaceable by UMG later.
UCLASS()
class UNDERTOW_API AUndertowHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION() void HandleObjective(const FText& Objective);
	UFUNCTION() void HandleStory(FName Key, const FText& Text);

	FText Objective;
	FText Story;
	float ObjectiveShownAt = -100.f;
	float StoryShownAt = -100.f;
	bool bBound = false;
	void TryBind();
};
