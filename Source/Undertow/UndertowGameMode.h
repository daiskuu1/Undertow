#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "UndertowGameMode.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class UNDERTOW_API AUndertowGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AUndertowGameMode();
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
private:
	void PlaceRain();
	void MoveRain(float DeltaSeconds);

	bool bMenu = false;
	bool bCampaign = false;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Rain;
	TArray<FTransform> RainDrops;
	TArray<float> RainSpeeds;
};
