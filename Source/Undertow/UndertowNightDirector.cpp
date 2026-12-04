#include "UndertowNightDirector.h"
#include "UndertowStoryInteract.h"
#include "UndertowCharacter.h"
#include "UndertowAudioDirector.h"
#include "UndertowTenant.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/ConfigCacheIni.h"

#define LOCTEXT_NAMESPACE "UndertowNight"

namespace
{
	const TCHAR* SaveSection = TEXT("Undertow.Progress");
}

AUndertowNightDirector::AUndertowNightDirector()
{
	PrimaryActorTick.bCanEverTick = true;
}

AUndertowNightDirector* AUndertowNightDirector::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) return nullptr;
	for (TActorIterator<AUndertowNightDirector> It(World); It; ++It) return *It;
	return nullptr;
}

void AUndertowNightDirector::BeginPlay()
{
	Super::BeginPlay();
	SpawnTargets();
#if !UE_BUILD_SHIPPING
	bQAStory = FParse::Value(FCommandLine::Get(), TEXT("UndertowQAStory="), QABranch);
#endif
	StartNight(bQAStory ? 1 : LoadNight());
}

void AUndertowNightDirector::SpawnTarget(FName Tag, FName Key, const FVector& HalfExtent, const FVector& Offset)
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (!It->ActorHasTag(Tag)) continue;
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AUndertowStoryInteract* T = GetWorld()->SpawnActor<AUndertowStoryInteract>(
			It->GetActorLocation() + Offset, FRotator::ZeroRotator, P);
		if (T)
		{
			T->Setup(this, Key, HalfExtent);
			Targets.Add(T);
			UE_LOG(LogTemp, Log, TEXT("Night: target %s on %s at %s"), *Key.ToString(), *Tag.ToString(), *T->GetActorLocation().ToString());
		}
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("Night: marker %s not found"), *Tag.ToString());
}

void AUndertowNightDirector::SpawnTargets()
{
	// Volumes sit slightly in front of the surface so the approach trace hits them first.
	SpawnTarget(TEXT("UT_Memory_3B"), TEXT("memory"), FVector(24, 28, 22), FVector(0, 0, 14));
	SpawnTarget(TEXT("UT_Pack_3B"), TEXT("pack"), FVector(24, 20, 18), FVector(0, -12, 0));
	SpawnTarget(TEXT("UT_Van_Interact"), TEXT("van"), FVector(12, 70, 50), FVector(15, 0, 0));
	SpawnTarget(TEXT("UT_End_4B"), TEXT("door4b"), FVector(55, 10, 100), FVector(0, -12, 0));
	SpawnTarget(TEXT("UT_Hide_3B"), TEXT("wardrobe"), FVector(60, 12, 100), FVector(0, -6, 0));
	FActorSpawnParameters TP; TP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Tenant = GetWorld()->SpawnActor<AUndertowTenant>(FVector::ZeroVector, FRotator::ZeroRotator, TP);
}

void AUndertowNightDirector::StartNight(int32 NewNight)
{
	Night = FMath::Clamp(NewNight, 1, 3);
	Step = 0;
	bEnded = false;
	bHuntDone = false;
	if (Tenant) Tenant->SetState(ETenantState::Dormant);
	SaveNight();

	// 4B story light follows Night 3 only.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("UT_FinaleLight")) || It->ActorHasTag(TEXT("UT_FinaleLightLens")))
		{
			It->GetRootComponent()->SetVisibility(Night == 3, true);
		}
	}

	switch (Night)
	{
	case 1: SetObjective(LOCTEXT("N1", "Collect the first box from 3B.")); break;
	case 2: SetObjective(LOCTEXT("N2", "Collect the radio from 3B.")); break;
	default: SetObjective(LOCTEXT("N3", "The light in 4B is on.")); break;
	}
	if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this)) Audio->SetNight(Night);
	UE_LOG(LogTemp, Log, TEXT("Night: start night %d"), Night);
	OnNightChanged.Broadcast(Night);
}

void AUndertowNightDirector::SetObjective(const FText& Text)
{
	Objective = Text;
	UE_LOG(LogTemp, Log, TEXT("Night: objective \"%s\""), *Text.ToString());
	OnObjectiveChanged.Broadcast(Text);
}

bool AUndertowNightDirector::IsAvailable(FName Key) const
{
	if (bEnded) return false;
	if (Key == TEXT("memory")) return Night < 3 && Step == 0;
	if (Key == TEXT("pack"))   return Night < 3 && Step == 1;
	if (Key == TEXT("van"))    return Night == 3 || Step == 2 || Step == 0; // Step 0: explains why to return
	if (Key == TEXT("door4b")) return Night == 3;
	if (Key == TEXT("wardrobe")) return Night == 2;
	return false;
}

FText AUndertowNightDirector::GetPromptFor(FName Key) const
{
	if (Key == TEXT("memory")) return Night == 1 ? LOCTEXT("PCard", "Read the card") : LOCTEXT("PTape", "Play the message");
	if (Key == TEXT("pack"))   return Night == 1 ? LOCTEXT("PBox", "Take the box") : LOCTEXT("PRadio", "Take the radio");
	if (Key == TEXT("van"))    return Night == 3 ? LOCTEXT("PLeave", "Leave") : LOCTEXT("PVan", "Open the van");
	if (Key == TEXT("door4b")) return LOCTEXT("P4B", "Open 4B");
	if (Key == TEXT("wardrobe")) { const AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); return P && P->IsHiding() ? LOCTEXT("PLeaveW", "Leave the wardrobe") : LOCTEXT("PHide", "Hide"); }
	return FText::GetEmpty();
}

void AUndertowNightDirector::HandleInteract(FName Key, AUndertowCharacter* Player)
{
	if (!IsAvailable(Key)) return;
	UE_LOG(LogTemp, Log, TEXT("Night: use %s (night %d step %d)"), *Key.ToString(), Night, Step);

	if (Key == TEXT("memory"))
	{
		const bool bCard = Night == 1;
		if (!bCard) { for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag(TEXT("UT_Radio_3B"))) { if (AUndertowAudioDirector* A = AUndertowAudioDirector::Get(this)) A->PlayRadioAt(It->GetActorLocation()); break; } }
		OnStoryText.Broadcast(bCard ? FName("card") : FName("voicemail"), bCard
			? LOCTEXT("Card", "Happy birthday. I meant to give you this in person. Come by when the rain lets up. I'll keep the light on.")
			: LOCTEXT("Voice", "It's me. I put the kettle on. If you're still coming, use your key. The light over your door's gone out again. I'll leave mine on."));
		Step = 1;
		SetObjective(bCard ? LOCTEXT("TakeBox", "Take the box.") : LOCTEXT("TakeRadio", "Take the radio."));
	}
	else if (Key == TEXT("pack"))
	{
		Step = 2;
		SetObjective(Night == 1 ? LOCTEXT("BoxVan", "Bring the box to the van.") : LOCTEXT("RadioVan", "Bring the radio to the van."));
		StageTenantForNight();
	}
	else if (Key == TEXT("van"))
	{
		if (Night == 3)
		{
			bEnded = true;
			UE_LOG(LogTemp, Log, TEXT("Night: ENDING LeaveInVan"));
			PlayEnding(EUndertowEnding::LeaveInVan);
			return;
		}
		if (Step < 2)
		{
			OnStoryText.Broadcast("van_empty", LOCTEXT("VanEmpty", "There's nothing to load yet. 3B is still waiting."));
			return;
		}
		StartNight(Night + 1);
		TeleportPlayerToLobby();
	}
	else if (Key == TEXT("wardrobe"))
	{
		FTransform T;
		const bool bIn = !Player->IsHiding();
		if (MarkerTransform(bIn ? FName("UT_Hide_3B_Inside") : FName("UT_Hide_3B_Exit"), T)) Player->SetHiding(bIn, T);
	}
	else if (Key == TEXT("door4b"))
	{
		bEnded = true;
		UE_LOG(LogTemp, Log, TEXT("Night: ENDING Open4B"));
		PlayEnding(EUndertowEnding::Open4B);
	}
}

void AUndertowNightDirector::RestartNight()
{
	OnStoryText.Broadcast("death", LOCTEXT("Death", "You came too late."));
	StartNight(Night);
	TeleportPlayerToLobby();
}

void AUndertowNightDirector::TeleportPlayerToLobby() const
{
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (Pawn && It->ActorHasTag(TEXT("UT_LobbyStart")))
		{
			Pawn->TeleportTo(It->GetActorLocation(), It->GetActorRotation());
			if (AController* C = Pawn->GetController()) C->SetControlRotation(It->GetActorRotation());
			return;
		}
	}
}

void AUndertowNightDirector::SaveNight() const
{
	GConfig->SetInt(SaveSection, TEXT("Night"), Night, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

int32 AUndertowNightDirector::LoadNight() const
{
	int32 Saved = 1;
	GConfig->GetInt(SaveSection, TEXT("Night"), Saved, GGameUserSettingsIni);
#if !UE_BUILD_SHIPPING
	int32 Forced = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("UndertowNight="), Forced)) Saved = Forced;
#endif
	return Saved;
}


bool AUndertowNightDirector::MarkerTransform(FName Tag, FTransform& Out) const
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag)) { Out = It->GetActorTransform(); return true; }
	}
	return false;
}

void AUndertowNightDirector::StageTenantForNight()
{
	if (!Tenant) return;
	FTransform T;
	if (Night == 1 && MarkerTransform(TEXT("UT_Tenant_N1_Glimpse"), T))
	{
		Tenant->PlaceAt(T.GetLocation() - FVector(0, 0, 0), T.Rotator().Yaw);
		Tenant->SetState(ETenantState::Glimpse);
	}
	else if (Night == 2 && !bHuntDone && MarkerTransform(TEXT("UT_Tenant_N2_Enter"), T))
	{
		Tenant->PlaceAt(T.GetLocation(), T.Rotator().Yaw);
		Tenant->SetState(ETenantState::Stalk);
		SetObjective(LOCTEXT("Hide", "Something is in the corridor. Hide."));
	}
}

void AUndertowNightDirector::OnPlayerCaught()
{
	APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (AUndertowCharacter* C = Cast<AUndertowCharacter>(P)) if (C->IsHiding()) C->SetHiding(false, C->GetActorTransform());
	RestartNight();
}

void AUndertowNightDirector::OnTenantPassed()
{
	bHuntDone = true;
	SetObjective(LOCTEXT("RadioVan2", "Bring the radio to the van."));
}


void AUndertowNightDirector::PlayEnding(EUndertowEnding Ending)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) { OnEnding.Broadcast(Ending); return; }
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	FTransform Cam;
	if (Ending == EUndertowEnding::Open4B)
	{
		if (!MarkerTransform(TEXT("UT_End_4B_Camera"), Cam)) Cam = PC->GetPawn()->GetActorTransform();
		if (Tenant) Tenant->SetState(ETenantState::Dormant);
		if (AUndertowAudioDirector* A = AUndertowAudioDirector::Get(this)) A->SetThreat(0.f);
	}
	else
	{
		FTransform Van;
		MarkerTransform(TEXT("UT_Van_Interact"), Van);
		// Driver-side view toward the passenger seat; Tenant sits in the edge of frame.
		const FVector Seat(-640.f, 205.f, 40.f);
		Cam = FTransform(FRotator(-4.f, 75.f, 0.f), FVector(-650.f, 110.f, 150.f));
		if (Tenant) { Tenant->PlaceAt(Seat, 180.f); Tenant->SetState(ETenantState::Glimpse); }
		if (AUndertowAudioDirector* A = AUndertowAudioDirector::Get(this)) A->SetThreat(0.35f);
	}
	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ACameraActor* CamActor = GetWorld()->SpawnActor<ACameraActor>(Cam.GetLocation(), Cam.Rotator(), P))
	{
		PC->SetViewTargetWithBlend(CamActor, 1.5f);
	}
	UE_LOG(LogTemp, Log, TEXT("Night: ending camera %s at %s"), *UEnum::GetValueAsString(Ending), *Cam.GetLocation().ToString());
	FTimerHandle H1, H2;
	GetWorldTimerManager().SetTimer(H1, [PC]() { if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, 3.f, FLinearColor::Black, false, true); }, 6.f, false);
	GetWorldTimerManager().SetTimer(H2, [this, Ending]() { UE_LOG(LogTemp, Log, TEXT("Night: ending complete")); OnEnding.Broadcast(Ending); }, 9.5f, false);
}


void AUndertowNightDirector::QATeleport(FName Tag, const FVector& Offset)
{
	FTransform T;
	APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (P && MarkerTransform(Tag, T)) P->TeleportTo(T.GetLocation() + Offset, P->GetActorRotation());
}

void AUndertowNightDirector::QAUse(FName Key)
{
	AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	UE_LOG(LogTemp, Log, TEXT("QAS: use %s available=%d prompt=\"%s\""), *Key.ToString(), IsAvailable(Key) ? 1 : 0, *GetPromptFor(Key).ToString());
	HandleInteract(Key, P);
	UE_LOG(LogTemp, Log, TEXT("QAS: -> night %d step %d objective \"%s\""), Night, Step, *Objective.ToString());
}

void AUndertowNightDirector::QAExpect(bool bOk, const TCHAR* What)
{
	if (bOk) { UE_LOG(LogTemp, Log, TEXT("QAS: PASS %s"), What); return; }
	UE_LOG(LogTemp, Error, TEXT("QAS: FAIL %s (night %d step %d tenant %s)"), What, Night, Step, Tenant ? *UEnum::GetValueAsString(Tenant->GetState()) : TEXT("none"));
	bQAStory = false;
	FPlatformMisc::RequestExitWithStatus(false, 3);
}

void AUndertowNightDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bQAStory) return;
	AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bCatch = QABranch == TEXT("catch");
	QATime += DeltaSeconds;
	// Hiding phase is driven continuously (react to the listening cue like a player).
	if (QAStep == 100)
	{
		const bool bListen = Tenant && Tenant->IsListening();
		if (bListen && !bCatch && P && !P->IsHoldingBreath()) { UE_LOG(LogTemp, Log, TEXT("QAS: cue seen, holding breath (breath=%.2f)"), P->GetBreathPercent()); P->BreathPressed(); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/HUD_Hiding_Cue.png"), true, false); }
		if (Night != 2 || (Tenant && Tenant->GetState() == ETenantState::Dormant) || QATime > 60.f) { QAStep = 101; QATime = 0.f; }
		return;
	}
	if (QATime < 1.5f) return;
	QATime = 0.f;
	switch (QAStep++)
	{
	case 0: QAExpect(Night == 1, TEXT("start on night 1")); QAUse("memory"); break;
	case 1: FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/HUD_Card.png"), true, false); QAUse("pack"); break;
	case 2: QAUse("van"); QAExpect(Night == 2, TEXT("van advanced to night 2")); break;
	case 3: QAUse("memory"); QATeleport("UT_Hide_3B_Exit", FVector::ZeroVector); QAUse("pack"); QAExpect(Tenant && Tenant->GetState() == ETenantState::Stalk, TEXT("tenant stalking after radio")); break;
	case 4: QAUse("wardrobe"); QAExpect(P && P->IsHiding(), TEXT("player hidden")); if (Tenant) Tenant->SetState(ETenantState::Hunt); QAStep = 100; QATime = 0.f; break;
	case 102:
		if (bCatch)
		{
			QAExpect(Night == 2 && Step == 0 && P && !P->IsHiding(), TEXT("CATCH branch: breathing was heard, night 2 reset"));
			UE_LOG(LogTemp, Log, TEXT("QAS: branch catch complete")); bQAStory = false; UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false); break;
		}
		QAExpect(Night == 2 && bHuntDone && P && P->IsHiding(), TEXT("SUCCESS branch: tenant retreated, player still hidden"));
		if (P) P->BreathReleased();
		QAUse("wardrobe"); break;
	case 103: QAUse("van"); QAExpect(Night == 3, TEXT("van advanced to night 3")); break;
	case 104: FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/HUD_Night3.png"), true, false); QAExpect(IsAvailable("door4b") && IsAvailable("van"), TEXT("night 3 offers both endings")); break;
	case 105: UE_LOG(LogTemp, Log, TEXT("QAS: branch success complete")); bQAStory = false; UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false); break;
	default: break;
	}
}

#undef LOCTEXT_NAMESPACE
