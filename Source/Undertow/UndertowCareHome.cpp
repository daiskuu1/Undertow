#include "UndertowCareHome.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Light.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UndertowCharacter.h"
#if !UE_BUILD_SHIPPING
#include "InputKeyEventArgs.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#endif

namespace
{
	const FName MarkerTags[] = { TEXT("UT_Care_Chart"), TEXT("UT_Care_Letter"),
		TEXT("UT_Care_Tape"), TEXT("UT_Care_Return"), TEXT("UT_Care_Garden"), TEXT("UT_Care_Ledger"),
		TEXT("UT_Care_EchoLedger"), TEXT("UT_Care_Manifest"), TEXT("UT_Care_ArchiveIndex"),
		TEXT("UT_Care_WrongFile"), TEXT("UT_Care_Parcel"), TEXT("UT_Care_Switchboard"), TEXT("UT_Care_CallDesk"),
		TEXT("UT_Care_PlantDiagram"), TEXT("UT_Care_FeedValve"), TEXT("UT_Care_DrainValve"), TEXT("UT_Care_ReturnValve"),
		TEXT("UT_Care_TreatmentRegister"), TEXT("UT_Care_LockerNotice"), TEXT("UT_Care_WrongLocker"), TEXT("UT_Care_Locker31"),
		TEXT("UT_Care_SignalLog"), TEXT("UT_Care_SignalLow"), TEXT("UT_Care_SignalHigh"), TEXT("UT_Care_SignalMid"),
		TEXT("UT_Care_LastLetter"), TEXT("UT_Care_Lighter"), TEXT("UT_Care_BreakerKey"),
		TEXT("UT_Care_BreakerDoor"), TEXT("UT_Care_Breaker"), TEXT("UT_Care_Lamp"), TEXT("UT_Care_ClosetKey"), TEXT("UT_Care_ClosetDoor"), TEXT("UT_Care_Piano"), TEXT("UT_Care_Fluid") };
	static_assert(UE_ARRAY_COUNT(MarkerTags) == static_cast<uint8>(ECareClue::Count));
	const FName StoryGateTags[] = { TEXT("UT_Care_GateLaundry"), TEXT("UT_Care_GateTherapy"),
		TEXT("UT_Care_GateGlasshouse"), TEXT("UT_Care_GateMemorial"), TEXT("UT_Care_GateEcho"),
		TEXT("UT_Care_GateHydroReturn"), TEXT("UT_Care_GateBreaker"), TEXT("UT_Care_GateCloset") };

	USoundBase* CareSound(const TCHAR* Name)
	{
		return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/Ambience/%s.%s"), Name, Name));
	}
#if !UE_BUILD_SHIPPING
	void CareScreenshot(const FString& Name)
	{
		const FString Evidence = FPaths::ProjectSavedDir() / TEXT("ProducerTools/CareHomeEvidence");
		IFileManager::Get().MakeDirectory(*Evidence, true);
		FScreenshotRequest::RequestScreenshot(Evidence / (FPaths::MakeValidFileName(Name) + TEXT(".png")), true, false);
	}

	FAutoConsoleCommand CareViewShot(TEXT("UndertowViewShot"),
		TEXT("Capture a development screenshot in Saved/ProducerTools/CareHomeEvidence."),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() == 1) CareScreenshot(Args[0]);
		}));
#endif
}

AUndertowCareClue::AUndertowCareClue()
{
	Focus = CreateDefaultSubobject<UBoxComponent>(TEXT("ReadTarget"));
	SetRootComponent(Focus);
	Focus->InitBoxExtent(FVector(17.f, 18.f, 13.f));
	Focus->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Focus->SetCollisionResponseToAllChannels(ECR_Ignore);
	Focus->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Focus->SetGenerateOverlapEvents(false);
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Focus);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, 18.f));
	Glow->SetIntensityUnits(ELightUnits::Lumens);
	Glow->SetIntensity(0.f);
	Glow->SetLightColor(FLinearColor(1.f, 0.78f, 0.45f));
	Glow->SetAttenuationRadius(140.f);
	Glow->SetSourceRadius(6.f);
	Glow->SetCastShadows(false);
	Glow->SetVisibility(false);
}

void AUndertowCareClue::SetGlow(float Amount)
{
	Glow->SetVisibility(Amount > 0.01f);
	Glow->SetIntensity(Amount * 60.f);
}

void AUndertowCareClue::Configure(ECareClue InClue)
{
	Clue = InClue;
	if (Clue == ECareClue::Return)
	{
		Focus->SetBoxExtent(FVector(28.f, 32.f, 34.f));
	}
}

FText AUndertowCareClue::GetInteractionText_Implementation() const
{
	switch (Clue)
	{
	case ECareClue::Chart: return NSLOCTEXT("CareHome", "Chart", "Przejrzyj kartę dyżuru");
	case ECareClue::Letter: return NSLOCTEXT("CareHome", "Letter", "Przeczytaj kartkę");
	case ECareClue::Tape: return NSLOCTEXT("CareHome", "Tape", "Podnieś kasetę");
	case ECareClue::Return: return NSLOCTEXT("CareHome", "Return", "Podejdź do fotela");
	case ECareClue::Garden: return NSLOCTEXT("CareHome", "Garden", "Przyjrzyj się tabliczce");
	case ECareClue::Ledger:
	case ECareClue::EchoLedger: return NSLOCTEXT("CareHome", "Ledger", "Otwórz księgę");
	case ECareClue::Parcel: return NSLOCTEXT("CareHome", "Parcel", "Otwórz teczkę B-31");
	case ECareClue::Switchboard: return NSLOCTEXT("CareHome", "Switchboard", "Podłącz linię z werandy");
	case ECareClue::CallDesk: return NSLOCTEXT("CareHome", "CallDesk", "Podnieś słuchawkę");
	case ECareClue::FeedValve: return NSLOCTEXT("CareHome", "FeedValve", "Otwórz dopływ");
	case ECareClue::DrainValve: return NSLOCTEXT("CareHome", "DrainValve", "Otwórz odpływ");
	case ECareClue::ReturnValve: return NSLOCTEXT("CareHome", "ReturnValve", "Otwórz powrót");
	case ECareClue::Locker31: return NSLOCTEXT("CareHome", "Locker31", "Otwórz szafkę 31");
	case ECareClue::WrongLocker: return NSLOCTEXT("CareHome", "WrongLocker", "Sprawdź szafkę");
	case ECareClue::SignalLow: return NSLOCTEXT("CareHome", "SignalLow", "Zagraj niski ton");
	case ECareClue::SignalHigh: return NSLOCTEXT("CareHome", "SignalHigh", "Zagraj wysoki ton");
	case ECareClue::SignalMid: return NSLOCTEXT("CareHome", "SignalMid", "Zagraj średni ton");
	case ECareClue::Lighter: return NSLOCTEXT("CareHome", "Lighter", "Weź zapalniczkę");
	case ECareClue::BreakerKey: return NSLOCTEXT("CareHome", "BreakerKey", "Wygrzeb klucz");
	case ECareClue::BreakerDoor: return NSLOCTEXT("CareHome", "BreakerDoor", "Spróbuj otworzyć drzwi");
	case ECareClue::Breaker: return NSLOCTEXT("CareHome", "Breaker", "Podnieś dźwignię");
	case ECareClue::Lamp: return NSLOCTEXT("CareHome", "Lamp", "Weź lampę naftową");
	case ECareClue::ClosetKey: return NSLOCTEXT("CareHome", "ClosetKey", "Zdejmij klucz z haczyka");
	case ECareClue::ClosetDoor: return NSLOCTEXT("CareHome", "ClosetDoor", "Otwórz schowek");
	case ECareClue::Piano: return NSLOCTEXT("CareHome", "Piano", "Zagraj na pianinie");
	case ECareClue::Fluid: return NSLOCTEXT("CareHome", "Fluid", "Wylej odrdzewiacz na styki");
	case ECareClue::Count: break;
	default: return NSLOCTEXT("CareHome", "StoryNote", "Przeczytaj");
	}
	return FText::GetEmpty();
}

bool AUndertowCareClue::CanInteract_Implementation(AUndertowCharacter* Player) const
{
	const AUndertowCareHome* Director = AUndertowCareHome::Get(this);
	return Player && Director && !Director->IsEnding() && !Director->AtOpening();
}

void AUndertowCareClue::Interact_Implementation(AUndertowCharacter* Player)
{
	if (AUndertowCareHome* Director = AUndertowCareHome::Get(this))
	{
		Director->Read(Clue);
	}
}

AUndertowCareHome::AUndertowCareHome()
{
	PrimaryActorTick.bCanEverTick = true;
}

AUndertowCareHome* AUndertowCareHome::Get(const UObject* Context)
{
	if (!Context || !Context->GetWorld()) return nullptr;
	for (TActorIterator<AUndertowCareHome> It(Context->GetWorld()); It; ++It) return *It;
	return nullptr;
}

void AUndertowCareHome::Open(const UObject* Context)
{
	UGameplayStatics::OpenLevel(Context, TEXT("/Game/Maps/L_CareHome"), true,
		TEXT("game=/Script/Undertow.UndertowGameMode"));
}

void AUndertowCareHome::BeginPlay()
{
	Super::BeginPlay();
#if !UE_BUILD_SHIPPING
	bSmokeTest = FParse::Param(FCommandLine::Get(), TEXT("UndertowCareSmoke"));
	FString Waypoints;
	FString FocusTag;
	if (FParse::Value(FCommandLine::Get(), TEXT("UndertowCareRoute="), Waypoints, false))
	{
		TArray<FString> Points;
		Waypoints.ParseIntoArray(Points, TEXT("|"));
		for (const FString& Point : Points)
		{
			TArray<FString> Fields;
			Point.ParseIntoArray(Fields, TEXT(","));
			if (Fields.Num() >= 2 && Fields[0].IsNumeric() && Fields[1].IsNumeric())
			{
				if (Fields.Num() == 3) WalkTestStops.Add(WalkTest.Num(), FName(*Fields[2]));
				WalkTest.Emplace(FCString::Atod(*Fields[0]), FCString::Atod(*Fields[1]), 0.0);
			}
		}
		FParse::Value(FCommandLine::Get(), TEXT("UndertowCareFocus="), FocusTag);
		WalkTestClue = FName(*FocusTag);
		FParse::Value(FCommandLine::Get(), TEXT("UndertowCareScreen="), WalkTestScreenshot);
		if (WalkTestScreenshot.IsEmpty()) WalkTestScreenshot = TEXT("CareHomeRoute");
	}
#endif
	DiscoverMarkers();
	if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		OpeningTransform = Player->GetActorTransform();
	}

	RoomAudio = NewObject<USoundAttenuation>(this);
	RoomAudio->Attenuation.bSpatialize = true;
	RoomAudio->Attenuation.AttenuationShapeExtents = FVector(170.f, 0.f, 0.f);
	RoomAudio->Attenuation.FalloffDistance = 1500.f;
	RoomAudio->Attenuation.bEnableOcclusion = true;
	RoomAudio->Attenuation.OcclusionVolumeAttenuation = 0.62f;
	RoomAudio->Attenuation.OcclusionLowPassFilterFrequency = 1450.f;
	RoomAudio->Attenuation.OcclusionInterpolationTime = 0.45f;
	Rain = UGameplayStatics::SpawnSound2D(this, CareSound(TEXT("S_Rain_Interior_Loop")), 0.20f, 1.f, 0.f, nullptr, false, false);
	Heart = UGameplayStatics::SpawnSound2D(this, CareSound(TEXT("S_Heartbeat")), 0.004f, 0.78f, 0.f, nullptr, false, false);
	Breath = UGameplayStatics::SpawnSound2D(this, CareSound(TEXT("S_Breath")), 0.003f, 0.9f, 0.f, nullptr, false, false);
	if (RadioSpot.IsValid())
	{
		USoundAttenuation* Hall = NewObject<USoundAttenuation>(this);
		Hall->Attenuation.bSpatialize = true;
		Hall->Attenuation.AttenuationShapeExtents = FVector(250.f, 0.f, 0.f);
		Hall->Attenuation.FalloffDistance = 4200.f;
		Hall->Attenuation.bEnableOcclusion = true;
		Hall->Attenuation.OcclusionVolumeAttenuation = 0.45f;
		Hall->Attenuation.OcclusionLowPassFilterFrequency = 900.f;
		Hall->Attenuation.bAttenuateWithLPF = true;
		Hall->Attenuation.LPFRadiusMin = 300.f;
		Hall->Attenuation.LPFRadiusMax = 3500.f;
		Hall->Attenuation.LPFFrequencyAtMax = 1200.f;
		if (USoundWave* W = Cast<USoundWave>(CareSound(TEXT("S_CareHome_RadioSong")))) W->bLooping = true;
		RadioSong = UGameplayStatics::SpawnSoundAtLocation(this, CareSound(TEXT("S_CareHome_RadioSong")),
			RadioSpot->GetActorLocation(), FRotator::ZeroRotator, 0.55f, 0.97f, 0.f, Hall, nullptr, false);
		if (RadioSong) RadioSong->Stop();
	}
	Knock = CareSound(TEXT("S_Pipe_Knock"));
	ChairCreak = CareSound(TEXT("S_Wardrobe_Creak"));
	Radio = CareSound(TEXT("S_Radio_Melody"));
	Footsteps = { CareSound(TEXT("S_Step_Concrete_01")), CareSound(TEXT("S_Step_Concrete_02")), CareSound(TEXT("S_Step_Concrete_03")) };
	bool bSkipIntro = FParse::Param(FCommandLine::Get(), TEXT("UndertowSkipIntro"));
#if !UE_BUILD_SHIPPING
	bSkipIntro |= bSmokeTest || (!WalkTest.IsEmpty() && !FParse::Param(FCommandLine::Get(), TEXT("UndertowTestIntro")));
#endif
	if (!bSkipIntro)
	{
		if (AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) BeginIntro(*P);
	}
}

void AUndertowCareHome::DiscoverMarkers()
{
	AActor* ClueMarkers[UE_ARRAY_COUNT(MarkerTags)]{};
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor->ActorHasTag(TEXT("UT_Care_Quiet"))) QuietPlaces.Add(Actor->GetActorLocation());
		if (Actor->ActorHasTag(TEXT("UT_Care_Cue"))) SoundLocations.Add(Actor->GetActorLocation());
		if (Actor->ActorHasTag(TEXT("UT_Care_ChairMorning"))) MorningMarker = Actor;
		if (Actor->ActorHasTag(TEXT("UT_Care_MorningTV"))) MorningTelevision = Actor;
		if (Actor->ActorHasTag(TEXT("UT_Care_Threshold"))) Threshold = Actor;
		if (Actor->ActorHasTag(TEXT("UT_Care_Radio"))) RadioSpot = Actor;
		if (Actor->ActorHasTag(TEXT("UT_Care_Photo"))) PhotoPieces.Add(Actor);
		if (ALight* NL = Cast<ALight>(Actor)) if (NL->ActorHasTag(TEXT("UT_Care_Natural")) && !NL->IsA<ADirectionalLight>())
			{ MoonLights.Add(NL->GetLightComponent()); MoonBase.Add(NL->GetLightComponent()->Intensity); }
		if (ADirectionalLight* DL = Cast<ADirectionalLight>(Actor)) if (!Actor->ActorHasTag(TEXT("UT_Care_DayOnly"))) Lightning = DL->GetLightComponent();
		if (Actor->ActorHasTag(TEXT("UT_Care_ThresholdExit"))) ThresholdExit = Actor;
		if (Actor->ActorHasTag(TEXT("UT_Care_DayOnly")))
		{
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
			if (ALight* Light = Cast<ALight>(Actor)) Light->GetLightComponent()->SetVisibility(false);
		}
		if (Actor->ActorHasTag(TEXT("UT_Care_Repeat")))
		{
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
			Repeats.Add(Actor);
		}
		if (Actor->ActorHasTag(TEXT("UT_Care_Alter"))) { Altered.Add(Actor); Swapped.Add(Actor); }
		if (Actor->ActorHasTag(TEXT("UT_Care_Repeat"))) Phantoms.Add(Actor);
		if (Actor->ActorHasTag(TEXT("UT_Care_Ghost")))
		{
			Ghosts.Add(Actor);
			Actor->SetActorHiddenInGame(true);
			if (UPointLightComponent* Rim = NewObject<UPointLightComponent>(Actor))
			{
				Rim->SetupAttachment(Actor->GetRootComponent());
				Rim->RegisterComponent();
				Rim->SetWorldLocation(Actor->GetActorLocation() + FVector(0.f, 0.f, 70.f));
				Rim->SetIntensityUnits(ELightUnits::Lumens);
				Rim->SetIntensity(0.8f);
				Rim->SetLightColor(FLinearColor(0.6f, 0.7f, 0.9f));
				Rim->SetAttenuationRadius(200.f);
				Rim->SetCastShadows(false);
			}
		}
		for (const FName GateTag : StoryGateTags)
		{
			if (Actor->ActorHasTag(GateTag)) StoryGates.Add(GateTag, Actor);
		}
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(MarkerTags); ++Index)
		{
			if (Actor->ActorHasTag(MarkerTags[Index]))
			{
				if (ClueMarkers[Index])
				{
					UE_LOG(LogTemp, Warning, TEXT("CareHome: duplicate marker %s"), *MarkerTags[Index].ToString());
				}
				else
				{
					ClueMarkers[Index] = Actor;
				}
			}
		}
	}
	bExpandedStory = ClueMarkers[static_cast<uint8>(ECareClue::Manifest)] != nullptr;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(MarkerTags); ++Index)
	{
		const AActor* Marker = ClueMarkers[Index];
		if (!Marker)
		{
			if (Index <= static_cast<int32>(ECareClue::Return)
				|| (bExpandedStory && Index >= static_cast<int32>(ECareClue::Manifest)))
			{
				UE_LOG(LogTemp, Warning, TEXT("CareHome: missing marker %s"), *MarkerTags[Index].ToString());
			}
			continue;
		}
		if (AUndertowCareClue* Target = GetWorld()->SpawnActor<AUndertowCareClue>(
			Marker->GetActorLocation(), Marker->GetActorRotation()))
		{
			Target->Configure(static_cast<ECareClue>(Index));
			ClueActors.Add(Target);
			UE_LOG(LogTemp, Display, TEXT("CareHome: marker %s at %s"),
				*MarkerTags[Index].ToString(), *Marker->GetActorLocation().ToCompactString());
		}
	}
}

void AUndertowCareHome::EndPlay(const EEndPlayReason::Type Reason)
{
	for (UAudioComponent* Component : {Rain.Get(), Heart.Get(), Breath.Get()})
	{
		if (IsValid(Component)) Component->Stop();
	}
	Super::EndPlay(Reason);
}

void AUndertowCareHome::Tick(float DeltaSeconds)
{
	{
		const FString Cur = GetObjective().ToString();
		if (Cur != LastObjective) { LastObjective = Cur; ObjectiveAt = QuietAge; }
	}
	Super::Tick(DeltaSeconds);
	if (bIntro)
	{
		UpdateIntro(DeltaSeconds);
		return;
	}
	QuietAge += DeltaSeconds;
	AUndertowCharacter* Player = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
#if !UE_BUILD_SHIPPING
	if (bSmokeTest && Player && !AtOpening() && QuietAge >= NextSmokeAction) TickSmokeTest(*Player);
	else if (!WalkTest.IsEmpty() && Player && !AtOpening()) TickWalkTest(*Player, DeltaSeconds);
#endif
	if (IsEnding())
	{
		UpdateEnding(DeltaSeconds);
		return;
	}

	if (!Player) return;
	if (AtOpening())
	{
		if (bWoke)
		{
			// On the floor: blink, breathe hard, look around, then push up.
			Player->SetCareCameraOffset(-105.f * (1.f - FMath::SmoothStep(5.f, 7.8f, QuietAge)));
			if (Breath) { Breath->SetVolumeMultiplier(0.7f); Breath->SetPitchMultiplier(1.95f); }
			if (Heart) { Heart->SetVolumeMultiplier(0.52f); Heart->SetPitchMultiplier(2.1f); }
		}
		else Player->SetCareCameraOffset(-39.f * (1.f - FMath::SmoothStep(0.55f, 2.6f, QuietAge)));
		return;
	}
	Player->SetCareCameraOffset(0.f);
	if (bWoke)
	{
		// Limp fades after waking; the body remembers again as the story closes in.
		const float Early = 1.f - FMath::SmoothStep(OpeningLen, OpeningLen + 105.f, QuietAge);
		const float Late = FMath::Clamp((StoryClues.Num() - 11) / 8.f, 0.f, 1.f) * 0.85f;
		Player->SetCareLimp(FMath::Max(Early, Late));
	}

	UpdatePressure(*Player, DeltaSeconds);
	UpdateAudio(*Player, DeltaSeconds);
	if (bWoke)
	{
		// Panic after waking: hyperventilating and a racing heart, easing back over ~80 s.
		const float Panic = FMath::Pow(1.f - FMath::Clamp(QuietAge / (OpeningLen + 80.f), 0.f, 1.f), 1.6f);
		if (Panic > 0.01f && Breath)
		{
			Breath->SetVolumeMultiplier(FMath::Max(0.1f, 0.25f + 0.45f * Panic));
			Breath->SetPitchMultiplier(1.f + 0.95f * Panic);
		}
		if (Panic > 0.01f && Heart)
		{
			Heart->SetVolumeMultiplier(FMath::Max(0.05f, 0.12f + 0.4f * Panic));
			Heart->SetPitchMultiplier(0.85f + 1.25f * Panic);
		}
	}
	MutateBehindPlayer(*Player);
	UpdateGhosts(*Player);
	UpdateEchoes(*Player);
	UpdateRadio(*Player);
	UpdateStorm(*Player, DeltaSeconds);
	UpdatePhotos(*Player);
	UpdateWrongness(*Player, DeltaSeconds);
	UpdateGlow();
	CrossThreshold(*Player);
}

#if !UE_BUILD_SHIPPING
void AUndertowCareHome::TickSmokeTest(AUndertowCharacter& Player)
{
	APlayerController* PC = Cast<APlayerController>(Player.GetController());
	if (!PC) return;
	const auto Input = [PC](const FKey& Key, EInputEvent Event)
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Event == IE_Pressed ? 1.f : 0.f));
	};
	NextSmokeAction = QuietAge + 0.65f;
	switch (SmokePhase++)
	{
	case 0:
		if (bIntroGame)
		{
			ReadStory(ECareClue::Lighter);
			CloseNote();
		}
		PC->SetControlRotation(FRotator(-3.f, -75.f, 0.f));
		SmokeStart = Player.GetActorLocation();
		Input(EKeys::W, IE_Pressed);
		break;
	case 1:
		Input(EKeys::W, IE_Released);
		UE_LOG(LogTemp, Display, TEXT("CareSmoke: Walk %s (%.1f cm)"),
			FVector::Dist2D(SmokeStart, Player.GetActorLocation()) > 60.f ? TEXT("PASS") : TEXT("FAIL"),
			FVector::Dist2D(SmokeStart, Player.GetActorLocation()));
		if (const UGameViewportClient* GV = GetWorld()->GetGameViewport())
		{
			UE_LOG(LogTemp, Display, TEXT("CareSmoke: Game-only mouse mode %s"),
				!PC->bShowMouseCursor && GV->GetMouseCaptureMode() == EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown
					? TEXT("PASS") : TEXT("FAIL"));
			if (GV->Viewport)
			{
				UE_LOG(LogTemp, Display, TEXT("CareSmoke: Native viewport focus=%d capture=%d"),
					GV->Viewport->HasFocus(), GV->Viewport->HasMouseCapture());
			}
		}
		PC->SetControlRotation(FRotator(-2.f, 77.f, 0.f));
		CareScreenshot(TEXT("CareHomeOpening"));
		Input(EKeys::F, IE_Pressed);
		break;
	case 2:
		Input(EKeys::F, IE_Released);
		UE_LOG(LogTemp, Display, TEXT("CareSmoke: Light %s"), Player.IsFlashlightLit() ? TEXT("PASS") : TEXT("FAIL"));
		CareScreenshot(TEXT("CareHomeLamp"));
		Input(EKeys::Q, IE_Pressed);
		break;
	case 3:
		UE_LOG(LogTemp, Display, TEXT("CareSmoke: Hold breath %s"),
			Player.IsCareHoldingBreath() && Player.GetBreathPercent() < 0.98f ? TEXT("PASS") : TEXT("FAIL"));
		Input(EKeys::Q, IE_Released);
		Read(ECareClue::Return);
		UE_LOG(LogTemp, Display, TEXT("CareSmoke: Ending guard %s"), !IsEnding() && HasNote() ? TEXT("PASS") : TEXT("FAIL"));
		CloseNote();
		Read(ECareClue::Chart);
		CareScreenshot(TEXT("CareHomeNote"));
		break;
	case 4:
		Input(EKeys::E, IE_Pressed);
		break;
	case 5:
		Input(EKeys::E, IE_Released);
		UE_LOG(LogTemp, Display, TEXT("CareSmoke: Close note %s"), !HasNote() ? TEXT("PASS") : TEXT("FAIL"));
		Read(ECareClue::Letter);
		CloseNote();
		Read(ECareClue::Tape);
		CloseNote();
		if (bExpandedStory)
		{
			Read(ECareClue::Return);
			UE_LOG(LogTemp, Display, TEXT("CareSmoke: Expanded ending guard %s"), !IsEnding() ? TEXT("PASS") : TEXT("FAIL"));
			CloseNote();
			const ECareClue Route[] = { ECareClue::Manifest, ECareClue::ArchiveIndex, ECareClue::Parcel,
				ECareClue::Switchboard, ECareClue::CallDesk, ECareClue::PlantDiagram, ECareClue::DrainValve,
				ECareClue::FeedValve, ECareClue::ReturnValve, ECareClue::TreatmentRegister, ECareClue::LockerNotice,
				ECareClue::Locker31, ECareClue::SignalLog, ECareClue::SignalLow, ECareClue::SignalHigh,
				ECareClue::SignalMid, ECareClue::LastLetter };
			for (ECareClue Clue : Route)
			{
				Read(Clue);
				CloseNote();
			}
		}
		Read(ECareClue::Return);
		NextSmokeAction = QuietAge + 9.5f;
		break;
	case 6:
		UE_LOG(LogTemp, Display, TEXT("CareSmoke: Reveal %s"), bMorningShown ? TEXT("PASS") : TEXT("FAIL"));
		CareScreenshot(TEXT("CareHomeMorning"));
		NextSmokeAction = QuietAge + 9.2f;
		break;
	case 7:
		UE_LOG(LogTemp, Display, TEXT("CareSmoke: Credits %s"), InCredits() ? TEXT("PASS") : TEXT("FAIL"));
		CareScreenshot(TEXT("CareHomeCredits"));
		break;
	default:
		UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
		break;
	}
}
void AUndertowCareHome::TickWalkTest(AUndertowCharacter& Player, float DeltaSeconds)
{
	APlayerController* PC = Cast<APlayerController>(Player.GetController());
	if (!PC) return;
	const auto Finish = [this, PC](bool bPass)
	{
		UE_LOG(LogTemp, Display, TEXT("CareRoute: %s (%d waypoints)"), bPass ? TEXT("PASS") : TEXT("FAIL"), WalkTestIndex);
		CareScreenshot(WalkTestScreenshot);
		WalkTest.Reset();
		FTimerHandle QuitDelay;
		GetWorldTimerManager().SetTimer(QuitDelay, FTimerDelegate::CreateWeakLambda(this, [this, PC]()
		{
			UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
		}), 1.f, false);
	};

	WalkTestSegmentAge += DeltaSeconds;
	if (IsEnding())
	{
		if (InCredits()) Finish(true);
		return;
	}
	if (WalkTestSegmentAge > 12.f || Player.GetActorLocation().Z < 20.f)
	{
		UE_LOG(LogTemp, Error, TEXT("CareRoute: blocked at segment %d near %s"),
			WalkTestIndex, *Player.GetActorLocation().ToCompactString());
		Finish(false);
		return;
	}

	if (!WalkTestPendingUse.IsNone())
	{
		if (!bWalkUsePressed)
		{
			for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
			{
				if (!It->ActorHasTag(WalkTestPendingUse)) continue;
				PC->SetControlRotation((It->GetActorLocation() - Player.GetCareCamera()->GetComponentLocation()).Rotation());
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Pressed, 1.f));
				bWalkUsePressed = true;
				return;
			}
			UE_LOG(LogTemp, Error, TEXT("CareRoute: missing %s"), *WalkTestPendingUse.ToString());
			Finish(false);
			return;
		}
		if (WalkTestSegmentAge < 0.55f) return;
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E, IE_Released, 0.f));
		if (WalkTestPendingUse == TEXT("UT_Care_Breaker") && bCableMenu)
		{
			ConnectCable(0, (CableOrder[0] + 1) % UE_ARRAY_COUNT(CableOrder));
			if (CableLinked[0])
			{
				Finish(false);
				return;
			}
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(CableOrder); ++Index)
			{
				ConnectCable(Index, CableOrder[Index]);
			}
			UE_LOG(LogTemp, Display, TEXT("CareRoute: %s wiring"), bCablesFixed ? TEXT("PASS") : TEXT("FAIL"));
		}
		const bool bUsed = HasNote()
			|| (WalkTestPendingUse == TEXT("UT_Care_Fluid") && StoryClues.Contains(ECareClue::Fluid));
		UE_LOG(LogTemp, Display, TEXT("CareRoute: %s interaction %s"), bUsed ? TEXT("PASS") : TEXT("FAIL"), *WalkTestPendingUse.ToString());
		if (!bUsed || (WalkTestPendingUse == TEXT("UT_Care_Return") && WalkTestStops.Num() >= 4))
		{
			Finish(false);
			return;
		}
		WalkTestPendingUse = NAME_None;
		bWalkUsePressed = false;
		WalkTestSegmentAge = 0.f;
		if (!WalkTest.IsValidIndex(WalkTestIndex))
		{
			Finish(true);
			return;
		}
		CloseNote();
		return;
	}

	if (!WalkTest.IsValidIndex(WalkTestIndex))
	{
		Finish(true);
		return;
	}
	const FVector Step = WalkTest[WalkTestIndex] - Player.GetActorLocation();
	if (Step.Size2D() < 23.f)
	{
		UE_LOG(LogTemp, Display, TEXT("CareRoute: reached %d at %s"), WalkTestIndex, *Player.GetActorLocation().ToCompactString());
		WalkTestPendingUse = WalkTestStops.FindRef(WalkTestIndex);
		++WalkTestIndex;
		if (!WalkTest.IsValidIndex(WalkTestIndex) && WalkTestPendingUse.IsNone()) WalkTestPendingUse = WalkTestClue;
		WalkTestSegmentAge = 0.f;
		Player.GetCharacterMovement()->StopMovementImmediately();
	}
	else
	{
		const FVector Desired = Step.GetSafeNormal2D();
		PC->SetControlRotation(Desired.Rotation());
		Player.AddMovementInput(Desired);
	}
}
#endif

void AUndertowCareHome::UpdatePressure(AUndertowCharacter& Player, float DeltaSeconds)
{
	const float Speed = Player.GetVelocity().Size2D();
	StillAge = Speed < 12.f && !HasNote() ? StillAge + DeltaSeconds : 0.f;
	const bool bQuietSpace = FVector::DistSquared(Player.GetActorLocation(), OpeningTransform.GetLocation()) < FMath::Square(290.f)
		|| QuietPlaces.ContainsByPredicate([&Player](const FVector& Point)
		{
			return FVector::DistSquared(Player.GetActorLocation(), Point) < FMath::Square(220.f);
		});
	const float Depth = FMath::Min(1.f, FVector::Dist2D(Player.GetActorLocation(), OpeningTransform.GetLocation()) / 6900.f);
	const float ClueCount = FMath::CountBits(uint32(ReadClues));
	const float Floor = 0.04f + 0.105f * ClueCount;
	const float Rest = FMath::SmoothStep(15.f, 45.f, StillAge);
	float Target = Floor + Depth * 0.21f + Noise * 0.49f + Rest * 0.18f;
	if (bQuietSpace) Target -= 0.13f;
	if (Player.IsCareHoldingBreath()) Target -= 0.24f;
	if (Player.IsFlashlightLit()) Target -= 0.045f;
	else Target += 0.12f;
	DarkAdapt = Player.IsFlashlightLit() ? FMath::Max(0.f, DarkAdapt - DeltaSeconds * 1.5f)
		: FMath::Min(1.f, DarkAdapt + DeltaSeconds / 40.f);
	const float Rate = Player.IsCareHoldingBreath() ? 0.45f : 0.10f;
	Pressure = FMath::FInterpTo(Pressure, FMath::Clamp(Target, Floor, 0.96f), DeltaSeconds, Rate);
	{	// Loose floorboards: fixed ~1-in-6 cells of a 250 cm grid creak underfoot; slight stress, long cooldown.
		const FVector Feet = Player.GetActorLocation() - FVector(0.f, 0.f, 88.f);
		const FIntPoint Cell(FMath::FloorToInt(Feet.X / 250.f), FMath::FloorToInt(Feet.Y / 250.f));
		if (Cell != LastBoardCell && Speed > 40.f)
		{
			LastBoardCell = Cell;
			const uint32 H = HashCombine(GetTypeHash(Cell.X * 7349), GetTypeHash(Cell.Y * 1931));
			if (H % 6 == 0 && QuietAge > NextBoardCreak)
			{
				NextBoardCreak = QuietAge + 6.f;
				const float Loud = FMath::GetMappedRangeValueClamped(FVector2D(60.f, 300.f), FVector2D(0.12f, 0.38f), Speed);
				UGameplayStatics::PlaySoundAtLocation(this, ChairCreak, Feet, Loud, FMath::FRandRange(0.45f, 0.6f));
				Pressure = FMath::Min(0.98f, Pressure + 0.025f);
					UE_LOG(LogTemp, Display, TEXT("CareHome: board creak at cell %d,%d"), Cell.X, Cell.Y);
			}
		}
#if !UE_BUILD_SHIPPING
			if (FParse::Param(FCommandLine::Get(), TEXT("UndertowWalk"))) Player.AddMovementInput(Player.GetActorForwardVector(), 1.f);
if (FParse::Param(FCommandLine::Get(), TEXT("UndertowSpin"))) if (APlayerController* SpinPC = UGameplayStatics::GetPlayerController(this, 0)) SpinPC->AddYawInput(DeltaSeconds * 25.f);
{ static bool bLetterDone = false; if (!bLetterDone && QuietAge > 2.f && FParse::Param(FCommandLine::Get(), TEXT("UndertowReadLetter"))) { bLetterDone = true; Read(ECareClue::Letter); CloseNote(); Read(ECareClue::Letter); } }
{ static bool bPhotosSet = false; int32 PN = 0; if (!bPhotosSet && FParse::Value(FCommandLine::Get(), TEXT("UndertowPhotos="), PN)) { bPhotosSet = true; PhotosFound = FMath::Clamp(PN, 0, 4); } }
#endif
	}
	{	// In-head layer (design 4.5 tier 3): mono ring + whisper bed, volume follows insanity.
		if (!HeadLoop) if (USoundBase* H = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Insanity/S_Insanity_Head.S_Insanity_Head")))
			HeadLoop = UGameplayStatics::SpawnSound2D(this, H, 0.f, 1.f, 0.f, nullptr, false, false);
		if (HeadLoop) HeadLoop->SetVolumeMultiplier(0.9f * FMath::SmoothStep(0.3f, 1.f, Insanity) * (Player.IsCareHoldingBreath() ? 0.15f : 1.f));
		if (!RoomLoop) if (USoundBase* R = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Ambience/S_RoomTone_Hum.S_RoomTone_Hum")))
			RoomLoop = UGameplayStatics::SpawnSound2D(this, R, 0.f, 1.f, 0.f, nullptr, false, false);
		if (RoomLoop) RoomLoop->SetVolumeMultiplier(0.14f * (1.f - 0.6f * Insanity) * (Player.IsCareHoldingBreath() ? 0.3f : 1.f));
		if (QuietAge > NextWheelRoll)
		{	// Distant wheelchair roll from somewhere you are not looking (positional, never seen).
			NextWheelRoll = QuietAge + FMath::FRandRange(50.f, 110.f);
			if (USoundBase* W = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Ambience/S_Distant_WheelRoll.S_Distant_WheelRoll")))
			{
				const FVector Away = (-Player.GetActorForwardVector()).RotateAngleAxis(FMath::FRandRange(-70.f, 70.f), FVector::UpVector);
				UGameplayStatics::PlaySoundAtLocation(this, W, Player.GetActorLocation() + Away * FMath::FRandRange(900.f, 1500.f), 0.5f, FMath::FRandRange(0.9f, 1.05f));
				UE_LOG(LogTemp, Display, TEXT("CareHome: distant wheel roll"));
			}
		}
		if (Insanity > 0.8f && QuietAge > NextWhisper)
		{	// Peak insanity: a breath right at one ear, hard left or right (headphones).
			NextWhisper = QuietAge + FMath::FRandRange(12.f, 25.f);
			if (USoundBase* B = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Ambience/S_Breath.S_Breath")))
			{
				const FVector Side = Player.GetActorRightVector() * (FMath::RandBool() ? 60.f : -60.f);
				UGameplayStatics::PlaySoundAtLocation(this, B, Player.GetActorLocation() + FVector(0.f, 0.f, 60.f) + Side, 0.35f, FMath::FRandRange(0.7f, 0.85f));
				UE_LOG(LogTemp, Display, TEXT("CareHome: ear whisper"));
			}
		}
	}
	// Overstress: above 0.82 stress, insanity climbs; below it, it drains very slowly.
	Insanity = FMath::Clamp(Insanity + (Pressure > 0.82f ? DeltaSeconds * 0.02f * (1.f + 4.f * (Pressure - 0.82f)) : -DeltaSeconds * 0.002f), 0.f, 1.f);
	{ const int32 Tier = FMath::Clamp(FMath::FloorToInt(Insanity * 4.f), 0, 3);
	  if (Tier > InsanityTier && Knock) { UGameplayStatics::PlaySound2D(this, Knock, 0.35f + 0.1f * Tier, 0.55f - 0.08f * Tier); UE_LOG(LogTemp, Display, TEXT("CareHome: insanity tier %d sting"), Tier); }
	  InsanityTier = Tier; }
	Noise = FMath::Clamp(Noise + (Speed > 170.f && Player.IsCareHurrying() ? DeltaSeconds * 0.15f : -DeltaSeconds * 0.036f), 0.f, 1.f);
	GlyphStrength = FMath::Max(0.f, GlyphStrength - DeltaSeconds * 10.f);
	const bool bRunning = Player.IsCareHurrying() && Speed > 170.f;
	RunAge = bRunning ? RunAge + DeltaSeconds : FMath::Max(0.f, RunAge - DeltaSeconds * 0.5f);
	if (RunAge > 4.f) Pressure = FMath::Min(0.98f, Pressure + DeltaSeconds * 0.05f);
	if (RunAge > 7.f)
	{
		RunAge = 0.f;
		ExhaustUntil = QuietAge + 9.f;
		Pressure = FMath::Min(0.98f, Pressure + 0.18f);
		ShockAt = QuietAge;
		BlinkUntil = QuietAge + 0.25f;
		UE_LOG(LogTemp, Display, TEXT("CareHome: exhausted from running"));
	}
	Exhaust = FMath::Clamp((ExhaustUntil - QuietAge) / 9.f, 0.f, 1.f);
	if (Exhaust > 0.f) Player.SetCareLimp(FMath::Max(Player.GetCareLimp(), 0.4f + 0.5f * Exhaust));

	UCameraComponent* Camera = Player.GetCareCamera();
	FPostProcessSettings& Settings = Camera->PostProcessSettings;
	const float Pulse = FMath::Pow(FMath::Max(0.f, FMath::Sin(QuietAge * (5.5f + Pressure * 4.f))), 5.f);
	const float Edge = FMath::SmoothStep(0.25f, 0.92f, Pressure);
	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = 0.23f + Edge * (0.50f + 0.16f * Pulse);
	Settings.bOverride_ColorSaturation = true;
	Settings.ColorSaturation = FVector4(1.f, 1.f - 0.18f * Edge, 1.f - 0.12f * Edge, 1.f - 0.49f * Edge);
	Settings.bOverride_SceneFringeIntensity = true;
	const float Shock = GetShock();
	Settings.SceneFringeIntensity = Edge * 0.42f + Shock * 2.2f;
	Settings.VignetteIntensity += Shock * 0.45f;
	Settings.ColorSaturation.W -= Shock * 0.35f;
	const float S = FMath::SmoothStep(0.2f, 0.95f, Pressure);
	Settings.VignetteIntensity += S * (0.55f + 0.35f * Pulse);
	Settings.SceneFringeIntensity += S * 3.5f;
	// Insanity layer: intense but beautiful — pulsing chromatic smear, colour bleeding toward bruise-red, grain, slow hue drift.
#if !UE_BUILD_SHIPPING
	{ float F = -1.f; if (FParse::Value(FCommandLine::Get(), TEXT("UndertowInsanity="), F)) Insanity = FMath::Clamp(F, 0.f, 1.f); }
#endif
	if (Insanity > 0.001f)
	{
		const float I = Insanity;
		const float Beat = FMath::Pow(FMath::Max(0.f, FMath::Sin(QuietAge * (4.f + 6.f * I))), 6.f);
		Settings.SceneFringeIntensity += I * (5.f + 8.f * Beat);
		Settings.bOverride_ColorGain = true;
		Settings.ColorGain = FVector4(1.f + 0.9f * I, 1.f - 0.45f * I, 1.f - 0.15f * I + 0.1f * I * FMath::Sin(QuietAge * 0.7f), 1.f);
		Settings.bOverride_ColorContrast = true;
		Settings.ColorContrast = FVector4(1.f, 1.f, 1.f, 1.f + 0.5f * I);
		Settings.ColorSaturation.W += 0.6f * I; // sick, oversaturated red bleed
		Settings.bOverride_FilmGrainIntensity = true;
		Settings.FilmGrainIntensity = 0.15f + 0.6f * I;
		Settings.VignetteIntensity += I * (0.6f + 0.7f * Beat);
		Settings.bOverride_BloomIntensity = true;
		Settings.BloomIntensity = 0.675f + 2.5f * I * Beat;
	}
	Settings.bOverride_AutoExposureMethod = true;
	Settings.AutoExposureMethod = AEM_Manual;
	Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Settings.AutoExposureApplyPhysicalCameraExposure = false;
	Settings.bOverride_AutoExposureBias = true;
	Settings.AutoExposureBias = -0.4f - 1.3f * S + 1.6f * DarkAdapt * (Player.IsFlashlightLit() ? 0.f : 1.f);
	Settings.AutoExposureBias += 0.9f * Insanity; // keep the room readable at peak insanity
	Settings.bOverride_DepthOfFieldFstop = true;
	Settings.DepthOfFieldFstop = FMath::Lerp(32.f, 1.2f, S);
	Settings.bOverride_DepthOfFieldFocalDistance = true;
	Settings.DepthOfFieldFocalDistance = 60.f;
	Settings.bOverride_DepthOfFieldVignetteSize = true;
	Settings.DepthOfFieldVignetteSize = FMath::Lerp(200.f, 55.f, S);
	Settings.bOverride_MotionBlurAmount = true;
	Settings.MotionBlurAmount = 0.3f + 1.45f * S;
	Dizzy += DeltaSeconds * (0.6f + 1.2f * S);
	Camera->SetFieldOfView(90.f + S * 4.f * FMath::Sin(Dizzy * 0.9f));
	if (AController* Ctrl = Player.GetController())
	{
		FRotator R = Ctrl->GetControlRotation();
		R.Roll = S * 3.f * FMath::Sin(Dizzy * 0.7f);
		R.Yaw += S * 0.06f * FMath::Sin(Dizzy * 1.3f);
		Ctrl->SetControlRotation(R);
	}
	Settings.DepthOfFieldFstop = FMath::Min(Settings.DepthOfFieldFstop, FMath::Lerp(32.f, 0.9f, DryEye));
	Settings.DepthOfFieldVignetteSize = FMath::Min(Settings.DepthOfFieldVignetteSize, FMath::Lerp(200.f, 20.f, DryEye));
	Settings.bOverride_BloomIntensity = true;
	Settings.BloomIntensity = 0.7f + 4.f * DryEye;
	Settings.ColorSaturation.W -= 0.3f * DryEye;
	const float Slowdown = FMath::SmoothStep(0.52f, 0.97f, Pressure);
	Player.SetCarePace(1.f - Slowdown * 0.29f);
}

bool AUndertowCareHome::OutOfSight(const AUndertowCharacter& Player, const FVector& Position) const
{
	const UCameraComponent* Camera = Player.GetCareCamera();
	const FVector ToPoint = Position - Camera->GetComponentLocation();
	return FVector::DotProduct(ToPoint.GetSafeNormal(), Camera->GetForwardVector()) < -0.10f;
}

void AUndertowCareHome::MutateBehindPlayer(const AUndertowCharacter& Player)
{
	if (ReadClues == 0) return;
	for (int32 i = Repeats.Num() - 1; i >= 0; --i)
	{
		AActor* Actor = Repeats[i].Get();
		if (Actor && FVector::DistSquared(Actor->GetActorLocation(), Player.GetActorLocation()) > FMath::Square(380.f)
			&& OutOfSight(Player, Actor->GetActorLocation()))
		{
			Actor->SetActorHiddenInGame(false);
			Repeats.RemoveAtSwap(i);
			return;
		}
	}
	if (Pressure < 0.46f && Insanity < 0.3f) return;
	for (int32 i = Altered.Num() - 1; i >= 0; --i)
	{
		AActor* Actor = Altered[i].Get();
		if (Actor && FVector::DistSquared(Actor->GetActorLocation(), Player.GetActorLocation()) > FMath::Square(450.f)
			&& OutOfSight(Player, Actor->GetActorLocation()))
		{
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
			Altered.RemoveAtSwap(i);
			return;
		}
	}
}

void AUndertowCareHome::PlayBuildingSound(USoundBase* Sound, const FVector& Position, float Volume, float Pitch)
{
	if (Sound) UGameplayStatics::PlaySoundAtLocation(this, Sound, Position, Volume, Pitch, 0.f, RoomAudio);
}

void AUndertowCareHome::CrossThreshold(AUndertowCharacter& Player)
{
	if (!Threshold.IsValid() || !ThresholdExit.IsValid() || HasNote() || !HasCompleteStory())
	{
		return;
	}
	const FVector Origin = Threshold->GetActorLocation();
	const FVector Travel = Player.GetVelocity().GetSafeNormal2D();
	if (FVector::DistSquared(Player.GetActorLocation(), Origin) > FMath::Square(70.f)
		|| FVector::DotProduct(Travel, Threshold->GetActorForwardVector()) < 0.5f)
	{
		return;
	}

	const FTransform Destination = ThresholdExit->GetActorTransform();
	const float YawDelta = FRotator::NormalizeAxis(Destination.Rotator().Yaw - Threshold->GetActorRotation().Yaw);
	AController* Controller = Player.GetController();
	if (!Controller) return;
	FRotator View = Controller->GetControlRotation();
	View.Yaw = FRotator::NormalizeAxis(View.Yaw + YawDelta);
	if (Player.TeleportTo(Destination.GetLocation(), FRotator(0.f, View.Yaw, 0.f)))
	{
		Controller->SetControlRotation(View);
		Player.GetCharacterMovement()->StopMovementImmediately();
		PlayBuildingSound(ChairCreak, Origin, 0.26f, 0.78f);
		BlinkUntil = QuietAge + 0.19f;
		GlyphStrength = 0.94f;
		Threshold.Reset();
		UE_LOG(LogTemp, Display, TEXT("CareHome: crossed the return threshold"));
	}
}

void AUndertowCareHome::UpdateAudio(const AUndertowCharacter& Player, float DeltaSeconds)
{
	const float Tension = FMath::SmoothStep(0.17f, 0.95f, Pressure);
	const float Held = Player.IsCareHoldingBreath() ? 0.12f : 1.f;
	if (Heart)
	{
		Heart->SetVolumeMultiplier(0.004f + Tension * 0.63f);
		Heart->SetPitchMultiplier(0.80f + 1.1f * Tension);
	}
	if (Breath) Breath->SetVolumeMultiplier(Held * (0.012f + FMath::Square(Tension) * 0.48f));
	if (Breath && Exhaust > 0.f)
	{
		Breath->SetVolumeMultiplier(FMath::Max(Breath->VolumeMultiplier, 0.65f * Exhaust));
		Breath->SetPitchMultiplier(1.f + 0.8f * Exhaust);
	}
	if (Rain)
	{
		Rain->SetVolumeMultiplier(0.20f - 0.11f * Tension);
		Rain->SetLowPassFilterEnabled(true);
		Rain->SetLowPassFilterFrequency(FMath::Lerp(15500.f, 900.f, FMath::SmoothStep(0.30f, 0.95f, Tension)));
	}

	CueIn -= DeltaSeconds;
	if (CueIn > 0.f || HasNote()) return;
	const FVector Behind = Player.GetActorLocation() - Player.GetCareCamera()->GetForwardVector() * 335.f;
	const FVector* Nearest = nullptr;
	for (const FVector& Point : SoundLocations)
	{
		const float Distance = FVector::DistSquared(Point, Player.GetActorLocation());
		if (Distance < FMath::Square(1400.f) && Distance > FMath::Square(185.f)
			&& OutOfSight(Player, Point) && (!Nearest || Distance < FVector::DistSquared(*Nearest, Player.GetActorLocation())))
		{
			Nearest = &Point;
		}
	}
	if (Pressure > 0.72f)
	{
		UGameplayStatics::PlaySound2D(this, ChairCreak, 0.11f, 0.64f);
		if (Rain) Rain->SetVolumeMultiplier(0.02f);
		if (Footsteps.Num()) UGameplayStatics::PlaySound2D(this, Footsteps[0], 0.3f, 0.6f);
		GlyphStrength = 0.92f;
	}
	else
	{
		PlayBuildingSound(Knock, Nearest ? *Nearest : Behind, 0.22f + 0.22f * Tension, 0.84f);
		if (Pressure > 0.6f)
		{
			for (int32 k = 0; k < 3; ++k)
				PlayBuildingSound(Footsteps.Num() ? Footsteps[k % Footsteps.Num()] : Knock,
					Player.GetActorLocation() + FRotator(0.f, k * 120.f + FMath::FRand() * 60.f, 0.f).Vector() * 520.f, 0.2f, 0.9f);
		}
		if (Pressure > 0.43f)
		{
			const FVector Side = Behind + Player.GetCareCamera()->GetRightVector() * 340.f;
			PlayBuildingSound(ChairCreak, Side, 0.18f, 0.77f);
		}
	}
	CueIn = FMath::FRandRange(18.f, 30.f) - Tension * 15.f;
}

void AUndertowCareHome::PlayerStep(const FVector& Location, bool bHurrying)
{
	if (AtOpening() || IsEnding() || Footsteps.IsEmpty()) return;
	const int32 Index = StepIndex++ % Footsteps.Num();
	const float Volume = bHurrying ? 0.43f : 0.26f;
	PlayBuildingSound(Footsteps[Index], Location, Volume, FMath::FRandRange(0.9f, 1.05f));
	if (Pressure > 0.4f)
	{
		const float P = FMath::SmoothStep(0.4f, 0.95f, Pressure);
		const bool bSync = FMath::FRand() < 0.3f;
		QueueEcho(Footsteps[Index], bSync ? 0.f : FMath::FRandRange(0.18f, 0.34f), Volume * (0.6f + 0.6f * P), FMath::FRandRange(0.86f, 0.96f), 280.f - 140.f * P);
		if (Pressure > 0.7f && FMath::FRand() < 0.5f)
			QueueEcho(Footsteps[(Index + 1) % Footsteps.Num()], 0.11f, Volume, 1.05f, 170.f);
	}
}

void AUndertowCareHome::SetNote(const TCHAR* Title, const TCHAR* Body)
{
	NoteTitle = FText::FromString(Title);
	FString Text(Body);
	// High insanity is a lens: lines from the real, intact care home bleed into what you read.
	if (Insanity > 0.5f)
	{
		static const TCHAR* Real[] = {
			TEXT("[ ...pan z trzydziestki jedynki znowu nie zjadł kolacji... ]"),
			TEXT("[ ...telewizor ściszony, żeby go nie budzić... ]"),
			TEXT("[ ...córka dzwoniła, przyjedzie w niedzielę... ]"),
			TEXT("[ ...ciśnienie niskie, oddech płytki. Obserwować... ]"),
			TEXT("[ ...siedzi w tym fotelu od rana. Nie chce się położyć... ]") };
		Text += TEXT("\n\n");
		Text += Real[FMath::RandRange(0, UE_ARRAY_COUNT(Real) - 1)];
	}
	NoteBody = FText::FromString(Text);
}

void AUndertowCareHome::CloseNote()
{
	NoteTitle = FText::GetEmpty();
	NoteBody = FText::GetEmpty();
}

void AUndertowCareHome::Read(ECareClue Clue)
{
	if (IsEnding()) return;
	if (Pressure > 0.5f) QueueEcho(Knock, FMath::FRandRange(1.5f, 3.2f), 0.26f, 0.8f, 950.f);
	if (Clue >= ECareClue::Manifest)
	{
		ReadStory(Clue);
		return;
	}
	if (Clue == ECareClue::Return)
	{
		if (!HasCompleteStory())
		{
			const TCHAR* Unread = !(ReadClues & 1) ? TEXT("Z dyżurki dobiega szelest przewracanej kartki.")
				: !(ReadClues & 2) ? TEXT("Na szafce w pokoju 31 leży pocztówka.")
				: !(ReadClues & 4) ? TEXT("Z zaplecza jadalni dobiega szum taśmy.")
				: TEXT("Na podłokietniku zostało miejsce na kopertę. Przypominasz sobie oszklone drzwi za ogrodem.");
			SetNote(TEXT("Znowu ten sam fotel"), Unread);
			return;
		}
		CloseNote();
		EndingAge = 0.f;
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			PC->SetIgnoreMoveInput(true);
			PC->SetIgnoreLookInput(true);
			if (AUndertowCharacter* Player = Cast<AUndertowCharacter>(PC->GetPawn()))
			{
				Player->GetCharacterMovement()->StopMovementImmediately();
			}
		}
		UE_LOG(LogTemp, Display, TEXT("CareHome: beginning ending"));
		return;
	}

	if (Clue == ECareClue::Garden)
	{
		SetNote(TEXT("Weranda"), TEXT("Przystań, 1931 r.\nPrzy silnym wietrze nie otwierać okien od morza."));
		return;
	}
	if (Clue == ECareClue::Ledger)
	{
		SetNote(TEXT("Księga odwiedzin"), TEXT("Niedziela, 14:00 — pokój 31.\nPodpis gościa: ............................"));
		return;
	}
	if (Clue == ECareClue::EchoLedger)
	{
		SetNote(TEXT("Księga odwiedzin"), TEXT("Poniedziałek, 06:15 — pokój 31.\nPodpis gościa: tym razem też nikt."));
		return;
	}

	const uint8 Bit = 1u << static_cast<uint8>(Clue);
	const bool bReadBefore = (ReadClues & Bit) != 0;
	ReadClues |= Bit;
	switch (Clue)
	{
	case ECareClue::Chart:
		SetNote(TEXT("Karta dyżuru"), bReadBefore && ReadClues != 1
			? TEXT("02:00\nObchód. Na werandzie cicho.\n31 — wciąż przy oknie.")
			: bExpandedStory
				? TEXT("21:40. Pokój 31 — leki podane. Przesadzić do fotela przy trzecim oknie.\n\nDla nocnej zmiany: za holem stoi wózek z przesyłkami. Koperta dla 31 wróciła z dyżurki bez podpisu.")
				: TEXT("21:40\n31 — leki podane.\nPrzesadzić do fotela przy trzecim oknie."));
		break;
	case ECareClue::Letter:
		SetNote(TEXT("Kartka z pokoju 31"), bReadBefore
			? TEXT("Tato, przyjechałam w niedzielę.\nTermos postawiłam obok fotela. Nie odwróciłeś się od okna.\nK.")
			: TEXT("Tato, przyjadę w niedzielę.\nWezmę termos, ten granatowy. Nie siedź cały dzień przy oknie.\nK."));
		break;
	case ECareClue::Tape:
		SetNote(TEXT("Strona B"), bExpandedStory
			? TEXT("— Jeśli nie przyjdę do pokoju, poszukaj mnie za szkłem. Pamiętasz, jak dzwoniłam do domu? Trzy razy.\n\nTaśma przeskakuje. W tle słychać kółka wózka i odległy telewizor.")
			: TEXT("Jest niedziela. W tle szumi morze i gra telewizor.\nKtoś zaczyna mówić, po czym ścisza głos."));
		UGameplayStatics::PlaySound2D(this, Radio, 0.17f, 0.87f);
		break;
	default: break;
	}
	if (!bReadBefore)
	{
		Pressure = FMath::Min(0.98f, Pressure + 0.12f);
		StoryBeat();
		CueIn = FMath::Min(CueIn, 4.f + 5.f * (1.f - Pressure));
		UE_LOG(LogTemp, Display, TEXT("CareHome: clue %d read"), static_cast<int32>(Clue));
	}
}

void AUndertowCareHome::UpdateEnding(float DeltaSeconds)
{
	const float Before = EndingAge;
	EndingAge += DeltaSeconds;
	if (Before < 10.25f && EndingAge >= 10.25f)
	{
		PlayBuildingSound(CareSound(TEXT("S_CareHome_NurseGoodMorning")), MorningVoiceOrigin, 0.83f);
	}
	if (Before < 13.9f && EndingAge >= 13.9f)
	{
		PlayBuildingSound(CareSound(TEXT("S_CareHome_NurseCheck")), MorningVoiceOrigin, 0.87f);
	}
	if (!bMorningShown)
	{
		GlyphStrength = 0.f;
		if (Heart)
		{
			Heart->SetVolumeMultiplier(FMath::Lerp(0.34f, 0.73f, FMath::Clamp(EndingAge / 3.f, 0.f, 1.f)));
			Heart->SetPitchMultiplier(1.37f - 0.55f * FMath::SmoothStep(3.f, 5.f, EndingAge));
		}
		if (Breath) Breath->SetVolumeMultiplier(0.28f * (1.f - FMath::SmoothStep(2.f, 5.f, EndingAge)));
		if (EndingAge >= 5.2f) RevealMorning();
	}
}

void AUndertowCareHome::RevealMorning()
{
	bMorningShown = true;
	for (UAudioComponent* Component : {Rain.Get(), Heart.Get(), Breath.Get()})
	{
		if (IsValid(Component)) Component->Stop();
	}

	FTransform View = OpeningTransform;
	View.AddToTranslation(FVector(0, 0, 22.f));
	View.SetRotation(FRotator(2.f, 83.f, 0.f).Quaternion());
	if (MorningMarker.IsValid()) View = MorningMarker->GetActorTransform();
	const FVector Origin = View.GetLocation();
	ReplaceNightSurfaces(Origin);
	MorningVoiceOrigin = Origin + View.GetRotation().GetAxisX() * 190.f - View.GetRotation().GetAxisY() * 105.f;
	TArray<ALight*> NightLights;
	for (TActorIterator<ALight> It(GetWorld()); It; ++It)
	{
		ALight* Light = *It;
		if ((Light->IsA<ADirectionalLight>() && !Light->ActorHasTag(TEXT("UT_Care_DayOnly")))
			|| Light->ActorHasTag(TEXT("UT_Care_NightOnly"))
			|| (FVector::Dist2D(Light->GetActorLocation(), Origin) < 1200.f && !Light->ActorHasTag(TEXT("UT_Care_DayOnly"))))
		{
			NightLights.Add(Light);
		}
	}
	for (ALight* Light : NightLights)
	{
		Light->SetActorHiddenInGame(true);
		Light->GetLightComponent()->SetVisibility(false);
	}
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor->ActorHasTag(TEXT("UT_Care_DayOnly")))
		{
			Actor->SetActorHiddenInGame(false);
			if (ALight* Light = Cast<ALight>(Actor)) Light->GetLightComponent()->SetVisibility(true);
		}
		else if (Actor->ActorHasTag(TEXT("UT_Care_NightOnly")))
		{
			Actor->SetActorHiddenInGame(true);
		}
	}

	if (ADirectionalLight* Day = GetWorld()->SpawnActor<ADirectionalLight>(Origin, FRotator(-26.f, -78.f, 0.f)))
	{
		ULightComponent* Sun = Day->GetLightComponent();
		Sun->SetMobility(EComponentMobility::Movable);
		Sun->SetIntensity(2.1f);
		Sun->SetLightColor(FLinearColor(1.f, 0.83f, 0.65f));
	}
	if (APointLight* Fill = GetWorld()->SpawnActor<APointLight>(Origin + FVector(80.f, -240.f, 165.f), FRotator::ZeroRotator))
	{
		UPointLightComponent* Light = Fill->PointLightComponent;
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(1100.f);
		Light->SetLightColor(FLinearColor(0.87f, 0.92f, 1.f));
		Light->SetAttenuationRadius(1150.f);
		Light->SetCastShadows(false);
	}
	if (ACameraActor* Cam = GetWorld()->SpawnActor<ACameraActor>(Origin, View.Rotator()))
	{
		UCameraComponent* Camera = Cam->GetCameraComponent();
		Camera->SetFieldOfView(72.f);
		FPostProcessSettings& Exposure = Camera->PostProcessSettings;
		Exposure.bOverride_AutoExposureMethod = true;
		Exposure.AutoExposureMethod = AEM_Manual;
		Exposure.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		Exposure.AutoExposureApplyPhysicalCameraExposure = false;
		Exposure.bOverride_AutoExposureBias = true;
		Exposure.AutoExposureBias = -1.20f;
		Exposure.bOverride_VignetteIntensity = true;
		Exposure.VignetteIntensity = 0.19f;
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) PC->SetViewTarget(Cam);
	}
	const FVector Television = MorningTelevision.IsValid()
		? MorningTelevision->GetActorLocation() : Origin + FVector(570.f, -220.f, 30.f);
	PlayBuildingSound(CareSound(TEXT("S_CareHome_TVBulletin")), Television, 0.36f, 0.97f);
	UE_LOG(LogTemp, Display, TEXT("CareHome: morning reveal"));
}

void AUndertowCareHome::ReplaceNightSurfaces(const FVector& Origin)
{
	UMaterialInterface* Sky = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/CareHome/Morning/M_CareDawnSky.M_CareDawnSky"));
	UMaterialInterface* Sea = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/CareHome/Morning/M_CareDawnSea.M_CareDawnSea"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/CareHome/Materials/MI_CH_painted_plaster_wall.MI_CH_painted_plaster_wall"));

	const FName NightSky(TEXT("M_CH_NightSky"));
	const FName NightSea(TEXT("MI_CH_NightSea"));
	const FName Moon(TEXT("M_CH_Moon"));
	const FName RoughWall(TEXT("MI_CH_worn_plaster_wall"));
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
		if (!Mesh || It->ActorHasTag(TEXT("UT_Care_DayOnly")) || It->ActorHasTag(TEXT("UT_Care_NightOnly"))) continue;

		const bool bNearChair = FVector::Dist2D(It->GetActorLocation(), Origin) < 1260.f;
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			const UMaterialInterface* Material = Mesh->GetMaterial(Slot);
			if (!Material) continue;
			const FName Name = Material->GetFName();
			if (Name == NightSky && Sky) Mesh->SetMaterial(Slot, Sky);
			else if (Name == NightSea && Sea) Mesh->SetMaterial(Slot, Sea);
			else if (Name == Moon) Mesh->SetVisibility(false);
			else if (Name == RoughWall && bNearChair && Paint) Mesh->SetMaterial(Slot, Paint);
		}
	}
}

float AUndertowCareHome::GetBlackout() const
{
	if (bIntro) return 1.f - FMath::SmoothStep(0.2f, 2.f, IntroAge);
	if (bWoke && AtOpening())
	{
		float B = 1.f - FMath::SmoothStep(0.2f, 1.6f, QuietAge);
		for (const float At : {2.5f, 3.7f, 4.35f}) B = FMath::Max(B, FMath::Exp(-FMath::Square((QuietAge - At) / 0.09f)));
		return B;
	}
	if (AtOpening()) return 1.f - FMath::SmoothStep(0.2f, 1.8f, QuietAge);
	if (!IsEnding()) return FMath::Clamp((BlinkUntil - QuietAge) / 0.19f, 0.f, 1.f) * 0.72f;
	if (EndingAge < 6.f) return FMath::SmoothStep(1.f, 4.65f, EndingAge);
	if (EndingAge < 9.f) return 1.f - FMath::SmoothStep(6.f, 8.3f, EndingAge);
	return FMath::SmoothStep(15.f, 17.8f, EndingAge);
}

FText AUndertowCareHome::GetMorningLine() const
{
	if (EndingAge >= 9.f && EndingAge < 10.2f) return NSLOCTEXT("CareHome", "MorningTime", "06:15");
	if (EndingAge >= 10.25f && EndingAge < 13.8f) return NSLOCTEXT("CareHome", "MorningNurse", "Dzień dobry. Odsłonię panu okno.");
	if (EndingAge >= 13.9f && EndingAge < 15.85f) return NSLOCTEXT("CareHome", "MorningRepeat", "Proszę pana?");
	return FText::GetEmpty();
}

void AUndertowCareHome::StoryBeat()
{
	ShockAt = QuietAge;
	BlinkUntil = QuietAge + 0.19f;
	GlyphStrength = 0.9f;
}

FText AUndertowCareHome::GetObjective() const
{
	const TCHAR* O = TEXT("Wróć do fotela, w którym się obudziłeś");
	switch (GetCurrentTarget())
	{
	case ECareClue::Lighter: O = TEXT("Weź zapalniczkę ze stolika obok miejsca, gdzie się obudziłeś"); break;
	case ECareClue::BreakerKey: O = TEXT("Znajdź klucz zakopany w donicy na werandzie"); break;
	case ECareClue::BreakerDoor: O = TEXT("Otwórz drzwi rozdzielni na końcu holu wejściowego"); break;
	case ECareClue::Fluid: O = TEXT("Weź odrdzewiacz ze skrzynki i wylej go na skorodowane styki"); break;
	case ECareClue::Breaker: O = bCablesFixed ? TEXT("Podnieś dźwignię w rozdzielni, żeby przywrócić prąd")
		: TEXT("Napraw przerwane przewody w rozdzielnicy"); break;
	case ECareClue::Piano: O = TEXT("Ktoś gra w świetlicy. Podejdź do pianina"); break;
	case ECareClue::Chart: O = TEXT("Przeczytaj kartę dyżuru w dyżurce pielęgniarek"); break;
	case ECareClue::Letter: O = TEXT("Przeczytaj kartkę w pokoju 31"); break;
	case ECareClue::Tape: O = TEXT("Odsłuchaj kasetę na zapleczu jadalni"); break;
	case ECareClue::Manifest: O = TEXT("Sprawdź kartę zwrotów przy wózku z przesyłkami"); break;
	case ECareClue::ArchiveIndex: O = TEXT("Przeczytaj spis przesyłek na biurku w archiwum"); break;
	case ECareClue::Parcel: O = TEXT("Otwórz teczkę B-31 w archiwum"); break;
	case ECareClue::Switchboard: O = TEXT("Przełóż przewód na łącznicy do gniazda W"); break;
	case ECareClue::CallDesk: O = TEXT("Podnieś słuchawkę telefonu"); break;
	case ECareClue::PlantDiagram: O = TEXT("Zejdź do pralni i przeczytaj instrukcję"); break;
	case ECareClue::DrainValve: O = TEXT("Otwórz odpływ przy kracie"); break;
	case ECareClue::FeedValve: O = TEXT("Otwórz dopływ za suszarnią"); break;
	case ECareClue::ReturnValve: O = TEXT("Otwórz powrót przy drzwiach hydroterapii"); break;
	case ECareClue::TreatmentRegister: O = TEXT("Przeczytaj zeszyt zabiegów w hydroterapii"); break;
	case ECareClue::LockerNotice: O = TEXT("Przeczytaj kartę szafek"); break;
	case ECareClue::Locker31: O = TEXT("Otwórz szafkę 31"); break;
	case ECareClue::SignalLog: O = TEXT("Przejdź przez nocny ogród do szklarni"); break;
	case ECareClue::SignalLow: O = TEXT("Zagraj niski ton"); break;
	case ECareClue::SignalHigh: O = TEXT("Zagraj wysoki ton"); break;
	case ECareClue::SignalMid: O = TEXT("Zagraj średni ton"); break;
	case ECareClue::LastLetter: O = TEXT("Przeczytaj drugą stronę kartki w szklarni"); break;
	default: break;
	}
	return FText::FromString(O);
}

void AUndertowCareHome::BeginIntro(AUndertowCharacter& Player)
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* A = *It;
		if (A->ActorHasTag(TEXT("UT_Care_IntroSeat"))) IntroSeat = A;
		if (A->ActorHasTag(TEXT("UT_Care_IntroChair"))) IntroChair = A;
		if (A->ActorHasTag(TEXT("UT_Care_IntroBeam"))) IntroBeam = A;
		if (A->ActorHasTag(TEXT("UT_Care_IntroNurse"))) { IntroNurse.Add(A); IntroNurseStart.Add(A->GetActorTransform()); }
	}
	if (!IntroSeat.IsValid() || !IntroChair.IsValid()) return;
	bIntro = true;
	bIntroGame = true;
	bPower = false;
	IntroAge = 0.f;
	IntroChairStart = IntroChair->GetActorTransform();
	Player.SetActorEnableCollision(false);
	Player.GetCharacterMovement()->DisableMovement();
	Player.SetActorLocation(IntroSeat->GetActorLocation() - FVector(0.f, 0.f, 20.f));
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetIgnoreLookInput(true);
		PC->SetControlRotation(FRotator(-4.f, 180.f, 0.f));
	}
	if (Rain) Rain->SetVolumeMultiplier(0.02f);
	UE_LOG(LogTemp, Display, TEXT("CareHome: intro begins"));
}

void AUndertowCareHome::UpdateIntro(float DeltaSeconds)
{
	const float Before = IntroAge;
	IntroAge += DeltaSeconds;
	const float T = IntroAge;
	AUndertowCharacter* Player = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);

	// The nurse slowly turns the chair from the door to the window, then leaves.
	const float Turn = FMath::SmoothStep(2.5f, 10.f, T) * 180.f;
	const FVector Pivot = IntroChairStart.GetLocation();
	if (IntroChair.IsValid()) IntroChair->SetActorRotation(IntroChairStart.Rotator() + FRotator(0.f, Turn, 0.f));
	const FVector Door = Pivot + FVector(-330.f, 0.f, 0.f);
	const float Leave = FMath::SmoothStep(11.f, 15.f, T);
	for (int32 i = 0; i < IntroNurse.Num(); ++i)
	{
		if (!IntroNurse[i]) continue;
		const FTransform& S = IntroNurseStart[i];
		FVector P = Pivot + (S.GetLocation() - Pivot).RotateAngleAxis(Turn, FVector::UpVector);
		P.X = FMath::Lerp(P.X, Door.X, Leave);
		P.Y = FMath::Lerp(P.Y, Door.Y + (P.Y - Pivot.Y), Leave);
		IntroNurse[i]->SetActorLocationAndRotation(P, S.Rotator() + FRotator(0.f, Turn, 0.f));
		IntroNurse[i]->SetActorHiddenInGame(true);
	}
	if (Before < 2.3f && T >= 2.3f && Footsteps.Num()) PlayBuildingSound(Footsteps[0], Pivot + FVector(120.f, 0.f, 0.f), 0.35f, 1.1f);
	if (Before < 13.f && T >= 13.f && Footsteps.Num() > 1) PlayBuildingSound(Footsteps[1], Pivot + FVector(-150.f, 0.f, 0.f), 0.3f, 1.1f);
	if (Before < 15.2f && T >= 15.2f) PlayBuildingSound(ChairCreak, Door, 0.5f, 0.7f);
	if (PC) PC->SetControlRotation(FRotator(-4.f + 3.f * FMath::SmoothStep(14.f, 24.f, T), 180.f + Turn + 2.f * FMath::Sin(T * 0.4f), 0.f));

	// The light creeps in; breathing gets heavier until the white swallows everything.
	const float Creep = FMath::SmoothStep(13.f, 25.f, T);
	if (ALight* Beam = Cast<ALight>(IntroBeam.Get())) Beam->GetLightComponent()->SetIntensity(800.f + Creep * Creep * 60000.f);
	if (Player)
	{
		FPostProcessSettings& PP = Player->GetCareCamera()->PostProcessSettings;
		PP.bOverride_AutoExposureBias = true;
		PP.AutoExposureBias = Creep * 4.f;
		PP.bOverride_BloomIntensity = true;
		PP.BloomIntensity = 0.6f + Creep * 6.f;
		PP.bOverride_VignetteIntensity = true;
		PP.VignetteIntensity = 0.2f + Creep * 0.35f;
	}
	const float Pant = FMath::SmoothStep(12.f, 24.f, T);
	if (Breath) { Breath->SetVolumeMultiplier(0.03f + 0.6f * Pant); Breath->SetPitchMultiplier(0.9f + 0.28f * Pant); }
	if (Heart) { Heart->SetVolumeMultiplier(0.02f + 0.45f * Pant); Heart->SetPitchMultiplier(0.8f + 0.55f * Pant); }
	if (T >= 26.5f) EndIntro();
}

void AUndertowCareHome::EndIntro()
{
	bIntro = false;
	bWoke = true;
	QuietAge = 0.f;
	OpeningLen = 8.f;
	Pressure = 0.55f;
	CutPower();
	if (ALight* Beam = Cast<ALight>(IntroBeam.Get())) Beam->GetLightComponent()->SetIntensity(0.f);
	if (Rain) Rain->SetVolumeMultiplier(0.2f);
	if (AUndertowCharacter* Player = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Player->SetActorLocationAndRotation(OpeningTransform.GetLocation(), FRotator(0.f, OpeningTransform.Rotator().Yaw, 0.f));
		Player->SetActorEnableCollision(true);
		Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		Player->SetCareLimp(1.f);
		FPostProcessSettings& PP = Player->GetCareCamera()->PostProcessSettings;
		PP.bOverride_AutoExposureBias = false;
		PP.bOverride_AutoExposureMethod = false;
		PP.bOverride_AutoExposureApplyPhysicalCameraExposure = false;
		PP.bOverride_BloomIntensity = false;
	}
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetIgnoreLookInput(false);
		PC->SetControlRotation(FRotator(-55.f, OpeningTransform.Rotator().Yaw, 0.f));
	}
	UE_LOG(LogTemp, Display, TEXT("CareHome: intro ends, waking on the floor"));
}

void AUndertowCareHome::CutPower()
{
	DarkLights.Reset();
	for (TActorIterator<ALight> It(GetWorld()); It; ++It)
	{
		ALight* L = *It;
		if (L->ActorHasTag(TEXT("UT_Care_Intro")) || L->ActorHasTag(TEXT("UT_Care_DayOnly"))
			|| L->ActorHasTag(TEXT("UT_Care_Natural")) || L->IsA<ADirectionalLight>()) continue;
		ULightComponent* C = L->GetLightComponent();
		if (C && C->IsVisible())
		{
			C->SetVisibility(false);
			DarkLights.Add(C);
		}
	}
	bPower = false;
	UE_LOG(LogTemp, Display, TEXT("CareHome: power cut (%d lights)"), DarkLights.Num());
}

void AUndertowCareHome::RestorePower()
{
	if (bPower) return;
	bPower = true;
	for (const TWeakObjectPtr<ULightComponent>& C : DarkLights)
	{
		if (C.IsValid()) C->SetVisibility(true);
	}
	DarkLights.Reset();
	ShockAt = QuietAge;
	BlinkUntil = QuietAge + 0.35f;
	UE_LOG(LogTemp, Display, TEXT("CareHome: power restored"));
}

void AUndertowCareHome::HideProp(FName Tag)
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag))
		{
			It->SetActorHiddenInGame(true);
			It->SetActorEnableCollision(false);
		}
	}
}

void AUndertowCareHome::UpdateGhosts(const AUndertowCharacter& Player)
{
	// Rare residents: one at a time, chosen by chance, only placed where you are NOT looking.
	// Vanishes the moment it enters your central view or after a few seconds. Long cooldown.
	const UCameraComponent* Cam = Player.GetCareCamera();
	auto ViewDot = [Cam](const AActor* A)
	{
		const FVector To = (A->GetActorLocation() - Cam->GetComponentLocation());
		return FVector::DotProduct(To.GetSafeNormal(), Cam->GetForwardVector());
	};
	if (Ghosts.IsValidIndex(ActiveGhost))
	{
		AActor* A = Ghosts[ActiveGhost].Get();
		if (!A || ViewDot(A) > 0.82f || QuietAge > GhostUntil)
		{
			if (A) A->SetActorHiddenInGame(true);
			if (A && ViewDot(A) > 0.82f) Pressure = FMath::Min(0.98f, Pressure + 0.06f); // you almost saw it
				UE_LOG(LogTemp, Display, TEXT("CareHome: ghost hidden (%s)"), (A && ViewDot(A) > 0.82f) ? TEXT("looked at") : TEXT("timeout"));
			ActiveGhost = -1;
			NextGhostRoll = QuietAge + FMath::FRandRange(45.f, 90.f);
		}
		return;
	}
	for (const TWeakObjectPtr<AActor>& G : Ghosts) if (AActor* A = G.Get()) A->SetActorHiddenInGame(true);
	if (QuietAge < NextGhostRoll) return;
	NextGhostRoll = QuietAge + 4.f;
	const float Chance = 0.08f + 0.35f * FMath::SmoothStep(0.4f, 0.9f, Pressure) + 0.4f * Insanity;
	if (FMath::FRand() > Chance) return;
	TArray<int32> Ok;
	for (int32 i = 0; i < Ghosts.Num(); ++i)
		if (const AActor* A = Ghosts[i].Get())
		{
			const float D = FVector::Dist(A->GetActorLocation(), Cam->GetComponentLocation());
			if (D > 300.f && D < 1600.f && ViewDot(A) < 0.45f) Ok.Add(i);
		}
	if (!Ok.Num()) return;
	ActiveGhost = Ok[FMath::RandRange(0, Ok.Num() - 1)];
	GhostUntil = QuietAge + FMath::FRandRange(3.f, 6.f);
	Ghosts[ActiveGhost]->SetActorHiddenInGame(false);
	UE_LOG(LogTemp, Display, TEXT("CareHome: ghost %d shown (view dot %.2f)"), ActiveGhost, ViewDot(Ghosts[ActiveGhost].Get()));
}

ECareClue AUndertowCareHome::GetCurrentTarget() const
{
	const auto Has = [this](ECareClue C) { return StoryClues.Contains(C); };
	if (bIntroGame && !bPower)
	{
		if (!Has(ECareClue::Lighter)) return ECareClue::Lighter;
		if (!Has(ECareClue::BreakerKey)) return ECareClue::BreakerKey;
		if (!Has(ECareClue::BreakerDoor)) return ECareClue::BreakerDoor;
		if (!Has(ECareClue::Fluid)) return ECareClue::Fluid;
		return ECareClue::Breaker;
	}
	if (bIntroGame && !Has(ECareClue::Piano) && QuietAge > 200.f && bPower) return ECareClue::Piano;
	if (!(ReadClues & 1)) return ECareClue::Chart;
	if (!(ReadClues & 2)) return ECareClue::Letter;
	if (!(ReadClues & 4)) return ECareClue::Tape;
	if (bExpandedStory)
	{
		if (!Has(ECareClue::Manifest)) return ECareClue::Manifest;
		if (!Has(ECareClue::ArchiveIndex)) return ECareClue::ArchiveIndex;
		if (!Has(ECareClue::Parcel)) return ECareClue::Parcel;
		if (!Has(ECareClue::Switchboard)) return ECareClue::Switchboard;
		if (!Has(ECareClue::CallDesk)) return ECareClue::CallDesk;
		if (!Has(ECareClue::PlantDiagram)) return ECareClue::PlantDiagram;
		if (ValvePosition < 3)
		{
			const ECareClue V[] = { ECareClue::DrainValve, ECareClue::FeedValve, ECareClue::ReturnValve };
			return V[ValvePosition];
		}
		if (!Has(ECareClue::TreatmentRegister)) return ECareClue::TreatmentRegister;
		if (!Has(ECareClue::LockerNotice)) return ECareClue::LockerNotice;
		if (!Has(ECareClue::Locker31)) return ECareClue::Locker31;
		if (!Has(ECareClue::SignalLog)) return ECareClue::SignalLog;
		if (SignalPosition < 3)
		{
			const ECareClue S[] = { ECareClue::SignalLow, ECareClue::SignalHigh, ECareClue::SignalMid };
			return S[SignalPosition];
		}
		if (!Has(ECareClue::LastLetter)) return ECareClue::LastLetter;
	}
	return ECareClue::Return;
}

void AUndertowCareHome::UpdateGlow()
{
	const ECareClue Target = HasNote() ? ECareClue::Count : GetCurrentTarget();
	const float Pulse = 0.65f + 0.35f * FMath::Sin(QuietAge * 2.6f);
	const bool bOptional = StoryClues.Contains(ECareClue::Lighter) && !StoryClues.Contains(ECareClue::Lamp);
	for (const TWeakObjectPtr<AUndertowCareClue>& W : ClueActors)
	{
		AUndertowCareClue* A = W.Get();
		if (!A) continue;
		const ECareClue C = A->GetClue();
		float G = C == Target ? Pulse : 0.f;
		// Optional lamp route glows faintly until the lamp is taken.
		if (bOptional && !StoryClues.Contains(C) && (C == ECareClue::ClosetKey || C == ECareClue::ClosetDoor || C == ECareClue::Lamp))
			G = FMath::Max(G, 0.3f * Pulse);
		A->SetGlow(G);
	}
}

void AUndertowCareHome::QueueEcho(USoundBase* Sound, float Delay, float Vol, float Pitch, float Dist)
{
	if (!Sound) return;
	FCareEcho& E = Echoes.AddDefaulted_GetRef();
	E.Sound = Sound; E.At = QuietAge + Delay; E.Vol = Vol; E.Pitch = Pitch; E.Dist = Dist;
}

void AUndertowCareHome::UpdateEchoes(const AUndertowCharacter& Player)
{
	const UCameraComponent* Cam = Player.GetCareCamera();
	for (int32 i = Echoes.Num() - 1; i >= 0; --i)
	{
		if (QuietAge < Echoes[i].At) continue;
		const FCareEcho E = Echoes[i];
		Echoes.RemoveAtSwap(i);
		const FVector Where = Player.GetActorLocation() - Cam->GetForwardVector().GetSafeNormal2D() * E.Dist
			+ Cam->GetRightVector() * FMath::FRandRange(-70.f, 70.f) - FVector(0.f, 0.f, 70.f);
		PlayBuildingSound(E.Sound, Where, E.Vol, E.Pitch);
	}
}

void AUndertowCareHome::PlayerBlink()
{
	if (AtOpening() || IsEnding() || HasNote()) return;
	if (DryEye > 0.35f) bBlinkTaught = true;
	BlinkUntil = QuietAge + 0.14f;
	SinceBlink = 0.f;
	DryEye = 0.f;
	// Whatever the mind moved comes back; whatever it added is gone.
	for (const TWeakObjectPtr<AActor>& W : Swapped)
		if (AActor* A = W.Get()) { if (A->IsHidden()) { A->SetActorHiddenInGame(false); A->SetActorEnableCollision(true); } }
	for (const TWeakObjectPtr<AActor>& W : Phantoms)
		if (AActor* A = W.Get()) A->SetActorHiddenInGame(true);
}

void AUndertowCareHome::UpdateWrongness(const AUndertowCharacter& Player, float DeltaSeconds)
{
	// Tear-film breakup: after ~12 s without blinking vision hazes and blurs.
	SinceBlink += DeltaSeconds;
	DryEye = FMath::SmoothStep(12.f, 30.f, SinceBlink);
	if (DryEye > 0.6f) Pressure = FMath::Min(0.98f, Pressure + DeltaSeconds * 0.02f);

	// Under stress, things appear and vanish right in front of you.
	for (const TWeakObjectPtr<AActor>& W : Swapped)
		if (AActor* A = W.Get()) if (A->IsHidden() && OutOfSight(Player, A->GetActorLocation()) && FMath::FRand() < DeltaSeconds / 20.f)
			{ A->SetActorHiddenInGame(false); A->SetActorEnableCollision(true); }
	NextSwap -= DeltaSeconds * (0.3f + 2.f * Pressure);
	if (NextSwap > 0.f || Pressure < 0.35f) return;
	NextSwap = FMath::FRandRange(14.f, 26.f);
	const UCameraComponent* Cam = Player.GetCareCamera();
	const auto InView = [Cam](const AActor* A)
	{
		const FVector To = A->GetActorLocation() - Cam->GetComponentLocation();
		return To.Size() < 1100.f && FVector::DotProduct(To.GetSafeNormal(), Cam->GetForwardVector()) > 0.6f;
	};
	if (FMath::FRand() < 0.5f)
	{
		for (const TWeakObjectPtr<AActor>& W : Swapped)
			if (AActor* A = W.Get()) if (!A->IsHidden() && InView(A)) { A->SetActorHiddenInGame(true); A->SetActorEnableCollision(false); break; }
	}
	else
	{
		for (const TWeakObjectPtr<AActor>& W : Phantoms)
			if (AActor* A = W.Get()) if (A->IsHidden() && InView(A)) { A->SetActorHiddenInGame(false); break; }
	}
	// More sound: a creak or footstep from the dark.
	const FVector Off = FRotator(0.f, FMath::FRand() * 360.f, 0.f).Vector() * FMath::FRandRange(300.f, 800.f);
	PlayBuildingSound(FMath::FRand() < 0.5f ? ChairCreak : (Footsteps.Num() ? Footsteps[0] : Knock),
		Player.GetActorLocation() + Off, 0.25f + 0.2f * Pressure, FMath::FRandRange(0.7f, 1.0f));
}

bool AUndertowCareHome::GetTargetLocation(FVector& Out) const
{
	const ECareClue T = GetCurrentTarget();
	for (const TWeakObjectPtr<AUndertowCareClue>& W : ClueActors)
		if (const AUndertowCareClue* A = W.Get()) if (A->GetClue() == T) { Out = A->GetActorLocation(); return true; }
	return false;
}

void AUndertowCareHome::UpdateRadio(const AUndertowCharacter& Player)
{
	if (bRadioCut || !RadioSong || !RadioSpot.IsValid()) return;
	if (!bRadioOn)
	{
		if (!bPower || QuietAge < 150.f) return;
		bRadioOn = true;
		RadioSong->Play();
		return;
	}
	const float D = FVector::Dist(Player.GetActorLocation(), RadioSpot->GetActorLocation());
	if (RadioDying < 0.f && D < 420.f) RadioDying = 0.f;
	if (RadioDying < 0.f) return;
	RadioDying += GetWorld()->GetDeltaSeconds();
	// Signal fails: volume stutters on and off, pitch wobbles, getting worse for ~4 s.
	const float Bad = FMath::Clamp(RadioDying / 4.f, 0.f, 1.f);
	const bool bDrop = FMath::FRand() < 0.15f + 0.6f * Bad;
	RadioSong->SetVolumeMultiplier(bDrop ? 0.f : 0.55f * (1.f - 0.5f * Bad));
	RadioSong->SetPitchMultiplier(0.97f - 0.12f * Bad * FMath::FRand());
	if (RadioDying > 4.f)
	{
		RadioSong->Stop();
		bRadioCut = true;
		for (int32 i = 0; i < 3; ++i)
			UGameplayStatics::PlaySoundAtLocation(this, Knock, RadioSpot->GetActorLocation(), 0.25f, 3.2f, i * 0.35f);
		Pressure = FMath::Min(0.98f, Pressure + 0.08f);
	}
}

void AUndertowCareHome::ConnectCable(int32 Left, int32 Right)
{
	if (!bCableMenu || Left < 0 || Left > 3 || CableLinked[Left]) return;
	if (CableOrder[Left] != Right)
	{
		// Wrong pair: a spark, a jolt of panic.
		UGameplayStatics::PlaySound2D(this, Knock, 0.32f, 2.3f);
		Pressure = FMath::Min(0.98f, Pressure + 0.04f);
		ShockAt = QuietAge - 0.8f;
		return;
	}
	CableLinked[Left] = true;
	StartTask(2, 1.3f);
	UGameplayStatics::PlaySound2D(this, Knock, 0.2f, 1.7f);
	for (const bool B : CableLinked) if (!B) return;
	bCableMenu = false;
	bCablesFixed = true;
	SetNote(TEXT("Przewody"), TEXT("Ostatni przewód skręcony. Izolacja trzeszczy, ale trzyma. Teraz dźwignia."));
}

void AUndertowCareHome::UpdateStorm(const AUndertowCharacter& Player, float DeltaSeconds)
{
	// Moon breaks through the clouds now and then: window spill swells for ~20 s.
	MoonPhase += DeltaSeconds;
	const float Clear = FMath::SmoothStep(0.55f, 0.95f, 0.5f + 0.5f * FMath::Sin(MoonPhase * 0.045f));
	const float FlashT = QuietAge - FlashAt;
	const float Flash = FlashT < 0.6f ? FMath::Max(FMath::Exp(-FlashT * 14.f), FlashT > 0.18f ? 0.7f * FMath::Exp(-(FlashT - 0.18f) * 16.f) : 0.f) : 0.f;
	for (int32 i = 0; i < MoonLights.Num(); ++i)
		if (ULightComponent* L = MoonLights[i].Get()) L->SetIntensity(MoonBase[i] * (0.45f + 1.6f * Clear) + MoonBase[i] * 30.f * Flash); // lightning pours in through windows and open doors
	if (ULightComponent* M = Lightning.Get()) M->SetIntensity(0.15f + 0.35f * Clear + 9.f * Flash);

	NextLightning -= DeltaSeconds;
	if (NextLightning <= 0.f)
	{
		FlashAt = QuietAge;
		ThunderAt = QuietAge + FMath::FRandRange(0.8f, 3.5f);
		NextLightning = FMath::FRandRange(60.f, 120.f);
		Pressure = FMath::Min(0.98f, Pressure + 0.03f);
	}
	if (ThunderAt > 0.f && QuietAge >= ThunderAt)
	{
		UGameplayStatics::PlaySound2D(this, CareSound(TEXT("S_CareHome_Thunder")), FMath::FRandRange(0.25f, 0.4f), FMath::FRandRange(0.8f, 1.1f));
		ThunderAt = -1.f;
	}
	if (Rain) Rain->SetVolumeMultiplier(FMath::Max(Rain->VolumeMultiplier, 0.28f));
}

void AUndertowCareHome::UpdatePhotos(const AUndertowCharacter& Player)
{
	// Side quest: torn pieces of your own photograph. Pick up by looking at one up close.
	static const TCHAR* Memories[] = {
		TEXT("Skrawek zdjęcia. Kawałek ramienia w swetrze, który pamiętasz. Kolor wyblakł, wzór nie."),
		TEXT("Drugi skrawek. Dłoń na oparciu fotela. Na palcu obrączka. Twoja?"),
		TEXT("Kawałek twarzy. Siwa broda. Ktoś napisał na odwrocie długopisem: \"Tata, 80 lat\"."),
		TEXT("Oczy. Patrzą w obiektyw, ale nie widzą. Z tyłu: \"Nie poznał nas, ale się uśmiechał\"."),
		TEXT("Ostatni skrawek. Układasz je w całość: starzec w fotelu, w świetlicy, przy oknie. To ty. Ten sam fotel, w którym się obudziłeś.") };
	const UCameraComponent* Cam = Player.GetCareCamera();
	for (TWeakObjectPtr<AActor>& W : PhotoPieces)
	{
		AActor* A = W.Get();
		if (!A || A->IsHidden()) continue;
		const FVector To = A->GetActorLocation() - Cam->GetComponentLocation();
		if (To.Size() > 170.f || FVector::DotProduct(To.GetSafeNormal(), Cam->GetForwardVector()) < 0.82f) continue;
		A->SetActorHiddenInGame(true); A->SetActorEnableCollision(false);
		UGameplayStatics::PlaySound2D(this, Knock, 0.12f, 2.2f);
		SetNote(*FString::Printf(TEXT("Fotografia %d/5"), PhotosFound + 1), Memories[FMath::Min(PhotosFound, 4)]);
		++PhotosFound;
		Pressure = FMath::Max(0.f, Pressure - 0.08f); // remembering calms you
		Insanity = FMath::Max(0.f, Insanity - 0.1f);
		break;
	}
}
