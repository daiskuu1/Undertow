#include "UndertowCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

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
}

void AUndertowCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindAxis("MoveForward", this, &AUndertowCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &AUndertowCharacter::MoveRight);
	PlayerInputComponent->BindAxis("Turn", this, &AUndertowCharacter::Turn);
	PlayerInputComponent->BindAxis("LookUp", this, &AUndertowCharacter::LookUp);
	PlayerInputComponent->BindAction("Flashlight", IE_Pressed, this, &AUndertowCharacter::ToggleFlashlight);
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
	BatteryCapacitySeconds = CapacitySeconds > 0.f ? CapacitySeconds : DefaultCapacitySeconds;
	BatteryRemainingSeconds = BatteryCapacitySeconds;
	SetFlashlightState(EFlashlightState::Off);
}
