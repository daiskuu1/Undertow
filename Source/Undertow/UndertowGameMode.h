#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "UndertowGameMode.generated.h"

UCLASS()
class UNDERTOW_API AUndertowGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AUndertowGameMode();
	virtual void StartPlay() override;
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
private:
	bool bMenu = false;
};
