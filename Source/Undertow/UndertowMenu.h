#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/HUD.h"
#include "UndertowMenu.generated.h"

class UStaticMeshComponent;
class ACameraActor;
class UTexture2D;
class UFont;
class UAudioComponent;

// Menu scenery: exterior camera push-in, drifting fireflies, lit 4B window.
UCLASS(NotPlaceable)
class UNDERTOW_API AUndertowMenuScene : public AActor
{
	GENERATED_BODY()
public:
	AUndertowMenuScene();
	virtual void Tick(float DeltaSeconds) override;
protected:
	virtual void BeginPlay() override;
private:
	struct FFly { FVector Home; FVector Phase; float Speed; };
	TArray<FFly> Flies;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FlyGlows;
	UPROPERTY() TObjectPtr<ACameraActor> Cam;
	FVector CameraOrigin = FVector::ZeroVector;
	FVector CameraAim = FVector::ZeroVector;
	float Time = 0.f;
	bool bCareHomeBackdrop = false;
};

// Canvas main menu: title, GRAJ / OPCJE / WYJDZ, simple options panel.
UCLASS()
class UNDERTOW_API AUndertowMenuHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	virtual void NotifyHitBoxClick(FName BoxName) override;
	virtual void NotifyHitBoxBeginCursorOver(FName BoxName) override { Hover = BoxName; }
	virtual void NotifyHitBoxEndCursorOver(FName BoxName) override { if (Hover == BoxName) Hover = NAME_None; }
protected:
	virtual void BeginPlay() override;
private:
	void Button(FName Id, const FString& Label, float X, float Y, float W, float H, float Scale);
	UPROPERTY() TObjectPtr<UTexture2D> TitleArt;
	UPROPERTY() TObjectPtr<UFont> MenuFont;
	FName Hover;
	bool bOptions = false;
	UPROPERTY() TObjectPtr<UAudioComponent> Music;
	bool bLeaving = false;
	float LeaveAt = 0.f;
	FString Notice;
	void ApplyPreset(bool bHigh);
	void ToggleRT();
	void ToggleWindow();
	bool RTSupported() const;
	bool RTEnabled() const;
	float Opened = 0.f;
};
