#include "UndertowHUD.h"
#include "UndertowCharacter.h"
#include "UndertowTenant.h"
#include "UndertowNightDirector.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

static float FadeAlpha(float Age, float Hold) { return Age < Hold ? FMath::Clamp(Age / 0.4f, 0.f, 1.f) : FMath::Clamp(1.f - (Age - Hold) / 1.5f, 0.f, 1.f); }

void AUndertowHUD::BeginPlay()
{
	Super::BeginPlay();
	TextFont = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Art/F_Grenze_Regular_Font.F_Grenze_Regular_Font"));
	NoteFont = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Art/F_Grenze_Italic_Font.F_Grenze_Italic_Font"));
	SetMenuInput(false);
	TryBind();
}

void AUndertowHUD::TryBind()
{
	if (bBound) return;
	if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this))
	{
		N->OnObjectiveChanged.AddDynamic(this, &AUndertowHUD::HandleObjective);
		N->OnStoryText.AddDynamic(this, &AUndertowHUD::HandleStory);
		N->OnNightChanged.AddDynamic(this, &AUndertowHUD::HandleNight);
		N->OnEnding.AddDynamic(this, &AUndertowHUD::HandleEnding);
		HandleObjective(N->GetObjective());
		HandleNight(N->GetNight());
		bBound = true;
	}
}

void AUndertowHUD::HandleObjective(const FText& In) { Objective = In; ObjectiveShownAt = GetWorld()->GetTimeSeconds(); }
void AUndertowHUD::HandleStory(FName Key, const FText& Text) { Story = Text; StoryKey = Key; StoryShownAt = GetWorld()->GetTimeSeconds(); }
void AUndertowHUD::HandleNight(int32 Night) { NightShown = Night; NightShownAt = GetWorld()->GetTimeSeconds(); }
void AUndertowHUD::HandleEnding(EUndertowEnding In) { Ending = In; EndingAt = GetWorld()->GetTimeSeconds(); SetMenuInput(true); }

void AUndertowHUD::ReadObjective()
{
	if (!bPaused && EndingAt < 0.f)
	{
		ObjectiveShownAt = GetWorld()->GetTimeSeconds() - 0.4f;
	}
}

void AUndertowHUD::SetMenuInput(bool bMenu)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC) return;
	PC->bShowMouseCursor = bMenu;
	PC->bEnableClickEvents = bMenu;
	PC->bEnableMouseOverEvents = bMenu;
	if (bMenu)
	{
		PC->SetInputMode(FInputModeGameAndUI()
			.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
			.SetHideCursorDuringCapture(false));
		return;
	}
	PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
		Viewport->SetMouseLockMode(EMouseLockMode::LockOnCapture);
		Viewport->SetHideCursorDuringCapture(true);
	}
}

void AUndertowHUD::TogglePause()
{
	if (const AUndertowNightDirector* Director = AUndertowNightDirector::Get(this);
		EndingAt >= 0.f || (Director && Director->IsEndingSequence()))
	{
		return;
	}
	bPaused = !bPaused;
	UGameplayStatics::SetGamePaused(this, bPaused);
	SetMenuInput(bPaused);
}

void AUndertowHUD::Button(FName Id, const FString& Label, float X, float Y, float W, float H, float S)
{
	const bool bHot = Hover == Id;
	UFont* UseF = TextFont ? TextFont.Get() : GEngine->GetLargeFont();
	float TW, TH; GetTextSize(Label, TW, TH, UseF, 1.6f * S);
	if (bHot) DrawRect(FLinearColor(0.6f, 0.06f, 0.05f, 0.9f), X, Y + (H - 8.f * S) * 0.5f, 8.f * S, 8.f * S);
	DrawText(Label, bHot ? FLinearColor(0.95f, 0.92f, 0.86f) : FLinearColor(0.7f, 0.68f, 0.64f), X + 24.f * S, Y + (H - TH) * 0.5f, UseF, 1.6f * S);
	AddHitBox(FVector2D(X, Y), FVector2D(W, H), Id, true);
}

void AUndertowHUD::DrawHUD()
{
	Super::DrawHUD();
	TryBind();
	if (!Canvas) return;
	const float Now = GetWorld()->GetRealTimeSeconds() > 0 ? GetWorld()->GetTimeSeconds() : 0.f;
	const float W = Canvas->ClipX, H = Canvas->ClipY, S = H / 720.f;
	UFont* Med = TextFont ? TextFont.Get() : GEngine->GetMediumFont();
	UFont* Big = Med;
	UFont* Note = NoteFont ? NoteFont.Get() : Med;
	// Crisp text: rasterise the font at the real pixel size instead of scaling a small bitmap.
	const auto Crisp = [this](const FString& Str, const FLinearColor& Color, float X, float Y, UFont* F, float Scale, bool bShadow = true)
	{
		const FSlateFontInfo Info(F, FMath::Max(10, FMath::RoundToInt(18.f * Scale)));
		FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Str), Info, Color);
		if (bShadow) { Item.EnableShadow(FLinearColor(0, 0, 0, 0.75f * Color.A), FVector2D(1.5f, 1.5f)); }
		Canvas->DrawItem(Item);
	};
	const AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));

	// ---- Ending / credits screen ----
	if (EndingAt >= 0.f)
	{
		const float A = FMath::Clamp((GetWorld()->GetTimeSeconds() - EndingAt) / 2.f, 0.f, 1.f);
		DrawRect(FLinearColor(0, 0, 0, A), 0, 0, W, H);
		const FString Line = Ending == EUndertowEnding::Open4B
			? TEXT("Nazajutrz wywieszono listę nazwisk.")
			: TEXT("Za lasem taśma dobiegła końca. Głos nie.");
		const auto DrawCredit = [this, W, H, S, Med](const FText& Text, float LineY, int32 PointSize, const FLinearColor& Color)
		{
			const FSlateFontInfo Font(Med, FMath::Max(12, FMath::RoundToInt(PointSize * S)));
			FCanvasTextItem Item(FVector2D(W * 0.5f, H * LineY), Text, Font, Color);
			Item.bCentreX = true;
			Canvas->DrawItem(Item);
		};
		DrawCredit(FText::FromString(TEXT("UNDERTOW")), 0.19f, 49, FLinearColor(0.76f, 0.055f, 0.043f, A));
		DrawCredit(FText::FromString(Line), 0.40f, 26, FLinearColor(0.9f, 0.87f, 0.8f, A));
		DrawCredit(FText::FromString(TEXT("Stworzone przez Jakuba oraz Juliana")),
			0.53f, 29, FLinearColor(0.89f, 0.85f, 0.77f, A));
		if (A >= 1.f)
		{
			const FLinearColor MenuColor = Hover == "Menu"
				? FLinearColor(0.9f, 0.64f, 0.47f) : FLinearColor(0.72f, 0.70f, 0.66f);
			DrawCredit(FText::FromString(TEXT("Menu")), 0.82f, 22, MenuColor);
			AddHitBox(FVector2D(W * 0.5f - 115.f * S, H * 0.8f), FVector2D(230.f * S, 60.f * S), "Menu", true);
		}
		return;
	}
	if (const AUndertowNightDirector* Director = AUndertowNightDirector::Get(this);
		Director && Director->IsEndingSequence())
	{
		return;
	}

	// ---- Objective ----
	const float Since = Now - ObjectiveShownAt; const float OA = Since < 1.5f ? 1.f : 0.82f; // always visible, brighter right after a change
	if (OA > 0.f && !Objective.IsEmpty())
	{
		Crisp(Objective.ToString(), FLinearColor(0.92f, 0.89f, 0.82f, OA), 40.f * S, 40.f * S, Med, 1.15f * S);
	}

	// ---- Waypoint: small, subtle diamond with distance ----
	if (AUndertowNightDirector* WD = AUndertowNightDirector::Get(this))
	{
		FVector Goal;
		APawn* Me = GetOwningPawn();
		if (Me && WD->GetWaypoint(Goal))
		{
			const float Dist = FVector::Dist(Me->GetActorLocation(), Goal) / 100.f;
			FVector Screen = Project(Goal + FVector(0, 0, 40));
			const bool bBehind = Screen.Z <= 0.f;
			float X = FMath::Clamp(Screen.X, 24.f * S, W - 24.f * S);
			float Y = FMath::Clamp(Screen.Y, 24.f * S, H - 60.f * S);
			if (bBehind) { X = W - X; Y = H - 70.f * S; }
			const float A = Dist < 2.5f ? 0.f : 0.55f;
			if (A > 0.f)
			{
				const float R = 5.f * S;
				const FLinearColor Ink(0.92f, 0.88f, 0.74f, A);
				DrawLine(X, Y - R, X + R, Y, Ink, 1.5f); DrawLine(X + R, Y, X, Y + R, Ink, 1.5f);
				DrawLine(X, Y + R, X - R, Y, Ink, 1.5f); DrawLine(X - R, Y, X, Y - R, Ink, 1.5f);
				Crisp(FString::Printf(TEXT("%d m"), FMath::RoundToInt(Dist)), FLinearColor(0.85f, 0.82f, 0.74f, A * 0.8f),
					X - 10.f * S, Y + 8.f * S, Med, 0.7f * S);
			}
		}
	}

	// ---- Night title card ----
	const float NA = FadeAlpha(Now - NightShownAt, 3.f);
	if (NA > 0.f && NightShown > 0)
	{
		const FString T = FString::Printf(TEXT("Noc %d"), NightShown);
		float TW, TH; GetTextSize(T, TW, TH, Big, 2.f * S);
		Crisp(T, FLinearColor(0.86f, 0.82f, 0.74f, NA * 0.85f), (W - TW) * 0.5f, H * 0.18f, Big, 2.2f * S);
	}

	if (P)
	{
		// Reticle + prompt
		DrawRect(FLinearColor(1, 1, 1, 0.4f), W * 0.5f - 2.f, H * 0.5f - 2.f, 4.f, 4.f);
		const FText Prompt = P->GetFocusPrompt();
		if (!Prompt.IsEmpty())
		{
			const FString Str = FString::Printf(TEXT("E  %s"), *Prompt.ToString());
			float TW, TH; GetTextSize(Str, TW, TH, Med, 1.15f * S);
			Crisp(Str, FLinearColor(0.94f, 0.91f, 0.84f, 0.95f), (W - TW) * 0.5f, H * 0.55f, Med, 1.1f * S);
		}

		// Battery bar, bottom-left
		const float Bat = P->GetBatteryPercent();
		const bool bDim = P->GetFlashlightState() == EFlashlightState::Dim || P->GetFlashlightState() == EFlashlightState::Dead;
		const float BX = 40.f * S, BY = H - 60.f * S, BW = 110.f * S, BH = 3.f * S;
		DrawRect(FLinearColor(0, 0, 0, 0.35f), BX, BY, BW, BH);
		DrawRect(bDim ? FLinearColor(0.7f, 0.08f, 0.06f, 0.9f) : FLinearColor(0.8f, 0.76f, 0.62f, 0.55f), BX, BY, BW * Bat, BH);

		// Breath meter while hiding
		if (P->IsHiding())
		{
			const float Br = P->GetBreathPercent();
			const float MX = (W - 300.f * S) * 0.5f, MY = H * 0.93f;
			if (AUndertowTenant::AnyListening(this))
			{
				const TCHAR* Cue = TEXT("Wstrzymaj oddech");
				float CueWidth, CueHeight;
				GetTextSize(Cue, CueWidth, CueHeight, Big, 1.6f * S);
				DrawText(Cue, FLinearColor(0.78f, 0.14f, 0.10f, 0.96f),
					(W - CueWidth) * 0.5f, H * 0.42f, Big, 1.6f * S);
			}
			DrawText(TEXT("Q"), FLinearColor(0.85f, 0.83f, 0.78f, 0.7f), MX - 22.f * S, MY - 9.f * S, Med, 1.1f * S);
			DrawRect(FLinearColor(0, 0, 0, 0.4f), MX, MY, 300.f * S, 3.f * S);
			DrawRect(P->IsHoldingBreath() ? FLinearColor(0.6f, 0.75f, 0.85f, 0.9f) : FLinearColor(0.5f, 0.5f, 0.5f, 0.6f), MX, MY, 300.f * S * Br, 3.f * S);
		}
	}

	// ---- Story panel ----
	const bool bDeath = StoryKey == "death";
	const float SA = FadeAlpha(Now - StoryShownAt, bDeath ? 2.f : 9.f);
	if (SA > 0.f && !Story.IsEmpty() && (bDeath || !P || !P->IsHiding()))
	{
		const float FontScale = (bDeath ? 1.65f : 1.48f) * S;
		UFont* Font = bDeath ? Med : Note;
		const float TextLimit = FMath::Min(440.f * S, W * 0.43f);
		TArray<FString> Words;
		Story.ToString().ParseIntoArrayWS(Words);
		TArray<FString> Lines;
		FString Line;
		float LineHeight = 0.f;
		for (const FString& Word : Words)
		{
			const FString Candidate = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
			float Width, Height;
			GetTextSize(Candidate, Width, Height, Font, FontScale);
			LineHeight = FMath::Max(LineHeight, Height);
			if (Width > TextLimit && !Line.IsEmpty())
			{
				Lines.Add(Line);
				Line = Word;
			}
			else
			{
				Line = Candidate;
			}
		}
		if (!Line.IsEmpty()) Lines.Add(Line);

		const float Leading = LineHeight + 4.f * S;
		const float PaperWidth = TextLimit + 33.f * S;
		const float PaperHeight = Leading * Lines.Num() + 26.f * S;
		const float X = W - PaperWidth - 40.f * S;
		const float Y = H - PaperHeight - 49.f * S;
		const FLinearColor Ink = bDeath ? FLinearColor(0.86f, 0.80f, 0.71f, SA) : FLinearColor(0.12f, 0.1f, 0.08f, SA);
		if (bDeath)
		{
			DrawRect(FLinearColor(0, 0, 0, 0.9f * SA), 0, 0, W, H);
		}
		else
		{
			DrawRect(FLinearColor(0.77f, 0.72f, 0.61f, 0.86f * SA), X, Y, PaperWidth, PaperHeight);
		}
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			float Width, Height;
			GetTextSize(Lines[Index], Width, Height, Font, FontScale);
			const float TextX = bDeath ? (W - Width) * 0.5f : X + 16.f * S;
			const float TextY = (bDeath ? H * 0.48f : Y + 12.f * S) + Index * Leading;
			DrawText(Lines[Index], Ink, TextX, TextY, Font, FontScale);
		}
	}

	// ---- Pause menu ----
	if (bPaused)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.7f), 0, 0, W, H);
		DrawText(TEXT("Pauza"), FLinearColor(0.62f, 0.05f, 0.04f), 120.f * S, 110.f * S, Big, 2.4f * S);
		Button("Resume", TEXT("Wznów"), 120.f * S, 230.f * S, 380.f * S, 76.f * S, S);
		Button("Restart", TEXT("Zacznij noc od nowa"), 120.f * S, 330.f * S, 380.f * S, 76.f * S, S);
		Button("Menu", TEXT("Menu"), 120.f * S, 430.f * S, 380.f * S, 76.f * S, S);
	}
}

void AUndertowHUD::NotifyHitBoxClick(FName Box)
{
	if (Box == "Resume") TogglePause();
	else if (Box == "Restart")
	{
		TogglePause();
		if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this)) N->RestartNight();
	}
	else if (Box == "Menu")
	{
		UGameplayStatics::SetGamePaused(this, false);
		UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/L_Title"));
	}
}
