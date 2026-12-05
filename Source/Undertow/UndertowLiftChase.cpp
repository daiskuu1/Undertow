#include "UndertowLiftChase.h"
#include "UndertowTenant.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr float DoorSlide = 128.f;     // each leaf slides this far to close
	constexpr float RideDepth = 2380.f;    // car floor travel down the shaft
	constexpr float EnterRadius = 110.f;   // how close to the car centre counts as "inside"
}

AUndertowLiftChase::AUndertowLiftChase()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	auto MakeArm = [this, Cyl](const TCHAR* Name)
	{
		UStaticMeshComponent* A = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		A->SetupAttachment(Root);
		A->SetStaticMesh(Cyl);
		A->SetRelativeScale3D(FVector(0.09f, 0.09f, 1.1f)); // long, thin, wrong-looking arm
		A->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		A->SetVisibility(false);
		return A;
	};
	ArmL = MakeArm(TEXT("ArmL"));
	ArmR = MakeArm(TEXT("ArmR"));

	Alarm = CreateDefaultSubobject<UPointLightComponent>(TEXT("Alarm"));
	Alarm->SetupAttachment(Root);
	Alarm->SetLightColor(FLinearColor(1.f, .08f, .05f));
	Alarm->SetIntensity(0.f);
	Alarm->SetAttenuationRadius(650.f);
}

AUndertowLiftChase* AUndertowLiftChase::Begin(UObject* WorldContext, AUndertowTenant* InTenant)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) return nullptr;
	AUndertowLiftChase* Chase = World->SpawnActorDeferred<AUndertowLiftChase>(AUndertowLiftChase::StaticClass(), FTransform::Identity);
	if (!Chase) return nullptr;
	Chase->Tenant = InTenant;
	UGameplayStatics::FinishSpawningActor(Chase, FTransform::Identity);
	return Chase;
}

bool AUndertowLiftChase::FindTagged(FName Tag, TArray<AActor*>& Out) const
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag)) Out.Add(*It);
	}
	return Out.Num() > 0;
}

void AUndertowLiftChase::BeginPlay()
{
	Super::BeginPlay();
	TArray<AActor*> Found;
	if (FindTagged(TEXT("UT_LiftCar"), Found))
	{
		for (AActor* A : Found) { Car.Add(A); CarStart.Add(A->GetActorLocation()); }
	}
	Found.Reset();
	if (FindTagged(TEXT("UT_LiftDoorL"), Found)) { DoorL = Found[0]; }
	Found.Reset();
	if (FindTagged(TEXT("UT_LiftDoorR"), Found)) { DoorR = Found[0]; }
	Found.Reset();
	if (FindTagged(TEXT("UT_LiftInside"), Found)) Inside = Found[0]->GetActorLocation();
	Found.Reset();
	if (FindTagged(TEXT("UT_LiftCall"), Found)) Call = Found[0]->GetActorLocation();
	Found.Reset();

	// Doors start open: slide each leaf out of the opening.
	if (DoorL.IsValid()) { DoorLOpen = DoorL->GetActorLocation() - FVector(DoorSlide, 0, 0); DoorL->SetActorLocation(DoorLOpen); }
	if (DoorR.IsValid()) { DoorROpen = DoorR->GetActorLocation() + FVector(DoorSlide, 0, 0); DoorR->SetActorLocation(DoorROpen); }

	SetActorLocation(Call);
	Alarm->SetWorldLocation(Inside + FVector(0, 0, 160));

	// Release the Tenant behind the player.
	if (AUndertowTenant* T = Tenant.Get())
	{
		FVector Spawn = Call + FVector(-1700.f, 820.f, -96.f);
		Found.Reset();
		if (FindTagged(TEXT("UT_LiftChaseSpawn"), Found)) Spawn = Found[0]->GetActorLocation();
		T->PlaceAt(Spawn, 0.f);
		T->SetState(ETenantState::Hunt);
	}
	UE_LOG(LogTemp, Log, TEXT("LiftChase: hunt started (car parts %d, doors %d/%d)"), Car.Num(), DoorL.IsValid(), DoorR.IsValid());
}

void AUndertowLiftChase::SetPhase(EPhase P)
{
	Phase = P;
	PhaseTime = 0.f;
	static const TCHAR* Names[] = { TEXT("Chase"), TEXT("DoorsClose"), TEXT("Grab"), TEXT("Descend"), TEXT("Done") };
	UE_LOG(LogTemp, Log, TEXT("LiftChase: phase %s"), Names[(int32)P]);
}

void AUndertowLiftChase::Shake(float Scale)
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		const float J = Scale * 1.6f;
		PC->AddPitchInput(FMath::FRandRange(-J, J));
		PC->AddYawInput(FMath::FRandRange(-J, J));
	}
}

void AUndertowLiftChase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PhaseTime += DeltaSeconds;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Player = PC ? PC->GetPawn() : nullptr;
	AUndertowTenant* T = Tenant.Get();
	if (!Player) return;

	auto SetDoors = [this](float Closed) // 0 = open, 1 = shut
	{
		if (DoorL.IsValid()) DoorL->SetActorLocation(DoorLOpen + FVector(DoorSlide * Closed, 0, -Drop));
		if (DoorR.IsValid()) DoorR->SetActorLocation(DoorROpen - FVector(DoorSlide * Closed, 0, -Drop) - FVector(0, 0, 2 * Drop));
	};

	switch (Phase)
	{
	case EPhase::Chase:
	{
		// Red strobe over the open car so the player knows where to run.
		Alarm->SetIntensity(FMath::Fmod(PhaseTime * 2.f, 1.f) < 0.5f ? 4200.f : 600.f);
		const float ToCar = FVector::Dist2D(Player->GetActorLocation(), Inside);
		if (ToCar < EnterRadius)
		{
			PC->SetIgnoreMoveInput(true);
			SetPhase(EPhase::DoorsClose);
		}
		else if (!T || T->GetState() == ETenantState::Dormant)
		{
			bCaught = true; // director's catch logic put the Tenant away
			SetPhase(EPhase::Done);
		}
		break;
	}
	case EPhase::DoorsClose:
	{
		// Turn the player to face the doorway, the doors start grinding shut.
		const FRotator Want = (Call - Inside).Rotation();
		PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), FRotator(0.f, Want.Yaw, 0.f), DeltaSeconds, 6.f));
		SetDoors(FMath::Clamp(PhaseTime / 2.4f, 0.f, 0.82f)); // jams with a gap
		Alarm->SetIntensity(3000.f);
		if (T)
		{
			// The Tenant sprints the last stretch straight at the gap.
			T->SetState(ETenantState::Dormant);
			T->SetActorHiddenInGame(false);
			const FVector Gap = Call + FVector(0, 0, -96.f);
			const FVector Now = T->GetActorLocation();
			const FVector Next = FMath::VInterpConstantTo(Now, Gap, DeltaSeconds, 720.f);
			T->SetActorLocation(Next);
			T->SetActorRotation(FRotator(0.f, (Inside - Next).Rotation().Yaw, 0.f));
		}
		if (PhaseTime > 2.2f) SetPhase(EPhase::Grab);
		break;
	}
	case EPhase::Grab:
	{
		// Arms force through the gap, the doors buck, the light dies and comes back.
		const float A = FMath::Clamp(PhaseTime / 0.6f, 0.f, 1.f);
		const FVector Mid = (DoorLOpen + DoorROpen) * 0.5f;
		for (int32 i = 0; i < 2; ++i)
		{
			UStaticMeshComponent* Arm = i == 0 ? ArmL : ArmR;
			Arm->SetVisibility(true);
			const float Claw = FMath::Sin(PhaseTime * (17.f + i * 5.f)) * 18.f;
			const FVector Base = Mid + FVector((i == 0 ? -14.f : 14.f), 30.f, 150.f + i * 30.f);
			const FVector Reach = Base + FVector(Claw, -60.f - 70.f * A, -10.f * i);
			Arm->SetWorldLocation((Base + Reach) * 0.5f);
			Arm->SetWorldRotation(FRotationMatrix::MakeFromZ(Reach - Base).Rotator());
		}
		SetDoors(0.82f - 0.12f * FMath::Abs(FMath::Sin(PhaseTime * 11.f)));
		Alarm->SetIntensity(FMath::Fmod(PhaseTime * 7.f, 1.f) < 0.3f ? 0.f : 5200.f);
		Shake(0.6f);
		if (PhaseTime > 3.0f)
		{
			// Car lurches down; the arms are torn out of the gap.
			ArmL->SetVisibility(false);
			ArmR->SetVisibility(false);
			if (T) { T->SetActorHiddenInGame(true); }
			if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.6f, 0.f, 0.25f, FLinearColor::White);
			SetPhase(EPhase::Descend);
		}
		break;
	}
	case EPhase::Descend:
	{
		// Drop: a sudden free-fall lurch, then a slow controlled descent into the dark.
		const float Rate = PhaseTime < 0.5f ? 900.f : 260.f;
		const float Step = FMath::Min(Rate * DeltaSeconds, RideDepth - Drop);
		Drop += Step;
		for (int32 i = 0; i < Car.Num(); ++i)
		{
			if (Car[i].IsValid()) Car[i]->SetActorLocation(CarStart[i] - FVector(0, 0, Drop));
		}
		SetDoors(1.f);
		Player->AddActorWorldOffset(FVector(0, 0, -Step), false);
		Alarm->SetWorldLocation(Inside + FVector(0, 0, 160.f - Drop));
		Alarm->SetIntensity(PhaseTime < 0.5f ? 0.f : 900.f);
		if (PhaseTime < 0.6f) Shake(0.9f);
		if (Drop >= RideDepth - 1.f)
		{
			PC->SetIgnoreMoveInput(false);
			Alarm->SetIntensity(0.f);
			SetPhase(EPhase::Done);
		}
		break;
	}
	case EPhase::Done:
		break;
	}
}
