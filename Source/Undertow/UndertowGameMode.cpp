#include "UndertowGameMode.h"
#include "UndertowCharacter.h"
#include "UndertowCareHome.h"
#include "UndertowNightDirector.h"
#include "UndertowAudioDirector.h"
#include "UndertowHUD.h"
#include "UndertowMenu.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AUndertowGameMode::AUndertowGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	DefaultPawnClass = AUndertowCharacter::StaticClass();
	HUDClass = AUndertowHUD::StaticClass();
}

void AUndertowGameMode::StartPlay()
{
	Super::StartPlay();
	if (GetWorld()->GetMapName().EndsWith(TEXT("L_CareHome")))
	{
		GetWorld()->SpawnActor<AUndertowCareHome>();
	}
	if (bMenu)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			PC->bShowMouseCursor = true;
			PC->bEnableClickEvents = true;
			PC->bEnableMouseOverEvents = true;
			PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
			if (APawn* Pawn = PC->GetPawn())
			{
				Pawn->SetActorHiddenInGame(true);
				Pawn->DisableInput(PC);
			}
		}
		GetWorld()->SpawnActor<AUndertowMenuScene>();
	}
	if ((bMenu || bCampaign) && !AUndertowAudioDirector::Get(this))
	{
		GetWorld()->SpawnActor<AUndertowAudioDirector>();
	}
	if (bCampaign && !AUndertowNightDirector::Get(this))
	{
		GetWorld()->SpawnActor<AUndertowNightDirector>();
	}
	if (bCampaign)
	{
		PlaceRain();
	}
}

void AUndertowGameMode::PlaceRain()
{
	const ATargetPoint* Marker = nullptr;
	for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("UT_EntranceRain")))
		{
			Marker = *It;
			break;
		}
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Environment/Staging/M_ExteriorRain.M_ExteriorRain"));
	if (!Marker || !Cube || !Material)
	{
		return;
	}
	const FVector Entrance = Marker->GetActorLocation();
	Rain = NewObject<UInstancedStaticMeshComponent>(this);
	Rain->SetMobility(EComponentMobility::Movable);
	Rain->SetStaticMesh(Cube);
	Rain->SetMaterial(0, Material);
	Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Rain->SetCastShadow(false);
	Rain->RegisterComponent();
	Rain->SetWorldLocation(Entrance);

	constexpr int32 Count = 330;
	FRandomStream Random(1203);
	RainDrops.Reserve(Count);
	RainSpeeds.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		RainSpeeds.Add(Random.FRandRange(580.f, 890.f));
		const FVector Point(Random.FRandRange(-750.f, -255.f), Random.FRandRange(-347.f, 347.f),
			Random.FRandRange(-170.f, 255.f));
		const float Width = Random.FRandRange(.004f, .0075f);
		const FVector Scale(Width, Width, Random.FRandRange(.12f, .29f));
		RainDrops.Emplace(FRotator(2.f, 0.f, 4.f), Point, Scale);
	}
	Rain->AddInstances(RainDrops, false, false, false);
	SetActorTickEnabled(true);
}

void AUndertowGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Rain && Player && Player->GetActorLocation().X < 270.f && Player->GetActorLocation().Z < 400.f)
	{
		MoveRain(DeltaSeconds);
	}
}

void AUndertowGameMode::MoveRain(float DeltaSeconds)
{
	for (int32 Index = 0; Index < RainDrops.Num(); ++Index)
	{
		FVector Point = RainDrops[Index].GetTranslation();
		Point.Z -= RainSpeeds[Index] * DeltaSeconds;
		Point.X -= 27.f * DeltaSeconds;
		Point.Y += 44.f * DeltaSeconds;
		if (Point.Z < -176.f) Point.Z += 432.f;
		if (Point.X < -750.f) Point.X += 495.f;
		if (Point.Y > 347.f) Point.Y -= 694.f;
		RainDrops[Index].SetTranslation(Point);
	}
	Rain->BatchUpdateInstancesTransforms(0, RainDrops, false, true, true);
}

void AUndertowGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	bMenu = MapName.EndsWith(TEXT("L_Title")) || MapName.EndsWith(TEXT("L_CareHomeTitle"));
	bCampaign = MapName.EndsWith(TEXT("L_Undertow_Staging"));
	if (bMenu)
	{
		HUDClass = AUndertowMenuHUD::StaticClass();
		DefaultPawnClass = nullptr;
	}
	UE_LOG(LogTemp, Log, TEXT("GameMode: %s mode"), bMenu ? TEXT("menu") : TEXT("play"));
}
