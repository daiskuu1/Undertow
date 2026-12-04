#include "UndertowMenu.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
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

	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Environment/TitleSet/M_Title_firefly.M_Title_firefly"));
	FRandomStream R(7);
	for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("UT_MenuCamera")))
		{
			CameraOrigin = It->GetActorLocation();
		}
		else if (It->ActorHasTag(TEXT("UT_MenuAim")))
		{
			CameraAim = It->GetActorLocation();
		}
		else if (Sphere && It->ActorHasTag(TEXT("UT_MenuFirefly")))
		{
			FFly& Fly = Flies.AddDefaulted_GetRef();
			Fly.Home = It->GetActorLocation();
			Fly.Phase = FVector(R.FRand(), R.FRand(), R.FRand()) * UE_TWO_PI;
			Fly.Speed = R.FRandRange(0.25f, 0.6f);

			UStaticMeshComponent* GlowMesh = NewObject<UStaticMeshComponent>(this);
			GlowMesh->SetupAttachment(RootComponent);
			GlowMesh->SetStaticMesh(Sphere);
			if (Glow)
			{
				GlowMesh->SetMaterial(0, Glow);
			}
			GlowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			GlowMesh->SetCastShadow(false);
			GlowMesh->RegisterComponent();
			GlowMesh->SetWorldLocation(Fly.Home);
			GlowMesh->SetWorldScale3D(FVector(0.024f));
			FlyGlows.Add(GlowMesh);
		}
	}

	if (CameraOrigin.IsNearlyZero() || CameraAim.IsNearlyZero())
	{
		UE_LOG(LogTemp, Warning, TEXT("Menu: missing camera markers in the title map."));
		return;
	}

	Cam = GetWorld()->SpawnActor<ACameraActor>(CameraOrigin, (CameraAim - CameraOrigin).Rotation());
	if (!Cam)
	{
		return;
	}
	UCameraComponent* Camera = Cam->GetCameraComponent();
	Camera->SetFieldOfView(77.f);
	FPostProcessSettings& Exposure = Camera->PostProcessSettings;
	Exposure.bOverride_AutoExposureMethod = true;
	Exposure.AutoExposureMethod = AEM_Manual;
	Exposure.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Exposure.AutoExposureApplyPhysicalCameraExposure = false;
	Exposure.bOverride_AutoExposureBias = true;
	Exposure.AutoExposureBias = -4.25f;
	Exposure.bOverride_BloomIntensity = true;
	Exposure.BloomIntensity = 0.22f;
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetViewTarget(Cam);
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
		const FVector Pos = F.Home + FVector(FMath::Sin(T + F.Phase.X) * 55.f,
			FMath::Cos(T * 0.8f + F.Phase.Y) * 41.f, FMath::Sin(T * 1.3f + F.Phase.Z) * 22.f);
		const float Pulse = 0.25f + 0.75f * FMath::Square(FMath::Max(0.f, FMath::Sin(Time + F.Phase.X)));
		FlyGlows[i]->SetWorldLocation(Pos);
		FlyGlows[i]->SetWorldScale3D(FVector(0.060f * Pulse));
	}
	// Slow push-in with a little drift; loops gently.
	if (Cam)
	{
		const FVector Pos = CameraOrigin + FVector(FMath::Sin(Time * 0.07f) * 92.f,
			FMath::Sin(Time * 0.08f) * 57.f, FMath::Sin(Time * 0.06f) * 16.f);
		Cam->SetActorLocationAndRotation(Pos, (CameraAim - Pos).Rotation());
	}
}

// ---------------- Menu HUD ----------------

void AUndertowMenuHUD::BeginPlay()
{
	Super::BeginPlay();
	Opened = GetWorld()->GetTimeSeconds();
	TitleArt = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Art/T_TitleMenu.T_TitleMenu"));
	MenuFont = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Art/F_Grenze_Regular_Font.F_Grenze_Regular_Font"));
}

void AUndertowMenuHUD::Button(FName Id, const FString& Label, float X, float Y, float W, float H, float Scale)
{
	// Options/back rows in Grenze, same restrained hover as the art labels.
	const bool bHot = Hover == Id;
	DrawText(Label, bHot ? FLinearColor(0.95f, 0.92f, 0.86f) : FLinearColor(0.7f, 0.68f, 0.64f),
		X, Y, MenuFont ? MenuFont.Get() : GEngine->GetLargeFont(), 1.6f * Scale);
	if (bHot) DrawRect(FLinearColor(0.6f, 0.06f, 0.05f, 0.9f), X - 18.f * Scale, Y + H * 0.35f, 6.f * Scale, 6.f * Scale);
	AddHitBox(FVector2D(X - 24.f * Scale, Y - 8.f * Scale), FVector2D(W, H), Id, true);
}

void AUndertowMenuHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	// Left shadow so the art's black pixels melt into the scene; scene stays visible on the right.
	for (int32 i = 0; i < 24; ++i) DrawRect(FLinearColor(0, 0, 0, 0.92f * (1.f - i / 24.f)), W * 0.025f * i, 0, W * 0.025f, H);
	// Fit David's 1280x720 art into the viewport without stretching (letterbox/pillarbox).
	const float S = FMath::Min(W / 1280.f, H / 720.f);
	const float OX = (W - 1280.f * S) * 0.5f, OY = (H - 720.f * S) * 0.5f;
	auto Rect = [&](float X0, float Y0, float X1, float Y1) { return FBox2D(FVector2D(OX + X0 * S, OY + Y0 * S), FVector2D(OX + X1 * S, OY + Y1 * S)); };
	if (!bOptions)
	{
		if (TitleArt)
		{
			DrawTexture(TitleArt, OX, OY, 1280.f * S, 720.f * S, 0, 0, 1, 1, FLinearColor::White, BLEND_Additive);
		}
		// Generous hitboxes around the native label bounds.
		const struct { FName Id; FBox2D B; } Items[] = {
			{ "Play", Rect(200, 225, 470, 328) }, { "Options", Rect(190, 385, 480, 488) }, { "Quit", Rect(190, 518, 490, 636) } };
		for (const auto& It : Items)
		{
			AddHitBox(It.B.Min, It.B.GetSize(), It.Id, true);
			if (Hover == It.Id) // single restrained cue: small red mark left of the label
				DrawRect(FLinearColor(0.6f, 0.06f, 0.05f, 0.95f), It.B.Min.X + 22.f * S, It.B.GetCenter().Y - 4.f * S, 8.f * S, 8.f * S);
		}
	}
	else
	{
		UFont* F = MenuFont ? MenuFont.Get() : GEngine->GetLargeFont();
		const FLinearColor C(0.78f, 0.76f, 0.71f);
		DrawText(TEXT("Opcje"), FLinearColor(0.62f, 0.05f, 0.04f), OX + 143.f * S, OY + 96.f * S, F, 2.4f * S);
		DrawText(TEXT("WASD – ruch    mysz – rozglądanie"), C, OX + 150.f * S, OY + 210.f * S, F, 1.2f * S);
		DrawText(TEXT("F – latarka    E – użyj    Q – wstrzymaj oddech"), C, OX + 150.f * S, OY + 245.f * S, F, 1.2f * S);
		DrawText(TEXT("Tab – pokaż cel    Esc – pauza"), C, OX + 150.f * S, OY + 280.f * S, F, 1.2f * S);
		Button("ResetSave", TEXT("Nowa gra (od pierwszej nocy)"), OX + 150.f * S, OY + 330.f * S, 460.f * S, 50.f * S, S);
		Button("Back", TEXT("Wróć"), OX + 150.f * S, OY + 410.f * S, 300.f * S, 50.f * S, S);
	}
#if !UE_BUILD_SHIPPING
	static int32 ShotState = 0;
	const float Now = GetWorld()->GetTimeSeconds();
	FString Hov;
	if (FParse::Value(FCommandLine::Get(), TEXT("UndertowMenuHover="), Hov)) Hover = FName(*Hov);
	if (FParse::Param(FCommandLine::Get(), TEXT("UndertowMenuShot")))
	{
		if (ShotState == 0 && Now - Opened > 3.f) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/MainMenu_A.png"), true, false); ShotState = 1; }
		else if (ShotState == 1 && Now - Opened > 9.f) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/MainMenu_B.png"), true, false); ShotState = 3; }
		else if (ShotState == 3 && Now - Opened > 11.f) { ShotState = 2; UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false); }
	}
	FString MenuFlow;
	const float Elapsed = Now - Opened;
	if (FParse::Value(FCommandLine::Get(), TEXT("UndertowMenuFlow="), MenuFlow)
		&& ShotState < 3 && Elapsed > 2.f + ShotState * 0.75f)
	{
		const bool bQuit = MenuFlow == TEXT("quit");
		const FName Names[] = { TEXT("Options"), TEXT("Back"), bQuit ? FName("Quit") : FName("Play") };
		const FVector2D ButtonCenters[] = { {330.f, 432.f}, {220.f, 434.f}, {330.f, bQuit ? 576.f : 275.f} };
		const FName Expected = Names[ShotState];
		const FVector2D Point = ButtonCenters[ShotState] * S + FVector2D(OX, OY);
		const FHUDHitBox* Hit = GetHitBoxAtCoordinates(Point);
		++ShotState;
		if (!Hit || Hit != GetHitBoxWithName(Expected) || !UpdateAndDispatchHitBoxClickEvents(Point, IE_Pressed))
		{
			UE_LOG(LogTemp, Error, TEXT("Menu QA: FAIL %s hitbox"), *Expected.ToString());
			ShotState = 3;
		}
		else
		{
			UE_LOG(LogTemp, Display, TEXT("Menu QA: PASS %s hitbox"), *Expected.ToString());
		}
	}
#endif
}

void AUndertowMenuHUD::NotifyHitBoxClick(FName BoxName)
{
	UE_LOG(LogTemp, Log, TEXT("Menu: hit %s"), *BoxName.ToString());
	if (BoxName == "Play")
	{
		UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/L_Undertow_Staging"), true, TEXT("Play"));
	}
	else if (BoxName == "Options") bOptions = true;
	else if (BoxName == "Back") bOptions = false;
	else if (BoxName == "ResetSave")
	{
		GConfig->SetInt(TEXT("Undertow.Progress"), TEXT("Night"), 1, GGameUserSettingsIni);
		GConfig->SetInt(TEXT("Undertow.Progress"), TEXT("CheckpointStep"), 0, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
		bOptions = false;
	}
	else if (BoxName == "Quit")
	{
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}
}
