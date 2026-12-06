#include "UndertowCharacter.h"
#include "UndertowCareHome.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "EngineUtils.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UndertowInteractable.h"
#include "UndertowAudioDirector.h"
#include "UndertowHUD.h"
#include "UndertowViewHand.h"
#include "UndertowStoryInteract.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"

namespace UndertowReach { static double ReachStart = -100.0; }

AUndertowCharacter::AUndertowCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
	GetCharacterMovement()->MaxWalkSpeed = 300.f; // slow, deliberate pace

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	Camera->bUsePawnControlRotation = true;

	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(Camera);
	Flashlight->SetRelativeLocation(FVector(20.f, 0.f, -6.f));
	Flashlight->SetIntensityUnits(ELightUnits::Lumens);
	Flashlight->SetCastShadows(true);
	Flashlight->bAffectTranslucentLighting = true;
	Flashlight->SetInnerConeAngle(16.f);
	Flashlight->SetOuterConeAngle(34.f);
	Flashlight->SetAttenuationRadius(3500.f);
	Flashlight->SetVisibility(false);

	Lantern = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lantern"));
	Lantern->SetupAttachment(Camera);
	Lantern->SetIntensityUnits(ELightUnits::Lumens);
	Lantern->SetLightColor(FLinearColor(1.f, 0.6f, 0.28f));
	Lantern->SetAttenuationRadius(1000.f);
	Lantern->SetSourceRadius(2.f);
	Lantern->SetCastShadows(true);
	Lantern->SetVisibility(false);

	ViewHand = CreateDefaultSubobject<UUndertowViewHand>(TEXT("ViewHand"));
	ViewHand->SetupAttachment(Camera);
}

void AUndertowCharacter::BeginPlay()
{
	Super::BeginPlay();
	DefaultCapacitySeconds = BatteryCapacitySeconds;
	BatteryRemainingSeconds = BatteryCapacitySeconds;
	Flashlight->SetIntensity(FullIntensity);
	bCareHome = GetWorld()->GetMapName().EndsWith(TEXT("L_CareHome"));
#if !UE_BUILD_SHIPPING
	{ FString V; if (FParse::Value(FCommandLine::Get(), TEXT("UndertowSpawnAt="), V, false)) { TArray<FString> P; V.ParseIntoArray(P, TEXT(","));
		if (P.Num() >= 4) { SetActorLocation(FVector(FCString::Atof(*P[0]), FCString::Atof(*P[1]), FCString::Atof(*P[2])));
			if (AController* C = GetController()) C->SetControlRotation(FRotator(P.Num() >= 5 ? FCString::Atof(*P[4]) : 0.f, FCString::Atof(*P[3]), 0.f)); } } }
#endif
	if (bCareHome)
	{
		FullIntensity = 55.f; // oil lamp: weak, warm, a cue rather than a beam
		Flashlight->SetInnerConeAngle(9.f);
		Flashlight->SetOuterConeAngle(25.f);
		Flashlight->SetSourceRadius(3.f);
		Flashlight->SetAttenuationRadius(1350.f);
		CareCameraOffset = -39.f;
		SetCarePace(1.f);
	}
	SetFlashlightState(EFlashlightState::Off);

#if UE_BUILD_SHIPPING
	bQARun = false; // QA flag is ignored in Shipping: it can never drive the pawn or quit the game
#else
	bQARun = FParse::Param(FCommandLine::Get(), TEXT("UndertowQA"));
	bQAInteract = FParse::Param(FCommandLine::Get(), TEXT("UndertowQAInteract"));
	bQARoute = FParse::Param(FCommandLine::Get(), TEXT("UndertowQARoute"));
	bQAWorld = FParse::Param(FCommandLine::Get(), TEXT("UndertowQAWorld"));
	bQARoute = bQARoute || bQAWorld;
	if (bQARoute)
	{
		bQARun = false; // "UndertowQA" prefix also matches this flag
		UE_LOG(LogTemp, Log, TEXT("QAR: route start loc=%s"), *GetActorLocation().ToString());
	}
	if (bQAInteract)
	{
		bQARun = false; // FParse::Param("UndertowQA") would also match the longer flag
		UE_LOG(LogTemp, Log, TEXT("QAI: run start, reach=%.0f"), InteractDistance);
	}
#endif
	if (bQARun)
	{
		UE_LOG(LogTemp, Log, TEXT("QA: run start, default capacity=%.1fs"), DefaultCapacitySeconds);
	}
}

void AUndertowCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindAxis("MoveForward", this, &AUndertowCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &AUndertowCharacter::MoveRight);
	PlayerInputComponent->BindAxis("Turn", this, &AUndertowCharacter::Turn);
	PlayerInputComponent->BindAxis("LookUp", this, &AUndertowCharacter::LookUp);
	PlayerInputComponent->BindAction("Flashlight", IE_Pressed, this, &AUndertowCharacter::ToggleFlashlight);
	PlayerInputComponent->BindAction("Blink", IE_Pressed, this, &AUndertowCharacter::Blink);
	PlayerInputComponent->BindAction("Interact", IE_Pressed, this, &AUndertowCharacter::OnInteractPressed);
	PlayerInputComponent->BindAction("Pause", IE_Pressed, this, &AUndertowCharacter::OnPausePressed).bExecuteWhenPaused = true;
	PlayerInputComponent->BindAction("ReadObjective", IE_Pressed, this, &AUndertowCharacter::OnReadObjectivePressed);
	PlayerInputComponent->BindAction("HoldBreath", IE_Pressed, this, &AUndertowCharacter::BreathPressed);
	PlayerInputComponent->BindAction("HoldBreath", IE_Released, this, &AUndertowCharacter::BreathReleased).bExecuteWhenPaused = true;
	PlayerInputComponent->BindAction("Hurry", IE_Pressed, this, &AUndertowCharacter::StartHurry);
	PlayerInputComponent->BindAction("Hurry", IE_Released, this, &AUndertowCharacter::StopHurry).bExecuteWhenPaused = true;
}

void AUndertowCharacter::SetCarePace(float Pace)
{
	GetCharacterMovement()->MaxWalkSpeed = Pace * (1.f - 0.45f * CareLimp) * (IsCareHurrying() ? 320.f : 175.f);
}

bool AUndertowCharacter::CareMovementLocked() const
{
	if (!bCareHome) return false;
	const AUndertowCareHome* Care = AUndertowCareHome::Get(this);
	return Care && (Care->AtOpening() || Care->HasNote() || Care->IsEnding() || Care->InCableMenu());
}

void AUndertowCharacter::MoveForward(float Value)
{
	if (Value != 0.f && !CareMovementLocked()) AddMovementInput(GetActorForwardVector(), Value);
}

void AUndertowCharacter::MoveRight(float Value)
{
	if (Value != 0.f && !CareMovementLocked()) AddMovementInput(GetActorRightVector(), Value);
}

void AUndertowCharacter::Turn(float Value)   { if (const AUndertowCareHome* C = AUndertowCareHome::Get(this)) if (C->InCableMenu()) return; AddControllerYawInput(Value * LookSensitivity); } // camera locked while wiring
void AUndertowCharacter::LookUp(float Value) { if (const AUndertowCareHome* C = AUndertowCareHome::Get(this)) if (C->InCableMenu()) return; AddControllerPitchInput(Value * LookSensitivity); }

void AUndertowCharacter::ToggleFlashlight()
{
	if (bCareHome)
	{
		const AUndertowCareHome* CareLight = AUndertowCareHome::Get(this);
		if (!CareMovementLocked() && (!CareLight || CareLight->GetLightMode() > 0))
			SetFlashlightState(IsFlashlightLit() ? EFlashlightState::Off : EFlashlightState::On);
		return;
	}
	if (FlashlightState == EFlashlightState::Dead)
	{
		UE_LOG(LogTemp, Log, TEXT("Flashlight: toggle rejected, battery empty"));
		return;
	}
	if (IsFlashlightLit())
	{
		SetFlashlightState(EFlashlightState::Off);
	}
	else
	{
		SetFlashlightState(GetBatteryPercent() <= LowBatteryFraction ? EFlashlightState::Dim : EFlashlightState::On);
	}
}

void AUndertowCharacter::ResetForNight()
{
	bBreathKey = false;
	Breath = 1.f;
	BatteryRemainingSeconds = BatteryCapacitySeconds;
	SetFlashlightState(EFlashlightState::Off);
}

bool AUndertowCharacter::TryRechargeFlashlight(float ExtraSeconds)
{
	if (BatteryRemainingSeconds >= BatteryCapacitySeconds - 1.f || ExtraSeconds <= 0.f)
	{
		return false;
	}
	BatteryRemainingSeconds = FMath::Min(BatteryCapacitySeconds, BatteryRemainingSeconds + ExtraSeconds);
	if (IsFlashlightLit() && GetBatteryPercent() > LowBatteryFraction)
	{
		SetFlashlightState(EFlashlightState::On);
	}
	return true;
}

void AUndertowCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (ViewHand)
	{
		// Reach: 0.18 s out toward the target, 0.35 s back.
		const float T = float(GetWorld()->GetTimeSeconds() - UndertowReach::ReachStart);
		float A = 0.f;
		if (T < 0.18f) A = FMath::SmoothStep(0.f, 1.f, T / 0.18f);
		else if (T < 0.53f) A = 1.f - FMath::SmoothStep(0.f, 1.f, (T - 0.18f) / 0.35f);
		ViewHand->SetRelativeLocation(FVector(bCareHome ? 0.f : 22.f * A, bCareHome ? 0.f : -6.f * A, bCareHome ? 0.f : 14.f * A));
		ViewHand->SetRelativeRotation(FRotator(bCareHome ? 0.f : 18.f * A, 0.f, 0.f));
	}
	{
		// Head-bob: step rhythm while walking, slow breathing drift when idle, small roll into strafes.
		const float Speed2D = GetVelocity().Size2D();
		const bool bGrounded = GetCharacterMovement() && GetCharacterMovement()->IsMovingOnGround();
		const float Walk = bGrounded ? FMath::Clamp(Speed2D / 300.f, 0.f, 1.f) : 0.f;
		HeadBobBlend = FMath::FInterpTo(HeadBobBlend, Walk, DeltaSeconds, 6.f);
		HeadBobPhase += DeltaSeconds * (1.1f + 8.2f * HeadBobBlend);
		const float Up = FMath::Abs(FMath::Sin(HeadBobPhase)) * 2.4f * HeadBobBlend + FMath::Sin(HeadBobPhase * 0.35f) * 0.35f * (1.f - HeadBobBlend);
		const float Side = FMath::Sin(HeadBobPhase * 0.5f) * 1.3f * HeadBobBlend;
		const FVector LocalVel = GetActorRotation().UnrotateVector(GetVelocity());
		const float Roll = FMath::Clamp(LocalVel.Y / 300.f, -1.f, 1.f) * 1.2f + Side * 0.25f;
		const float Hitch = CareLimp * HeadBobBlend * FMath::Max(0.f, FMath::Sin(HeadBobPhase * 0.5f));
		Camera->SetRelativeLocation(FVector(0.f, Side, 64.f + Up + CareCameraOffset - Hitch * 6.f));
		Camera->SetRelativeRotation(FRotator(0.f, 0.f, Roll + Hitch * 2.5f));
	}
	if (ViewHand)
	{
		ViewHand->SetRaised(IsFlashlightLit());
		if (const AUndertowCareHome* CareHand = bCareHome ? AUndertowCareHome::Get(this) : nullptr)
		{
			ViewHand->SetLightMode(CareHand->GetLightMode());
			ViewHand->SetTask(CareHand->GetTaskKind(), CareHand->GetTaskAlpha());
		}
		if (IsFlashlightLit())
		{
			// Beam leaves the lens, aimed where the player looks.
			FVector Source = ViewHand->GetLensTransform().GetLocation();
			// Keep the point light off the skin: a light a few cm from the arm blows it out white.
			if (bCareHome) Source += Camera->GetForwardVector() * 25.f;
			if (bCareHome)
			{
				const FVector Eye = Camera->GetComponentLocation();
				FHitResult Hit;
				FCollisionQueryParams Query(SCENE_QUERY_STAT(CareFlashlight), false, this);
				if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, Source, ECC_Visibility, Query))
				{
					Source = Eye;
				}
			}
			if (bCareHome)
			{
				// Flame: slow wander plus small fast jitter, never fully out.
				LanternFlicker += DeltaSeconds;
				const float F = 0.86f + 0.08f * FMath::Sin(LanternFlicker * 2.3f) + 0.05f * FMath::Sin(LanternFlicker * 7.9f + 1.3f)
					+ 0.03f * FMath::Sin(LanternFlicker * 17.f);
				const float Base = FlashlightState == EFlashlightState::Dim ? FullIntensity * DimIntensityScale : FullIntensity;
				const AUndertowCareHome* CareMode = AUndertowCareHome::Get(this);
				const int32 Mode = CareMode ? CareMode->GetLightMode() : 2;
				if (Mode == 1 && ViewHand->IsFlameOut())
				{
					Lantern->SetIntensity(0.f);
				}
				else if (Mode == 1)
				{
					Lantern->SetAttenuationRadius(520.f);
					Lantern->SetIntensity(16.f * (0.6f + 0.4f * F * F) + 3.f * FMath::Sin(LanternFlicker * 23.f));
				}
				else
				{
					Lantern->SetAttenuationRadius(1000.f);
					Lantern->SetIntensity(Base * F);
				}
				Lantern->SetWorldLocation(Source);
			}
			else
			{
				Flashlight->SetWorldLocation(Source);
				Flashlight->SetWorldRotation(Camera->GetComponentRotation());
			}
		}
	}

#if !UE_BUILD_SHIPPING
	{
		int32 Shot = 0;
		if (bCareHome && FParse::Value(FCommandLine::Get(), TEXT("UndertowHandShot="), Shot))
		{
			static float ShotAge = 0.f; ShotAge += DeltaSeconds;
			if (ShotAge > 2.f && !IsFlashlightLit()) SetFlashlightState(EFlashlightState::On);
			static bool bShot = false;
			if (!bShot && ShotAge > 6.f) { bShot = true; FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/Hand_%d.png"), Shot), false, false); }
			if (ShotAge > 8.f) FGenericPlatformMisc::RequestExit(false);
		}
	}
#endif
	UpdateFocus(); // clears focus on look-away, range, blockers or destroyed targets

	if (bCareHome)
	{
		Breath = IsCareHoldingBreath() ? FMath::Max(0.f, Breath - DeltaSeconds / 7.5f)
			: FMath::Min(1.f, Breath + DeltaSeconds / 5.f);
		if (Breath <= 0.f) bCareBreathSpent = true;
		if (GetCharacterMovement()->IsMovingOnGround())
		{
			StepDistance += GetVelocity().Size2D() * DeltaSeconds;
			if (StepDistance >= (bHurrying ? 123.f : 104.f))
			{
				StepDistance = 0.f;
				if (AUndertowCareHome* Care = AUndertowCareHome::Get(this))
				{
					Care->PlayerStep(GetActorLocation() - FVector(0, 0, 72.f), bHurrying);
				}
			}
		}
		return;
	}

	// Breath meter: drains 1/6 s while held in hiding, refills in ~4 s otherwise.
	Breath = IsHoldingBreath() ? FMath::Max(0.f, Breath - DeltaSeconds / 10.f) : FMath::Min(1.f, Breath + DeltaSeconds / 4.f);
	if (bBreathKey && bHiding && Breath <= 0.f) { bBreathKey = false; UE_LOG(LogTemp, Log, TEXT("Hide: out of breath")); } // gasp: must press Q again

	// Footsteps: one step per ~140 cm walked on the ground.
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		StepDistance += GetVelocity().Size2D() * DeltaSeconds;
		if (StepDistance >= 140.f)
		{
			StepDistance = 0.f;
			if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this))
			{
				Audio->PlayerStep(GetActorLocation());
			}
		}
	}

	if (bQARun)
	{
		TickQA(DeltaSeconds);
	}
	if (bQAInteract)
	{
		TickQAInteract(DeltaSeconds);
	}
	if (bQARoute)
	{
		TickQARoute(DeltaSeconds);
	}

	if (!IsFlashlightLit())
	{
		return; // no drain while off
	}

	BatteryRemainingSeconds = FMath::Max(0.f, BatteryRemainingSeconds - DeltaSeconds);

	if (BatteryRemainingSeconds <= 0.f)
	{
		SetFlashlightState(EFlashlightState::Dead);
	}
	else if (FlashlightState == EFlashlightState::On && GetBatteryPercent() <= LowBatteryFraction)
	{
		SetFlashlightState(EFlashlightState::Dim);
	}
}

void AUndertowCharacter::SetFlashlightState(EFlashlightState NewState)
{
	const bool bChanged = FlashlightState != NewState;
	FlashlightState = NewState;

	ULocalLightComponent* Light = bCareHome ? static_cast<ULocalLightComponent*>(Lantern) : static_cast<ULocalLightComponent*>(Flashlight);
	(bCareHome ? static_cast<ULocalLightComponent*>(Flashlight) : static_cast<ULocalLightComponent*>(Lantern))->SetVisibility(false);
	switch (NewState)
	{
	case EFlashlightState::On:
		Light->SetIntensity(FullIntensity);
		Light->SetVisibility(true);
		break;
	case EFlashlightState::Dim:
		Light->SetIntensity(FullIntensity * DimIntensityScale);
		Light->SetVisibility(true);
		break;
	default:
		Light->SetVisibility(false);
		break;
	}

	if (bChanged)
	{
		OnFlashlightStateChanged.Broadcast(NewState);
	}
	UE_LOG(LogTemp, Log, TEXT("Flashlight: state=%s battery=%.2fs/%.2fs"),
		*UEnum::GetValueAsString(NewState), BatteryRemainingSeconds, BatteryCapacitySeconds);
}

void AUndertowCharacter::UndertowBattery(float CapacitySeconds)
{
#if !UE_BUILD_SHIPPING // test override is disabled in Shipping
	BatteryCapacitySeconds = CapacitySeconds > 0.f ? CapacitySeconds : DefaultCapacitySeconds;
	BatteryRemainingSeconds = BatteryCapacitySeconds;
	SetFlashlightState(EFlashlightState::Off);
#endif
}

// ---------------- Interaction ----------------

AActor* AUndertowCharacter::TraceForInteractable() const
{
	const UWorld* World = GetWorld();
	if (!World || !Camera)
	{
		return nullptr;
	}
	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Camera->GetForwardVector() * InteractDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(UndertowInteract), false, this);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return nullptr;
	}
	// First visibility blocker wins: a wall in front of a target hides it.
	AActor* HitActor = Hit.GetActor();
	if (IsValid(HitActor) && HitActor->Implements<UUndertowInteractable>()
		&& IUndertowInteractable::Execute_CanInteract(HitActor, const_cast<AUndertowCharacter*>(this)))
	{
		return HitActor;
	}
	return nullptr;
}

void AUndertowCharacter::SetFocus(AActor* NewFocus)
{
	if (FocusedActor.Get() == NewFocus && (NewFocus != nullptr || !FocusedActor.IsStale()))
	{
		return;
	}
	FocusedActor = NewFocus;
	UE_LOG(LogTemp, Log, TEXT("Interact: focus=%s"), NewFocus ? *NewFocus->GetName() : TEXT("none"));
	OnFocusChanged.Broadcast(NewFocus);
}

void AUndertowCharacter::UpdateFocus()
{
	SetFocus(TraceForInteractable());
}

FText AUndertowCharacter::GetFocusPrompt() const
{
	AActor* Target = FocusedActor.Get();
	return IsValid(Target) ? IUndertowInteractable::Execute_GetInteractionText(Target) : FText::GetEmpty();
}

void AUndertowCharacter::OnInteractPressed()
{
	if (bCareHome)
	{
		if (AUndertowCareHome* Care = AUndertowCareHome::Get(this))
		{
			if (Care->HasNote())
			{
				Care->CloseNote();
				return;
			}
			if (Care->AtOpening() || Care->IsEnding()) return;
		}
	}
	// Re-trace at press time so stale focus can never fire through a wall or out of range.
	AActor* Target = TraceForInteractable();
	SetFocus(Target);
	if (!Target)
	{
		// Props: light switches (UT_LightSwitch) and drawers (UT_Drawer), found by a short trace.
		FHitResult Hit;
		const FVector From = Camera->GetComponentLocation();
		FCollisionQueryParams Q(TEXT("PropUse"), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Hit, From, From + Camera->GetForwardVector() * 250.f, ECC_Visibility, Q) && Hit.GetActor())
		{
			AActor* Prop = Hit.GetActor();
			UndertowReach::ReachStart = GetWorld()->GetTimeSeconds();
			if (Prop->ActorHasTag(TEXT("UT_LightSwitch")))
			{
				for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
				{
					if (FVector::Dist(It->GetActorLocation(), Prop->GetActorLocation()) < 700.f)
					{
						UPointLightComponent* L = It->PointLightComponent;
						L->SetMobility(EComponentMobility::Movable);
						L->SetVisibility(!L->IsVisible());
					}
				}
				UE_LOG(LogTemp, Log, TEXT("Interact: light switch %s"), *Prop->GetName());
				return;
			}
			if (Prop->ActorHasTag(TEXT("UT_Drawer")))
			{
				static TMap<TWeakObjectPtr<AActor>, FVector> Closed;
				Prop->GetRootComponent()->SetMobility(EComponentMobility::Movable);
				if (const FVector* Home = Closed.Find(Prop)) { Prop->SetActorLocation(*Home); Closed.Remove(Prop); }
				else { Closed.Add(Prop, Prop->GetActorLocation()); Prop->AddActorWorldOffset(-Hit.ImpactNormal.GetSafeNormal2D() * -35.f); }
				UE_LOG(LogTemp, Log, TEXT("Interact: drawer %s"), *Prop->GetName());
				return;
			}
		}
		UE_LOG(LogTemp, Log, TEXT("Interact: press, no valid target"));
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("Interact: press -> %s"), *Target->GetName());
	UndertowReach::ReachStart = GetWorld()->GetTimeSeconds();
	IUndertowInteractable::Execute_Interact(Target, this);
}

// ---------------- QA-only scripted run (-UndertowQA) ----------------

void AUndertowCharacter::QAShot(const TCHAR* Name)
{
	const FString File = FPaths::ProjectSavedDir() / TEXT("Screenshots/QA") / FString(Name) + TEXT(".png");
	FScreenshotRequest::RequestScreenshot(File, true, false);
	UE_LOG(LogTemp, Log, TEXT("QA: screenshot requested %s"), *File);
}

void AUndertowCharacter::TickQA(float DeltaSeconds)
{
	QATime += DeltaSeconds;

	switch (QAStep)
	{
	case 0: // settle, capture OFF frame
		if (QATime > 2.f)
		{
			QAShot(TEXT("QA_Flashlight_Off"));
			QAStep = 10; QATime = 0.f;
		}
		break;
	case 10: // let the OFF capture finish before lighting
		if (QATime > 0.5f)
		{
			UndertowBattery(10.f);
			ToggleFlashlight();
			QAStep = 1; QATime = 0.f;
		}
		break;
	case 1: // capture ON frame
		if (QATime > 1.f)
		{
			UE_LOG(LogTemp, Log, TEXT("QA: ON state=%s"), *UEnum::GetValueAsString(FlashlightState));
			QAShot(TEXT("QA_Flashlight_On"));
			QAStep = 2; QATime = 0.f;
		}
		break;
	case 2: // wait for DIM, capture, then switch off
		if (FlashlightState == EFlashlightState::Dim && QATime > 0.5f)
		{
			UE_LOG(LogTemp, Log, TEXT("QA: DIM reached at remaining=%.2fs"), BatteryRemainingSeconds);
			QAShot(TEXT("QA_Flashlight_Dim"));
			QAStep = 3; QATime = 0.f;
		}
		break;
	case 3:
		if (QATime > 0.5f)
		{
			ToggleFlashlight();
			QAChargeAtOff = BatteryRemainingSeconds;
			QAStep = 4; QATime = 0.f;
		}
		break;
	case 4: // no drain while off
		if (QATime > 2.f)
		{
			UE_LOG(LogTemp, Log, TEXT("QA: off-drain check before=%.3f after=%.3f -> %s"),
				QAChargeAtOff, BatteryRemainingSeconds,
				FMath::IsNearlyEqual(QAChargeAtOff, BatteryRemainingSeconds) ? TEXT("PASS") : TEXT("FAIL"));
			ToggleFlashlight();
			QAStep = 5; QATime = 0.f;
		}
		break;
	case 5: // wait for DEAD, then verify rejection
		if (FlashlightState == EFlashlightState::Dead)
		{
			ToggleFlashlight();
			UE_LOG(LogTemp, Log, TEXT("QA: after toggle at zero state=%s lit=%d -> %s"),
				*UEnum::GetValueAsString(FlashlightState), IsFlashlightLit() ? 1 : 0,
				FlashlightState == EFlashlightState::Dead ? TEXT("PASS") : TEXT("FAIL"));
			UndertowBattery(0.f);
			UE_LOG(LogTemp, Log, TEXT("QA: restored capacity=%.1fs remaining=%.1fs"),
				BatteryCapacitySeconds, BatteryRemainingSeconds);
			UE_LOG(LogTemp, Log, TEXT("QA: start loc=%s yaw=%.1f"), *GetActorLocation().ToString(), GetControlRotation().Yaw);
			QAStep = 6; QATime = 0.f;
		}
		break;
	case 6: // walk into the test wall for 4 s
		AddMovementInput(GetActorForwardVector(), 1.f);
		if (QATime > 4.f)
		{
			UE_LOG(LogTemp, Log, TEXT("QA: after walk loc=%s (test wall face at X=487.5)"), *GetActorLocation().ToString());
			QAStep = 7; QATime = 0.f;
		}
		break;
	case 7: // look around
		AddControllerYawInput(1.f);
		AddControllerPitchInput(-0.3f);
		if (QATime > 1.f)
		{
			UE_LOG(LogTemp, Log, TEXT("QA: after look yaw=%.1f pitch=%.1f"), GetControlRotation().Yaw, GetControlRotation().Pitch);
			QAStep = 8; QATime = 0.f;
		}
		break;
	case 8:
		if (QATime > 1.f)
		{
			UE_LOG(LogTemp, Log, TEXT("QA: run complete"));
			QAStep = 9;
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		break;
	default:
		break;
	}
}

// ---------------- QA-only staging route (-UndertowQARoute) ----------------

namespace UndertowRoute
{
	// Kind: 0 = walk, 1 = probe after turning, 2 = screenshot, 3 = take the receiver key.
	struct FStep { const TCHAR* Name; float X; float Y; int32 Kind; float Yaw; float Pitch; };

	// Stair flights: up flight A runs +X on lane Y=-136, up flight B runs -X on lane Y=+136.
	static const FStep Steps[] = {
		{ TEXT("stair_sign_position"),  474, -63, 0, 0, 0 },
		{ TEXT("shot_stair_sign"),       474, -63, 2, -59, 15 },
		{ TEXT("lobby_to_stairs"),      640, -136, 0, 0, 0 },
		{ TEXT("shot_stair_flight"),    640, -136, 2, 0, 3 },
		{ TEXT("L1_flightA_mid"),      1170, -136, 0, 0, 0 },
		{ TEXT("L1_mid_cross"),        1170,  136, 0, 0, 0 },
		{ TEXT("L1_flightB_landing2"),  645,  136, 0, 0, 0 },
		{ TEXT("L2_cross"),             645, -136, 0, 0, 0 },
		{ TEXT("L2_flightA_mid"),      1170, -136, 0, 0, 0 },
		{ TEXT("L2_mid_cross"),        1170,  136, 0, 0, 0 },
		{ TEXT("L2_flightB_landing3"),  645,  136, 0, 0, 0 },
		{ TEXT("hall3_entry"),          480,  130, 0, 0, 0 },
		{ TEXT("3B_door_out"),          368,  190, 0, 0, 0 },
		{ TEXT("3B_door_in"),           368,  360, 0, 0, 0 },
		{ TEXT("3B_wardrobe_approach"), 476,  600, 0, 0, 0 },
		{ TEXT("probe_UT_Hide_3B"),     476,  600, 1, 90, -5 },
		{ TEXT("3B_table_approach"),    110,  470, 0, 0, 0 },
		{ TEXT("probe_UT_Memory_3B"),   110,  470, 1, 90, -30 },
		{ TEXT("shot_3B_table"),        110,  440, 2, 80, -18 },
		{ TEXT("3B_exit_clear_leaf"),   368,  470, 0, 0, 0 }, // stay right of the open door leaf (X 312-319, Y 284-394)
		{ TEXT("3B_exit_in"),           368,  360, 0, 0, 0 },
		{ TEXT("3B_exit_out"),          368,  190, 0, 0, 0 },
		{ TEXT("hall3_to_landing3"),    645,  136, 0, 0, 0 },
		{ TEXT("L3_cross"),             645, -136, 0, 0, 0 },
		{ TEXT("L3_flightA_mid"),      1170, -136, 0, 0, 0 },
		{ TEXT("L3_mid_cross"),        1170,  136, 0, 0, 0 },
		{ TEXT("L3_flightB_landing4"),  645,  136, 0, 0, 0 },
		{ TEXT("hall4_entry"),          480,  130, 0, 0, 0 },
		{ TEXT("shot_hall4_corridor"),  420,  130, 2, 180, -3 },
		{ TEXT("hall4_to_4B"),         -105,  170, 0, 0, 0 },
		{ TEXT("probe_UT_End_4B"),     -105,  170, 1, 90, -5 },
		{ TEXT("hall4_back"),           480,  130, 0, 0, 0 },
		{ TEXT("down_landing4"),        645,  136, 0, 0, 0 },
		{ TEXT("down_L3_flightB_mid"), 1170,  136, 0, 0, 0 },
		{ TEXT("down_L3_mid_cross"),   1170, -136, 0, 0, 0 },
		{ TEXT("down_L3_flightA_land3"), 645, -136, 0, 0, 0 },
		{ TEXT("down_L3_cross"),        645,  136, 0, 0, 0 },
		{ TEXT("down_L2_flightB_mid"), 1170,  136, 0, 0, 0 },
		{ TEXT("down_L2_mid_cross"),   1170, -136, 0, 0, 0 },
		{ TEXT("down_L2_flightA_land2"), 645, -136, 0, 0, 0 },
		{ TEXT("down_L2_cross"),        645,  136, 0, 0, 0 },
		{ TEXT("down_L1_flightB_mid"), 1170,  136, 0, 0, 0 },
		{ TEXT("down_L1_mid_cross"),   1170, -136, 0, 0, 0 },
		{ TEXT("down_L1_flightA_lobby"), 645, -136, 0, 0, 0 },
		{ TEXT("lobby_to_entrance"),    150,    0, 0, 0, 0 },
		{ TEXT("entrance_out"),        -120,    0, 0, 0, 0 },
		{ TEXT("van_approach"),        -255,  158, 0, 0, 0 },
		{ TEXT("probe_UT_Van_Interact"), -255, 158, 1, 180, -10 },
		{ TEXT("shot_pos_entrance"),    -60,  -60, 0, 0, 0 },
		{ TEXT("shot_lobby_van"),       -60,  -60, 2, 150, -6 },
	};

	static const FStep WorldSteps[] = {
		{ TEXT("stairs_ground"), 640, -136, 0, 0, 0 },
		{ TEXT("stairs_mid_lower"), 1170, -136, 0, 0, 0 },
		{ TEXT("stairs_mid_upper"), 1170, 136, 0, 0, 0 },
		{ TEXT("stairs_floor_two"), 630, 136, 0, 0, 0 },
		{ TEXT("caretaker_room"), 275, 136, 0, 0, 0 },
		{ TEXT("shot_Caretaker"), 275, 136, 2, 180, -10 },
		{ TEXT("caretaker_to_stairs"), 645, 136, 0, 0, 0 },
		{ TEXT("down_upper_half"), 1170, 136, 0, 0, 0 },
		{ TEXT("down_lower_half"), 1170, -136, 0, 0, 0 },
		{ TEXT("down_to_lobby"), 645, -136, 0, 0, 0 },
		{ TEXT("lobby_exit"), 205, -28, 0, 0, 0 },
		{ TEXT("out_of_door"), -122, -18, 0, 0, 0 },
		{ TEXT("parking_exit"), -790, -32, 0, 0, 0 },
		{ TEXT("shot_ForestDrive"), -790, -32, 2, 174, -2 },
		{ TEXT("through_gate"), -2530, 69, 0, 0, 0 },
		{ TEXT("turn_to_watch"), -3210, 56, 0, 0, 0 },
		{ TEXT("watch_trail_mid"), -3210, -2350, 0, 0, 0 },
		{ TEXT("watch_platform"), -3210, -3825, 0, 0, 0 },
		{ TEXT("shot_ForestWatch"), -3210, -3825, 2, -113, -4 },
		{ TEXT("watch_back_to_road"), -3210, 70, 0, 0, 0 },
		{ TEXT("to_cabin_junction"), -3584, 192, 0, 0, 0 },
		{ TEXT("shot_CabinFromRoad"), -3584, 192, 2, 90, 1 },
		{ TEXT("cabin_front"), -3584, 970, 0, 0, 0 },
		{ TEXT("cabin_inside"), -3584, 1510, 0, 0, 0 },
		{ TEXT("shot_InsideCabin"), -3584, 1510, 2, 143, -11 },
		{ TEXT("cabin_exit"), -3584, 973, 0, 0, 0 },
		{ TEXT("back_to_road"), -3584, 118, 0, 0, 0 },
		{ TEXT("to_pump_junction"), -5968, 41, 0, 0, 0 },
		{ TEXT("shot_PumpRoad"), -5968, 41, 2, -90, 3 },
		{ TEXT("pump_entry"), -5968, -909, 0, 0, 0 },
		{ TEXT("pump_main_hall"), -5955, -1679, 0, 0, 0 },
		{ TEXT("pump_office"), -6220, -1812, 0, 0, 0 },
		{ TEXT("shot_PumpRoom"), -6220, -1812, 2, -130, -11 },
		{ TEXT("pump_office_return"), -5917, -1702, 0, 0, 0 },
		{ TEXT("pump_exit"), -5968, -704, 0, 0, 0 },
		{ TEXT("return_to_main_road"), -5968, 150, 0, 0, 0 },
		{ TEXT("before_breakwater"), -8110, 148, 0, 0, 0 },
		{ TEXT("shot_Breakwater"), -8110, 148, 2, 179, 2 },
		{ TEXT("to_receiver_key"), -9390, 183, 0, 0, 0 },
		{ TEXT("use_receiver_key"), -9390, 183, 3, 166, -28 },
		{ TEXT("over_breakwater"), -9960, 148, 0, 0, 0 },
		{ TEXT("beacon_apron"), -10955, 148, 0, 0, 0 },
		{ TEXT("beacon_inside"), -11221, 148, 0, 0, 0 },
		{ TEXT("shot_BeaconRadio"), -11221, 148, 2, 180, -10 },
	};
}

void AUndertowCharacter::QAProbe(const TCHAR* Label) const
{
	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Camera->GetForwardVector() * InteractDistance;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(UndertowQAProbe), false, this);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) && Hit.GetActor())
	{
		UE_LOG(LogTemp, Log, TEXT("QAR: %s hit=%s dist=%.0f at=%s"), Label,
			*Hit.GetActor()->GetActorNameOrLabel(), Hit.Distance, *Hit.ImpactPoint.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("QAR: %s hit=none within %.0f"), Label, InteractDistance);
	}
}

void AUndertowCharacter::TickQARoute(float DeltaSeconds)
{
	using namespace UndertowRoute;
	QARTime += DeltaSeconds;
	if (QARTime < 2.f && QARIndex == 0 && QARPhase == 0)
	{
		return; // settle after load
	}
	const TConstArrayView<FStep> Route = bQAWorld
		? TConstArrayView<FStep>(WorldSteps) : TConstArrayView<FStep>(Steps);
	if (QARIndex >= Route.Num())
	{
		UE_LOG(LogTemp, Log, TEXT("QAR: route complete loc=%s"), *GetActorLocation().ToString());
		bQARoute = false;
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		return;
	}

	const FStep& S = Route[QARIndex];
	AController* C = GetController();
	auto Next = [this]() { ++QARIndex; QARPhase = 0; QARSegTime = 0.f; };

	if (S.Kind == 0)
	{
		QARSegTime += DeltaSeconds;
		const FVector Loc = GetActorLocation();
		FVector2D Delta(S.X - Loc.X, S.Y - Loc.Y);
		if (Delta.Size() < 25.f)
		{
			UE_LOG(LogTemp, Log, TEXT("QAR: OK %s loc=%s t=%.1fs"), S.Name, *Loc.ToString(), QARSegTime);
			Next();
			return;
		}
		if (QARSegTime > 20.f)
		{
			UE_LOG(LogTemp, Warning, TEXT("QAR: STUCK %s loc=%s target=(%.0f,%.0f)"), S.Name, *Loc.ToString(), S.X, S.Y);
			bQARoute = false;
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			return;
		}
		Delta.Normalize();
		if (C) { C->SetControlRotation(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X)), 0.f)); }
		AddMovementInput(FVector(Delta.X, Delta.Y, 0.f), 1.f);
		return;
	}

	// Probe or shot: face, let the view settle, then act.
	if (C) { C->SetControlRotation(FRotator(S.Pitch, S.Yaw, 0.f)); }
	QARSegTime += DeltaSeconds;
	if (S.Kind == 1 && QARSegTime > 0.5f)
	{
		QAProbe(S.Name);
		UE_LOG(LogTemp, Log, TEXT("QAR: focus at %s = %s"), S.Name, GetFocusedActor() ? *GetFocusedActor()->GetName() : TEXT("none"));
		Next();
	}
	else if (S.Kind == 3 && QARSegTime > 0.55f)
	{
		const AUndertowStoryInteract* Focus = Cast<AUndertowStoryInteract>(GetFocusedActor());
		if (!Focus || Focus->GetKey() != "receiver_key")
		{
			UE_LOG(LogTemp, Error, TEXT("QAR: could not reach receiver key from the path"));
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			bQARoute = false;
			return;
		}
		OnInteractPressed();
		UE_LOG(LogTemp, Display, TEXT("QAR: used the receiver key through the player input path"));
		Next();
	}
	else if (S.Kind == 2)
	{
		if (QARPhase == 0 && QARSegTime > 2.5f)
		{
			const FString File = FPaths::ProjectSavedDir() / TEXT("Screenshots/Route") / FString(S.Name) + TEXT(".png");
			FScreenshotRequest::RequestScreenshot(File, true, false);
			UE_LOG(LogTemp, Log, TEXT("QAR: screenshot %s loc=%s"), *File, *GetActorLocation().ToString());
			QARPhase = 1;
		}
		else if (QARPhase == 1 && QARSegTime > 3.5f)
		{
			Next();
		}
	}
}

void AUndertowCharacter::QAFace(float Yaw)
{
	if (AController* C = GetController())
	{
		C->SetControlRotation(FRotator(0.f, Yaw, 0.f));
	}
}

void AUndertowCharacter::TickQAInteract(float DeltaSeconds)
{
	QAITime += DeltaSeconds;
	if (QAITime < 1.f)
	{
		return; // let focus update for a few frames after each turn
	}
	QAITime = 0.f;

	switch (QAIStep++)
	{
	case 0: QAFace(0.f); break;
	case 1:
		UE_LOG(LogTemp, Log, TEXT("QAI: CLEAR focus=%s"), GetFocusedActor() ? *GetFocusedActor()->GetName() : TEXT("none"));
		OnInteractPressed();
		QAFace(-90.f);
		break;
	case 2:
		UE_LOG(LogTemp, Log, TEXT("QAI: FAR focus=%s"), GetFocusedActor() ? *GetFocusedActor()->GetName() : TEXT("none"));
		OnInteractPressed();
		QAFace(90.f);
		break;
	case 3:
		UE_LOG(LogTemp, Log, TEXT("QAI: BLOCKED focus=%s"), GetFocusedActor() ? *GetFocusedActor()->GetName() : TEXT("none"));
		OnInteractPressed();
		QAFace(0.f);
		break;
	case 4:
		UE_LOG(LogTemp, Log, TEXT("QAI: BACK focus=%s"), GetFocusedActor() ? *GetFocusedActor()->GetName() : TEXT("none"));
		OnInteractPressed();
		break;
	case 5:
		UE_LOG(LogTemp, Log, TEXT("QAI: run complete"));
		bQAInteract = false;
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		break;
	default:
		break;
	}
}

// ---------------- Hiding ----------------

void AUndertowCharacter::SetHiding(bool bInHiding, const FTransform& Where)
{
	bHiding = bInHiding;
	TeleportTo(Where.GetLocation(), Where.Rotator());
	if (AController* C = GetController())
	{
		C->SetControlRotation(Where.Rotator());
		C->SetIgnoreMoveInput(bInHiding);
	}
	if (bInHiding && IsFlashlightLit())
	{
		SetFlashlightState(EFlashlightState::Off); // a lit wardrobe gives you away
	}
	UE_LOG(LogTemp, Log, TEXT("Hide: %s at %s"), bInHiding ? TEXT("enter") : TEXT("exit"), *Where.GetLocation().ToString());
}

void AUndertowCharacter::OnPausePressed()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
		if (AUndertowHUD* H = Cast<AUndertowHUD>(PC->GetHUD())) H->TogglePause();
}

void AUndertowCharacter::OnReadObjectivePressed()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (AUndertowHUD* HUD = Cast<AUndertowHUD>(PC->GetHUD()))
		{
			HUD->ReadObjective();
		}
	}
}

void AUndertowCharacter::Blink()
{
	if (AUndertowCareHome* Care = AUndertowCareHome::Get(this)) Care->PlayerBlink();
}
