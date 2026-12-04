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
	// Light the 4B window: someone is home.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("UT_FinaleLight")) || It->ActorHasTag(TEXT("UT_FinaleLightLens")))
			It->GetRootComponent()->SetVisibility(true, true);
	}

	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Environment/Staging/M_AmberDiffuser.M_AmberDiffuser"));
	FRandomStream R(7);
	for (int32 i = 0; i < 7; ++i)
	{
		FFly F;
		F.Home = FVector(R.FRandRange(-500.f, -200.f), R.FRandRange(-60.f, 240.f), R.FRandRange(40.f, 180.f));
		F.Phase = FVector(R.FRand(), R.FRand(), R.FRand()) * 6.28f;
		F.Speed = R.FRandRange(0.25f, 0.6f);
		Flies.Add(F);

		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(RootComponent);
		L->SetLightColor(FLinearColor(1.f, 0.85f, 0.35f));
		L->SetIntensity(40.f);
		L->SetAttenuationRadius(220.f);
		L->SetCastShadows(false);
		L->RegisterComponent();
		FlyLights.Add(L);

		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(RootComponent);
		M->SetStaticMesh(Sphere);
		if (Glow) M->SetMaterial(0, Glow);
		M->SetWorldScale3D(FVector(0.02f));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->RegisterComponent();
		FlyGlows.Add(M);
	}

	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Cam = GetWorld()->SpawnActor<ACameraActor>(FVector(-1100.f, -620.f, 90.f), FRotator(3.f, 8.f, 0.f), P);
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
		FlyLights[i]->SetIntensity(45.f * Pulse);
		FlyGlows[i]->SetWorldLocation(Pos);
		FlyGlows[i]->SetVisibility(Pulse > 0.4f);
	}
	// Slow push-in with a little drift; loops gently.
	if (Cam)
	{
		const float S = FMath::Fmod(Time, 60.f) / 60.f;
		Cam->SetActorLocation(FVector(-1100.f + 40.f * FMath::Sin(Time * 0.05f), -620.f + FMath::Sin(Time * 0.08f) * 15.f, 90.f + FMath::Sin(Time * 0.07f) * 8.f));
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
	// Options/back rows in Grenze, same restrained hover as the art labels.
	UFont* F = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Art/F_Grenze_Regular_Font.F_Grenze_Regular_Font"));
	const bool bHot = Hover == Id;
	DrawText(Label, bHot ? FLinearColor(0.95f, 0.92f, 0.86f) : FLinearColor(0.7f, 0.68f, 0.64f), X, Y, F ? F : GEngine->GetLargeFont(), 1.6f * Scale);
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
	static UTexture2D* Art = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Art/T_TitleMenu.T_TitleMenu"));
	if (!bOptions)
	{
		if (Art) DrawTexture(Art, OX, OY, 1280.f * S, 720.f * S, 0, 0, 1, 1, FLinearColor::White, BLEND_Additive);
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
		UFont* F = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Art/F_Grenze_Regular_Font.F_Grenze_Regular_Font"));
		const FLinearColor C(0.78f, 0.76f, 0.71f);
		DrawText(TEXT("Opcje"), FLinearColor(0.62f, 0.05f, 0.04f), OX + 143.f * S, OY + 96.f * S, F, 2.4f * S);
		DrawText(TEXT("WASD – ruch    mysz – rozglądanie"), C, OX + 150.f * S, OY + 210.f * S, F, 1.2f * S);
		DrawText(TEXT("F – latarka    E – użyj    Q – wstrzymaj oddech    Esc – pauza"), C, OX + 150.f * S, OY + 245.f * S, F, 1.2f * S);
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
	FString Click;
	if (FParse::Value(FCommandLine::Get(), TEXT("UndertowMenuClick="), Click) && Now - Opened > 2.f && ShotState < 9)
	{ ShotState = 9; UE_LOG(LogTemp, Log, TEXT("Menu: click %s"), *Click); NotifyHitBoxClick(FName(*Click)); }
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
		GConfig->Flush(false, GGameUserSettingsIni);
		bOptions = false;
	}
	else if (BoxName == "Quit")
	{
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}
}
