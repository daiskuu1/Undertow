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
		TEXT("UT_Care_EchoLedger") };
	constexpr uint8 RequiredClues = 0b111;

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
	Knock = CareSound(TEXT("S_Pipe_Knock"));
	ChairCreak = CareSound(TEXT("S_Wardrobe_Creak"));
	Radio = CareSound(TEXT("S_Radio_Melody"));
	Footsteps = { CareSound(TEXT("S_Step_Concrete_01")), CareSound(TEXT("S_Step_Concrete_02")), CareSound(TEXT("S_Step_Concrete_03")) };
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
		if (Actor->ActorHasTag(TEXT("UT_Care_Alter"))) Altered.Add(Actor);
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
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(MarkerTags); ++Index)
	{
		const AActor* Marker = ClueMarkers[Index];
		if (!Marker)
		{
			if (Index <= static_cast<int32>(ECareClue::Return))
			{
				UE_LOG(LogTemp, Warning, TEXT("CareHome: missing marker %s"), *MarkerTags[Index].ToString());
			}
			continue;
		}
		if (AUndertowCareClue* Target = GetWorld()->SpawnActor<AUndertowCareClue>(
			Marker->GetActorLocation(), Marker->GetActorRotation()))
		{
			Target->Configure(static_cast<ECareClue>(Index));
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
	Super::Tick(DeltaSeconds);
	QuietAge += DeltaSeconds;
	AUndertowCharacter* Player = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
#if !UE_BUILD_SHIPPING
	if (bSmokeTest && Player && QuietAge >= NextSmokeAction) TickSmokeTest(*Player);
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
		Player->SetCareCameraOffset(-39.f * (1.f - FMath::SmoothStep(0.55f, 2.6f, QuietAge)));
		return;
	}
	Player->SetCareCameraOffset(0.f);

	UpdatePressure(*Player, DeltaSeconds);
	UpdateAudio(*Player, DeltaSeconds);
	MutateBehindPlayer(*Player);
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
		UE_LOG(LogTemp, Display, TEXT("CareRoute: %s interaction %s"), HasNote() ? TEXT("PASS") : TEXT("FAIL"), *WalkTestPendingUse.ToString());
		if (!HasNote() || (WalkTestPendingUse == TEXT("UT_Care_Return") && WalkTestStops.Num() >= 4))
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
	const float Rate = Player.IsCareHoldingBreath() ? 0.45f : 0.10f;
	Pressure = FMath::FInterpTo(Pressure, FMath::Clamp(Target, Floor, 0.96f), DeltaSeconds, Rate);
	Noise = FMath::Clamp(Noise + (Speed > 170.f && Player.IsCareHurrying() ? DeltaSeconds * 0.15f : -DeltaSeconds * 0.036f), 0.f, 1.f);
	GlyphStrength = FMath::Max(0.f, GlyphStrength - DeltaSeconds * 10.f);

	UCameraComponent* Camera = Player.GetCareCamera();
	FPostProcessSettings& Settings = Camera->PostProcessSettings;
	const float Pulse = FMath::Pow(FMath::Max(0.f, FMath::Sin(QuietAge * (5.5f + Pressure * 4.f))), 5.f);
	const float Edge = FMath::SmoothStep(0.25f, 0.92f, Pressure);
	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = 0.23f + Edge * (0.50f + 0.16f * Pulse);
	Settings.bOverride_ColorSaturation = true;
	Settings.ColorSaturation = FVector4(1.f, 1.f - 0.18f * Edge, 1.f - 0.12f * Edge, 1.f - 0.49f * Edge);
	Settings.bOverride_SceneFringeIntensity = true;
	Settings.SceneFringeIntensity = Edge * 0.42f;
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
	if (Pressure < 0.46f) return;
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
	if (!Threshold.IsValid() || !ThresholdExit.IsValid() || HasNote() || (ReadClues & RequiredClues) != RequiredClues)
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
		Heart->SetPitchMultiplier(0.80f + 0.54f * Tension);
	}
	if (Breath) Breath->SetVolumeMultiplier(Held * (0.012f + FMath::Square(Tension) * 0.48f));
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
		GlyphStrength = 0.92f;
	}
	else
	{
		PlayBuildingSound(Knock, Nearest ? *Nearest : Behind, 0.22f + 0.22f * Tension, 0.84f);
		if (Pressure > 0.43f)
		{
			const FVector Side = Behind + Player.GetCareCamera()->GetRightVector() * 340.f;
			PlayBuildingSound(ChairCreak, Side, 0.18f, 0.77f);
		}
	}
	CueIn = FMath::FRandRange(22.f, 34.f) - Tension * 12.f;
}

void AUndertowCareHome::PlayerStep(const FVector& Location, bool bHurrying)
{
	if (AtOpening() || IsEnding() || Footsteps.IsEmpty()) return;
	const int32 Index = StepIndex++ % Footsteps.Num();
	const float Volume = bHurrying ? 0.43f : 0.26f;
	PlayBuildingSound(Footsteps[Index], Location, Volume, FMath::FRandRange(0.9f, 1.05f));
}

void AUndertowCareHome::SetNote(const TCHAR* Title, const TCHAR* Body)
{
	NoteTitle = FText::FromString(Title);
	NoteBody = FText::FromString(Body);
}

void AUndertowCareHome::CloseNote()
{
	NoteTitle = FText::GetEmpty();
	NoteBody = FText::GetEmpty();
}

void AUndertowCareHome::Read(ECareClue Clue)
{
	if (IsEnding()) return;
	if (Clue == ECareClue::Return)
	{
		if ((ReadClues & RequiredClues) != RequiredClues)
		{
			const TCHAR* Unread = !(ReadClues & 1) ? TEXT("Z dyżurki dobiega szelest przewracanej kartki.")
				: !(ReadClues & 2) ? TEXT("Na szafce w pokoju 31 leży pocztówka.")
				: TEXT("Z zaplecza jadalni dobiega szum taśmy.");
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
			: TEXT("21:40\n31 — leki podane.\nPrzesadzić do fotela przy trzecim oknie."));
		break;
	case ECareClue::Letter:
		SetNote(TEXT("Kartka z pokoju 31"), TEXT("Tato, przyjadę w niedzielę.\nWezmę termos, ten granatowy. Nie siedź cały dzień przy oknie.\nK."));
		break;
	case ECareClue::Tape:
		SetNote(TEXT("Strona B"), TEXT("Jest niedziela. W tle szumi morze i gra telewizor.\nKtoś zaczyna mówić, po czym ścisza głos."));
		UGameplayStatics::PlaySound2D(this, Radio, 0.17f, 0.87f);
		break;
	default: break;
	}
	if (!bReadBefore)
	{
		Pressure = FMath::Min(0.98f, Pressure + 0.12f);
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
