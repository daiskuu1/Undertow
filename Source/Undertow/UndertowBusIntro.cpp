#include "UndertowBusIntro.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

#define LOCTEXT_NAMESPACE "UndertowBusIntro"

namespace
{
	// The intro lives far away from the block so it never overlaps the main map.
	const FVector IntroOrigin(0.f, 400000.f, 0.f);
	TWeakObjectPtr<APawn> HandBackPawn;

	UMaterialInterface* Mat(const TCHAR* Path)
	{
		return LoadObject<UMaterialInterface>(nullptr, Path);
	}
}

AUndertowBusIntro::AUndertowBusIntro()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);

	DriverCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("DriverCamera"));
	DriverCamera->SetupAttachment(Body);
	DriverCamera->SetRelativeLocation(FVector(330.f, -60.f, 210.f)); // driver seat, front-left
	DriverCamera->SetFieldOfView(82.f);

	auto MakeHeadlight = [this](const TCHAR* Name, float Y)
	{
		USpotLightComponent* L = CreateDefaultSubobject<USpotLightComponent>(Name);
		L->SetupAttachment(Body);
		L->SetRelativeLocation(FVector(560.f, Y, 90.f));
		L->SetRelativeRotation(FRotator(-4.f, 0.f, 0.f));
		L->SetIntensityUnits(ELightUnits::Lumens);
		L->SetIntensity(9000.f);
		L->SetInnerConeAngle(14.f);
		L->SetOuterConeAngle(30.f);
		L->SetAttenuationRadius(6000.f);
		L->SetLightColor(FLinearColor(1.f, .93f, .8f));
		return L;
	};
	HeadlightL = MakeHeadlight(TEXT("HeadlightL"), -95.f);
	HeadlightR = MakeHeadlight(TEXT("HeadlightR"), 95.f);

	CabinLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CabinLight"));
	CabinLight->SetupAttachment(Body);
	CabinLight->SetRelativeLocation(FVector(0.f, 0.f, 270.f));
	CabinLight->SetIntensity(1400.f);
	CabinLight->SetAttenuationRadius(700.f);
	CabinLight->SetLightColor(FLinearColor(.75f, .85f, 1.f));
	CabinLight->SetCastShadows(false);
}

AUndertowBusIntro* AUndertowBusIntro::Begin(UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	APlayerController* PC = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	if (!PC) return nullptr;
	HandBackPawn = PC->GetPawn();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AUndertowBusIntro* Bus = World->SpawnActor<AUndertowBusIntro>(IntroOrigin, FRotator::ZeroRotator, P);
	if (!Bus) return nullptr;
	if (APawn* Old = HandBackPawn.Get())
	{
		Old->SetActorHiddenInGame(true);
		Old->SetActorTickEnabled(false);
	}
	PC->Possess(Bus);
	PC->SetViewTarget(Bus);
	UE_LOG(LogTemp, Log, TEXT("BusIntro: started"));
	return Bus;
}

UStaticMeshComponent* AUndertowBusIntro::Box(USceneComponent* Parent, const FVector& Center, const FVector& Size,
	UMaterialInterface* Material, const TCHAR* Shape, const FRotator& Rot, bool bCollide)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape));
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(Mesh);
	C->SetupAttachment(Parent);
	C->SetRelativeLocation(Center);
	C->SetRelativeRotation(Rot);
	C->SetRelativeScale3D(Size / 100.f);
	if (Material) C->SetMaterial(0, Material);
	C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	C->RegisterComponent();
	return C;
}

void AUndertowBusIntro::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInterface* Paint = Mat(TEXT("/Game/Environment/Props/PanelVan/M_Van_Paint.M_Van_Paint"));
	UMaterialInterface* Panel = Mat(TEXT("/Game/Environment/Props/PanelVan/M_Van_Panel.M_Van_Panel"));
	UMaterialInterface* Glass = Mat(TEXT("/Game/Environment/Props/PanelVan/M_Van_Glass.M_Van_Glass"));
	UMaterialInterface* Cloth = Mat(TEXT("/Game/Environment/Props/PanelVan/M_Van_Cloth.M_Van_Cloth"));
	UMaterialInterface* Rubber = Mat(TEXT("/Game/Environment/Props/PanelVan/M_Van_Rubber.M_Van_Rubber"));
	UMaterialInterface* Steel = Mat(TEXT("/Game/Environment/Staging/M_DarkSteel.M_DarkSteel"));

	// Bus cabin seen from the driver's seat: floor, dashboard, pillars, roof, seats, wheel.
	Box(Body, FVector(0, 0, 40), FVector(1200, 250, 20), Panel);                    // floor
	Box(Body, FVector(0, 0, 310), FVector(1200, 250, 12), Panel);                   // roof
	Box(Body, FVector(0, -128, 85), FVector(1200, 8, 90), Paint);                   // left lower skin
	Box(Body, FVector(0, 128, 85), FVector(1200, 8, 90), Paint);                    // right lower skin
	for (float X = -540.f; X <= 420.f; X += 160.f)                                   // window pillars
	{
		Box(Body, FVector(X, -128, 220), FVector(14, 8, 170), Paint);
		Box(Body, FVector(X, 128, 220), FVector(14, 8, 170), Paint);
	}
	Box(Body, FVector(-600, 0, 175), FVector(10, 250, 270), Paint);                 // rear wall
	Box(Body, FVector(560, 0, 115), FVector(80, 250, 70), Steel);                   // dashboard
	Box(Body, FVector(595, 0, 230), FVector(6, 240, 150), Glass, TEXT("Cube"), FRotator(-12, 0, 0)); // windscreen
	for (float X = -480.f; X <= 200.f; X += 110.f)                                   // passenger seats
	{
		for (float Y : {-80.f, 80.f})
		{
			Box(Body, FVector(X, Y, 85), FVector(60, 80, 14), Cloth);
			Box(Body, FVector(X - 28, Y, 130), FVector(10, 80, 80), Cloth);
		}
	}
	Wheel = NewObject<USceneComponent>(this);
	Wheel->SetupAttachment(Body);
	Wheel->SetRelativeLocation(FVector(480, -60, 150));
	Wheel->SetRelativeRotation(FRotator(55, 0, 0));
	Wheel->RegisterComponent();
	Box(Wheel, FVector::ZeroVector, FVector(6, 52, 52), Rubber, TEXT("Cylinder"), FRotator(0, 0, 90));
	Box(Wheel, FVector::ZeroVector, FVector(4, 46, 6), Steel);

	BuildRoad();
	BuildTree();
}

void AUndertowBusIntro::BuildRoad()
{
	UMaterialInterface* Asphalt = Mat(TEXT("/Game/Environment/Staging/M_WetAsphalt.M_WetAsphalt"));
	UMaterialInterface* Soil = Mat(TEXT("/Game/Environment/TitleSet/M_TitleForest.M_TitleForest"));
	UMaterialInterface* Pine = Mat(TEXT("/Game/Environment/TitleSet/M_Title_pine1.M_Title_pine1"));
	UMaterialInterface* Bark = Mat(TEXT("/Game/Environment/TitleSet/M_Title_trim.M_Title_trim"));
	UMaterialInterface* Paint = Mat(TEXT("/Game/Environment/Staging/M_PaintedConcrete.M_PaintedConcrete"));
	UMaterialInterface* Iron = Mat(TEXT("/Game/Environment/Staging/M_GalvanizedIron.M_GalvanizedIron"));

	RoadRoot = NewObject<USceneComponent>(this);
	RoadRoot->SetupAttachment(Root);
	RoadRoot->SetUsingAbsoluteLocation(true);
	RoadRoot->SetWorldLocation(IntroOrigin);
	RoadRoot->RegisterComponent();

	const float Half = RoadLength * 0.5f;
	Box(RoadRoot, FVector(Half, 0, -10), FVector(RoadLength + 4000, 700, 20), Asphalt);
	Box(RoadRoot, FVector(Half, 0, -30), FVector(RoadLength + 4000, 16000, 20), Soil);
	FRandomStream R(1987);
	for (float X = 0.f; X < RoadLength; X += 600.f)
	{
		Box(RoadRoot, FVector(X, 0, 1), FVector(300, 12, 2), Paint);             // dashed centre line
		for (float Side : {-1.f, 1.f})
		{
			if (FMath::Fmod(X, 3600.f) < 1.f)                                      // reflector posts
			{
				Box(RoadRoot, FVector(X, Side * 420, 50), FVector(10, 10, 100), Paint);
			}
			for (int32 i = 0; i < 2; ++i)                                         // pine walls on both sides
			{
				const float Y = Side * R.FRandRange(650.f, 3200.f);
				const float H = R.FRandRange(900.f, 1700.f);
				const FVector P(X + R.FRandRange(-250.f, 250.f), Y, 0.f);
				Box(RoadRoot, P + FVector(0, 0, H * 0.25f), FVector(40, 40, H * 0.5f), Bark, TEXT("Cylinder"));
				Box(RoadRoot, P + FVector(0, 0, H * 0.55f), FVector(H * 0.42f, H * 0.42f, H * 0.75f), Pine, TEXT("Cone"));
			}
		}
		if (FMath::Fmod(X, 9000.f) < 1.f && X > 0.f)                              // occasional sodium lamp
		{
			Box(RoadRoot, FVector(X, 450, 220), FVector(14, 14, 440), Iron);
			UPointLightComponent* L = NewObject<UPointLightComponent>(this);
			L->SetupAttachment(RoadRoot);
			L->SetRelativeLocation(FVector(X, 380, 420));
			L->SetIntensity(5000.f);
			L->SetAttenuationRadius(1400.f);
			L->SetLightColor(FLinearColor(1.f, .62f, .3f));
			L->RegisterComponent();
		}
	}
}

void AUndertowBusIntro::BuildTree()
{
	UMaterialInterface* Pine = Mat(TEXT("/Game/Environment/TitleSet/M_Title_pine1.M_Title_pine1"));
	UMaterialInterface* Bark = Mat(TEXT("/Game/Environment/TitleSet/M_Title_trim.M_Title_trim"));
	// The tree stands just off the right shoulder where the bus will be after ~30 s at cruise speed.
	TreeBase = IntroOrigin + FVector(CruiseSpeed * DriveSeconds + 2600.f, 520.f, 0.f);
	TreePivot = NewObject<USceneComponent>(this);
	TreePivot->SetupAttachment(Root);
	TreePivot->SetUsingAbsoluteLocation(true);
	TreePivot->SetUsingAbsoluteRotation(true);
	TreePivot->SetWorldLocation(TreeBase);
	TreePivot->RegisterComponent();
	Box(TreePivot, FVector(0, 0, 900), FVector(70, 70, 1800), Bark, TEXT("Cylinder"));
	for (int32 i = 0; i < 5; ++i)
	{
		const float Z = 900.f + i * 220.f, S = 900.f - i * 150.f;
		Box(TreePivot, FVector(0, 0, Z), FVector(S, S, 520), Pine, TEXT("Cone"));
	}
}

void AUndertowBusIntro::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAxis("MoveForward", this, &AUndertowBusIntro::Throttle);
	Input->BindAxis("MoveRight", this, &AUndertowBusIntro::Steer);
	Input->BindAxis("Turn", this, &AUndertowBusIntro::Look);
	Input->BindAxis("LookUp", this, &AUndertowBusIntro::LookUp);
}

FText AUndertowBusIntro::GetIntroObjective() const
{
	return Phase == EPhase::Driving
		? LOCTEXT("Drive", "Dowieź ostatni kurs do Undertow. Trzymaj się pasa (W/S, A/D).")
		: FText::GetEmpty();
}

void AUndertowBusIntro::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PhaseTime += DeltaSeconds;
	APlayerController* PC = Cast<APlayerController>(GetController());

	switch (Phase)
	{
	case EPhase::Driving:
	{
		DriveTime += DeltaSeconds;
		// The bus keeps rolling on its own; W speeds up a little, S slows down, never stops.
		const float Target = CruiseSpeed * (1.f + 0.25f * ThrottleInput);
		Speed = FMath::FInterpTo(Speed, FMath::Max(Target, 700.f), DeltaSeconds, 0.8f);
		Lateral = FMath::Clamp(Lateral + SteerInput * 260.f * DeltaSeconds, -LaneHalfWidth, LaneHalfWidth);
		// Gentle road wobble so the drive feels alive.
		const float Sway = FMath::Sin(DriveTime * 1.7f) * 0.6f;
		Body->SetRelativeRotation(FRotator(0.f, SteerInput * 3.f, Sway + SteerInput * -1.5f));
		Wheel->SetRelativeRotation(FRotator(55.f, 0.f, SteerInput * 70.f));
		Distance += Speed * DeltaSeconds;
		SetActorLocation(IntroOrigin + FVector(Distance, Lateral, 0.f));
		DriverCamera->SetRelativeRotation(FRotator(LookPitch, LookYaw, 0.f));
		const float ToTree = TreeBase.X - GetActorLocation().X;
		if (DriveTime >= DriveSeconds || ToTree < 3200.f)
		{
			StartTreeCut();
		}
		break;
	}
	case EPhase::TreeCut:
	{
		// Cinematic: camera locked low on the roadside, the pine leans then crashes over the road.
		Distance += Speed * DeltaSeconds * 0.35f;
		SetActorLocation(IntroOrigin + FVector(Distance, Lateral, 0.f));
		const float A = FMath::Clamp((PhaseTime - 0.6f) / 2.2f, 0.f, 1.f);
		TreeAngle = 90.f * A * A; // accelerates as it falls
		TreePivot->SetWorldRotation(FRotator(0.f, 0.f, -TreeAngle)); // topple toward -Y, across the lane
		DriverCamera->SetWorldLocation(TreeBase + FVector(-1700.f, -900.f, 160.f));
		DriverCamera->SetWorldRotation((TreeBase + FVector(0, -300, 700.f * (1.f - A)) - DriverCamera->GetComponentLocation()).Rotation());
		if (A >= 1.f && PC && PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraShake(nullptr, 1.f); // harmless if no shake class
		}
		if (PhaseTime > 3.4f)
		{
			Phase = EPhase::Crash;
			PhaseTime = 0.f;
			DriverCamera->SetRelativeLocation(FVector(330.f, -60.f, 210.f));
			DriverCamera->SetRelativeRotation(FRotator::ZeroRotator);
			UE_LOG(LogTemp, Log, TEXT("BusIntro: tree down"));
		}
		break;
	}
	case EPhase::Crash:
	{
		// Back in the seat: hard braking into the trunk, the cabin lurches and the lights fail.
		Speed = FMath::FInterpTo(Speed, 0.f, DeltaSeconds, 3.5f);
		Distance = FMath::Min(Distance + Speed * DeltaSeconds, TreeBase.X - IntroOrigin.X - 650.f);
		SetActorLocation(IntroOrigin + FVector(Distance, Lateral, 0.f));
		const float Jolt = FMath::Exp(-PhaseTime * 3.f) * 9.f;
		Body->SetRelativeRotation(FRotator(-Jolt, FMath::Sin(PhaseTime * 31.f) * Jolt * 0.3f, FMath::Sin(PhaseTime * 23.f) * Jolt * 0.5f));
		const bool bFlicker = PhaseTime > 0.5f && FMath::Fmod(PhaseTime * 9.f, 1.f) < 0.45f;
		CabinLight->SetVisibility(PhaseTime < 0.5f || (bFlicker && PhaseTime < 1.8f));
		HeadlightL->SetVisibility(PhaseTime < 1.2f);
		if (PhaseTime > 0.4f && PC && PC->PlayerCameraManager && PhaseTime - DeltaSeconds <= 0.4f)
		{
			PC->PlayerCameraManager->StartCameraFade(0.f, 0.f, 0.05f, FLinearColor::White, false, false);
		}
		if (PhaseTime > 2.4f)
		{
			Phase = EPhase::FadeOut;
			PhaseTime = 0.f;
			if (PC && PC->PlayerCameraManager)
			{
				PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, 1.6f, FLinearColor::Black, false, true);
			}
		}
		break;
	}
	case EPhase::FadeOut:
		if (PhaseTime > 2.0f) FinishIntro();
		break;
	case EPhase::Done:
		break;
	}
}

void AUndertowBusIntro::StartTreeCut()
{
	Phase = EPhase::TreeCut;
	PhaseTime = 0.f;
	UE_LOG(LogTemp, Log, TEXT("BusIntro: tree cutscene after %.1fs"), DriveTime);
}

void AUndertowBusIntro::FinishIntro()
{
	Phase = EPhase::Done;
	APlayerController* PC = Cast<APlayerController>(GetController());
	APawn* Player = HandBackPawn.Get();
	if (PC && Player)
	{
		Player->SetActorHiddenInGame(false);
		Player->SetActorTickEnabled(true);
		PC->Possess(Player);
		PC->SetViewTarget(Player);
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 2.5f, FLinearColor::Black, false, false);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("BusIntro: handed control back"));
	SetLifeSpan(0.2f);
}

#undef LOCTEXT_NAMESPACE
