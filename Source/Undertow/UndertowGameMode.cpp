#include "UndertowGameMode.h"
#include "UndertowCharacter.h"
#include "UndertowNightDirector.h"
#include "UndertowAudioDirector.h"
#include "UndertowHUD.h"
#include "UndertowMenu.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Engine/World.h"

AUndertowGameMode::AUndertowGameMode()
{
	DefaultPawnClass = AUndertowCharacter::StaticClass();
	HUDClass = AUndertowHUD::StaticClass();
}

void AUndertowGameMode::StartPlay()
{
	Super::StartPlay();
	if (bMenu) { GetWorld()->SpawnActor<AUndertowMenuScene>(); if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) { PC->bShowMouseCursor = true; PC->bEnableClickEvents = true; PC->bEnableMouseOverEvents = true; PC->SetInputMode(FInputModeGameAndUI()); if (APawn* Pw = PC->GetPawn()) { Pw->SetActorHiddenInGame(true); Pw->DisableInput(PC); } } if (!AUndertowAudioDirector::Get(this)) GetWorld()->SpawnActor<AUndertowAudioDirector>(); return; }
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

void AUndertowGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	const bool bQA = FCString::Strifind(FCommandLine::Get(), TEXT("-UndertowQA")) != nullptr;
	bMenu = MapName.Contains(TEXT("L_Undertow_Staging")) && !UGameplayStatics::HasOption(Options, TEXT("Play")) && !bQA;
	if (bMenu) HUDClass = AUndertowMenuHUD::StaticClass();
	UE_LOG(LogTemp, Log, TEXT("GameMode: %s mode"), bMenu ? TEXT("menu") : TEXT("play"));
}
