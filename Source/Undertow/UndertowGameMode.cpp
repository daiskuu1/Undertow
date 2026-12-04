#include "UndertowGameMode.h"
#include "UndertowCharacter.h"
#include "UndertowNightDirector.h"
#include "UndertowAudioDirector.h"
#include "UndertowHUD.h"
#include "Engine/World.h"

AUndertowGameMode::AUndertowGameMode()
{
	DefaultPawnClass = AUndertowCharacter::StaticClass();
	HUDClass = AUndertowHUD::StaticClass();
}

void AUndertowGameMode::StartPlay()
{
	Super::StartPlay();
	// The night director only runs in maps that have the staging markers.
	if (GetWorld() && !AUndertowNightDirector::Get(this))
	{
		GetWorld()->SpawnActor<AUndertowNightDirector>();
	}
	if (GetWorld() && !AUndertowAudioDirector::Get(this))
	{
		GetWorld()->SpawnActor<AUndertowAudioDirector>();
	}
}
