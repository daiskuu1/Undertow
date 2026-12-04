#include "UndertowMenu.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"

AUndertowMenuScene::AUndertowMenuScene()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AUndertowMenuScene::BeginPlay()
{
	Super::BeginPlay();
	// Light the 4B window: someone is home.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("UT_FinaleLight")) || It->ActorHasTag(TEXT("UT_FinaleLightLens")))
			It->GetRootComponent()->SetVisibility(true, true);
	}

	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Environment/Staging/M_AmberDiffuser.M_AmberDiffuser"));
	FRandomStream R(7);
	for (int32 i = 0; i < 18; ++i)
	{
		FFly F;
		F.Home = FVector(R.FRandRange(-600.f, -250.f), R.FRandRange(-200.f, 200.f), R.FRandRange(60.f, 200.f));
		F.Phase = FVector(R.FRand(), R.FRand(), R.FRand()) * 6.28f;
		F.Speed = R.FRandRange(0.25f, 0.6f);
		Flies.Add(F);

		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(RootComponent);
		L->SetLightColor(FLinearColor(1.f, 0.85f, 0.35f));
		L->SetIntensity(400.f);
		L->SetAttenuationRadius(220.f);
		L->SetCastShadows(false);
		L->RegisterComponent();
		FlyLights.Add(L);

		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(RootComponent);
		M->SetStaticMesh(Sphere);
		if (Glow) M->SetMaterial(0, Glow);
		M->SetWorldScale3D(FVector(0.045f));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->RegisterComponent();
		FlyGlows.Add(M);
	}

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Cam = GetWorld()->SpawnActor<ACameraActor>(FVector(-780.f, -150.f, 120.f), FRotator(4.f, 12.f, 0.f), P);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetViewTarget(Cam);
		PC->bShowMouseCursor = true;
		PC->bEnableClickEvents = true;
		PC->bEnableMouseOverEvents = true;
		PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
		if (APawn* Pawn = PC->GetPawn()) { Pawn->SetActorHiddenInGame(true); Pawn->DisableInput(PC); }
	}
}

void AUndertowMenuScene::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	for (int32 i = 0; i < Flies.Num(); ++i)
	{
		const FFly& F = Flies[i];
		const float T = Time * F.Speed;
		const FVector Pos = F.Home + FVector(FMath::Sin(T + F.Phase.X) * 60.f, FMath::Cos(T * 0.8f + F.Phase.Y) * 50.f, FMath::Sin(T * 1.3f + F.Phase.Z) * 25.f);
		const float Pulse = 0.35f + 0.65f * FMath::Square(FMath::Max(0.f, FMath::Sin(Time * 1.7f + F.Phase.X * 3.f)));
		FlyLights[i]->SetWorldLocation(Pos);
		FlyLights[i]->SetIntensity(450.f * Pulse);
		FlyGlows[i]->SetWorldLocation(Pos);
		FlyGlows[i]->SetVisibility(Pulse > 0.4f);
	}
	// Slow push-in with a little drift; loops gently.
	if (Cam)
	{
		const float S = FMath::Fmod(Time, 60.f) / 60.f;
		Cam->SetActorLocation(FVector(-780.f + 120.f * S, -150.f + FMath::Sin(Time * 0.1f) * 20.f, 120.f + FMath::Sin(Time * 0.07f) * 8.f));
	}
}

// ---------------- Menu HUD ----------------

void AUndertowMenuHUD::BeginPlay()
{
	Super::BeginPlay();
	Opened = GetWorld()->GetTimeSeconds();
}

void AUndertowMenuHUD::Button(FName Id, const FString& Label, float X, float Y, float W, float H, float Scale)
{
	const bool bHot = Hover == Id;
	DrawRect(FLinearColor(0.02f, 0.02f, 0.025f, bHot ? 0.85f : 0.68f), X, Y, W, H);
	DrawRect(FLinearColor(0.55f, 0.06f, 0.05f, bHot ? 0.9f : 0.35f), X, Y, 4.f * Scale, H); // red edge
	float TW, TH; GetTextSize(Label, TW, TH, GEngine->GetLargeFont(), 3.0f * Scale);
	DrawText(Label, bHot ? FLinearColor(1.f, 0.93f, 0.85f) : FLinearColor(0.82f, 0.8f, 0.76f), X + 36.f * Scale, Y + (H - TH) * 0.5f, GEngine->GetLargeFont(), 3.0f * Scale);
	AddHitBox(FVector2D(X, Y), FVector2D(W, H), Id, true);
}

void AUndertowMenuHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;
	const float W = Canvas->ClipX, H = Canvas->ClipY, S = H / 720.f;
	const float Now = GetWorld()->GetTimeSeconds();
	const float FadeIn = FMath::Clamp((Now - Opened) / 2.5f, 0.f, 1.f);

	// Vignette band on the left so text reads over the scene.
	DrawRect(FLinearColor(0, 0, 0, 0.45f * FadeIn), 0, 0, W * 0.42f, H);

	// Title: deep blood red with a faint flicker.
	const float Flick = 0.88f + 0.12f * FMath::Abs(FMath::Sin(Now * 7.3f) * FMath::Sin(Now * 2.1f));
	DrawText(TEXT("UNDERTOW"), FLinearColor(0.62f * Flick, 0.04f, 0.035f, FadeIn), 120.f * S, 95.f * S, GEngine->GetLargeFont(), 7.5f * S);

	const float BX = 120.f * S, BW = 420.f * S, BH = 84.f * S;
	if (!bOptions)
	{
		Button("Play", TEXT("GRAJ"), BX, 230.f * S, BW, BH, S);
		Button("Options", TEXT("OPCJE"), BX, 340.f * S, BW, BH, S);
		Button("Quit", TEXT("WYJDZ"), BX, 450.f * S, BW, BH, S);
	}
	else
	{
		DrawText(TEXT("Sterowanie:  WASD  ruch   |   Mysz  rozgladanie"), FLinearColor(0.8f, 0.78f, 0.72f), BX, 240.f * S, GEngine->GetMediumFont(), 2.0f * S);
		DrawText(TEXT("F  latarka   |   E  uzyj   |   Q  wstrzymaj oddech"), FLinearColor(0.8f, 0.78f, 0.72f), BX, 275.f * S, GEngine->GetMediumFont(), 2.0f * S);
		Button("ResetSave", TEXT("NOWA GRA (reset)"), BX, 330.f * S, BW, BH, S);
		Button("Back", TEXT("WROC"), BX, 440.f * S, BW, BH, S);
	}
	if (FadeIn < 1.f) DrawRect(FLinearColor(0, 0, 0, 1.f - FadeIn), 0, 0, W, H);
#if !UE_BUILD_SHIPPING
	static int32 ShotState = 0;
	if (FParse::Param(FCommandLine::Get(), TEXT("UndertowMenuShot")))
	{
		if (ShotState == 0 && Now - Opened > 6.f) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/MainMenu.png"), true, false); ShotState = 1; }
		else if (ShotState == 1 && Now - Opened > 8.f) { ShotState = 2; UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false); }
	}
#endif
}

void AUndertowMenuHUD::NotifyHitBoxClick(FName BoxName)
{
	if (BoxName == "Play")
	{
		UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/L_Undertow_Staging"), true, TEXT("Play"));
	}
	else if (BoxName == "Options") bOptions = true;
	else if (BoxName == "Back") bOptions = false;
	else if (BoxName == "ResetSave")
	{
		GConfig->SetInt(TEXT("Undertow.Progress"), TEXT("Night"), 1, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
		bOptions = false;
	}
	else if (BoxName == "Quit")
	{
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}
}
