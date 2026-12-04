#include "UndertowCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UndertowInteractable.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"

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
	Flashlight->SetRelativeLocation(FVector(10.f, 15.f, -10.f));
	Flashlight->SetInnerConeAngle(12.f);
	Flashlight->SetOuterConeAngle(28.f);
	Flashlight->SetAttenuationRadius(2000.f);
	Flashlight->SetVisibility(false);
}

void AUndertowCharacter::BeginPlay()
{
	Super::BeginPlay();
	DefaultCapacitySeconds = BatteryCapacitySeconds;
	BatteryRemainingSeconds = BatteryCapacitySeconds;
	Flashlight->SetIntensity(FullIntensity);
	SetFlashlightState(EFlashlightState::Off);

#if UE_BUILD_SHIPPING
	bQARun = false; // QA flag is ignored in Shipping: it can never drive the pawn or quit the game
#else
	bQARun = FParse::Param(FCommandLine::Get(), TEXT("UndertowQA"));
	bQAInteract = FParse::Param(FCommandLine::Get(), TEXT("UndertowQAInteract"));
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
	PlayerInputComponent->BindAction("Interact", IE_Pressed, this, &AUndertowCharacter::OnInteractPressed);
}

void AUndertowCharacter::MoveForward(float Value)
{
	if (Value != 0.f) AddMovementInput(GetActorForwardVector(), Value);
}

void AUndertowCharacter::MoveRight(float Value)
{
	if (Value != 0.f) AddMovementInput(GetActorRightVector(), Value);
}

void AUndertowCharacter::Turn(float Value)   { AddControllerYawInput(Value * LookSensitivity); }
void AUndertowCharacter::LookUp(float Value) { AddControllerPitchInput(Value * LookSensitivity); }

void AUndertowCharacter::ToggleFlashlight()
{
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

void AUndertowCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateFocus(); // clears focus on look-away, range, blockers or destroyed targets

	if (bQARun)
	{
		TickQA(DeltaSeconds);
	}
	if (bQAInteract)
	{
		TickQAInteract(DeltaSeconds);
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

	switch (NewState)
	{
	case EFlashlightState::On:
		Flashlight->SetIntensity(FullIntensity);
		Flashlight->SetVisibility(true);
		break;
	case EFlashlightState::Dim:
		Flashlight->SetIntensity(FullIntensity * DimIntensityScale);
		Flashlight->SetVisibility(true);
		break;
	default:
		Flashlight->SetVisibility(false);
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
	// Re-trace at press time so stale focus can never fire through a wall or out of range.
	AActor* Target = TraceForInteractable();
	SetFocus(Target);
	if (!Target)
	{
		UE_LOG(LogTemp, Log, TEXT("Interact: press, no valid target"));
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("Interact: press -> %s"), *Target->GetName());
	IUndertowInteractable::Execute_Interact(Target, this);
}

// ---------------- QA-only scripted run (-UndertowQA) ----------------

void AUndertowCharacter::QAShot(const TCHAR* Name)
{
	const FString File = FPaths::ProjectSavedDir() / TEXT("Screenshots/QA") / FString(Name) + TEXT(".png");
	FScreenshotRequest::RequestScreenshot(File, false, false);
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
