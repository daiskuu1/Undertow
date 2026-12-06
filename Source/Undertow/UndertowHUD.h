#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UndertowNightDirector.h"
#include "UndertowHUD.generated.h"

class UFont;
class UTexture2D;
class AUndertowCareHome;

// In-game HUD: objective, prompt, battery, breath, story panel, night card,
// ending/credits screen and pause menu.
UCLASS()
class UNDERTOW_API AUndertowHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	virtual void NotifyHitBoxClick(FName BoxName) override;
	virtual void NotifyHitBoxBeginCursorOver(FName BoxName) override { Hover = BoxName; }
	virtual void NotifyHitBoxEndCursorOver(FName BoxName) override { if (Hover == BoxName) Hover = NAME_None; }

	void TogglePause();
	void ReadObjective();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION() void HandleObjective(const FText& Objective);
	UFUNCTION() void HandleStory(FName Key, const FText& Text);
	UFUNCTION() void HandleNight(int32 Night);
	UFUNCTION() void HandleEnding(EUndertowEnding Ending);

	void DrawCareHome(const AUndertowCareHome& Care);
	void TryBind();
	void Button(FName Id, const FString& Label, float X, float Y, float W, float H, float S);
	void SetMenuInput(bool bMenu);
	void RestoreGameplayCapture();

	UPROPERTY() TObjectPtr<UFont> TextFont;
	UPROPERTY() TObjectPtr<UFont> NoteFont;
	UPROPERTY() TObjectPtr<UTexture2D> CareGlyphs;
	bool bCareCreditsInput = false;

	FText Objective;
	FText Story;
	FName StoryKey;
	int32 NightShown = 0;
	float ObjectiveShownAt = -100.f;
	float StoryShownAt = -100.f;
	float NightShownAt = -100.f;
	float EndingAt = -1.f;
	EUndertowEnding Ending = EUndertowEnding::None;
	bool bPaused = false;
	bool bBound = false;
	bool bGameViewportFocused = false;
	bool bGameViewportCaptured = false;
	FName Hover;
	int32 CableSel = -1;
	bool bCableInput = false;
	virtual void NotifyHitBoxRelease(FName BoxName) override;
};
