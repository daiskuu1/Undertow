#include "UndertowHUD.h"
#include "UndertowCharacter.h"
#include "UndertowCareHome.h"
#include "UndertowTenant.h"
#include "UndertowNightDirector.h"
#include "Application/SlateApplicationBase.h"
#include "CanvasItem.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"

static float FadeAlpha(float Age, float Hold) { return Age < Hold ? FMath::Clamp(Age / 0.4f, 0.f, 1.f) : FMath::Clamp(1.f - (Age - Hold) / 1.5f, 0.f, 1.f); }

void AUndertowHUD::BeginPlay()
{
	Super::BeginPlay();
	TextFont = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Art/F_Grenze_Regular_Font.F_Grenze_Regular_Font"));
	NoteFont = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Art/F_Grenze_Italic_Font.F_Grenze_Italic_Font"));
	if (GetWorld()->GetMapName().EndsWith(TEXT("L_CareHome")))
	{
		CareGlyphs = LoadObject<UTexture2D>(nullptr, TEXT("/Game/CareHome/UI/T_CareGlyphs.T_CareGlyphs"));
	}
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
		Viewport->SetMouseLockMode(EMouseLockMode::LockAlways);
		Viewport->SetHideCursorDuringCapture(true);
	}
}

void AUndertowHUD::RestoreGameplayCapture()
{
	const APlayerController* PC = GetOwningPlayerController();
	const UGameViewportClient* GameViewport = GetWorld()->GetGameViewport();
	const FViewport* Viewport = GameViewport ? GameViewport->Viewport : nullptr;
	if (!Viewport || !PC || PC->bShowMouseCursor)
	{
		bGameViewportFocused = false;
		bGameViewportCaptured = false;
		return;
	}
	const bool bFocused = Viewport->HasFocus();
	const bool bCaptured = Viewport->HasMouseCapture();
	if (bFocused && !bCaptured && (!bGameViewportFocused || bGameViewportCaptured))
	{
		SetMenuInput(false);
	}
	bGameViewportFocused = bFocused;
	bGameViewportCaptured = bCaptured;
}

void AUndertowHUD::TogglePause()
{
	if (AUndertowCareHome* Care = AUndertowCareHome::Get(this))
	{
		if (Care->IsEnding()) return;
		if (Care->HasNote())
		{
			Care->CloseNote();
			return;
		}
	}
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
	RestoreGameplayCapture();
	if (!Canvas) return;
	if (const AUndertowCareHome* Care = AUndertowCareHome::Get(this))
	{
		DrawCareHome(*Care);
		return;
	}
	TryBind();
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

void AUndertowHUD::DrawCareHome(const AUndertowCareHome& Care)
{
	const float Width = Canvas->ClipX;
	const float Height = Canvas->ClipY;
	const float Scale = FMath::Min(Width / 1280.f, Height / 720.f);
	const float Mid = Width * 0.5f;
	UFont* Regular = TextFont ? TextFont.Get() : GEngine->GetLargeFont();
	UFont* Italic = NoteFont ? NoteFont.Get() : Regular;
	const FLinearColor Ink(0.90f, 0.86f, 0.78f);
	const FLinearColor Muted(0.67f, 0.65f, 0.60f);
	const auto Text = [&](const FText& Value, float X, float Y, float Size, const FLinearColor& Color, bool bCenter, UFont* Font)
	{
		FCanvasTextItem Item(FVector2D(X, Y), Value,
			FSlateFontInfo(Font, FMath::Max(12, FMath::RoundToInt(Size * Scale))), Color);
		Item.bCentreX = bCenter;
		Item.EnableShadow(FLinearColor(0, 0, 0, 0.74f), FVector2D(1.f, 1.f));
		Canvas->DrawItem(Item);
	};
	const auto Action = [&](FName Id, const TCHAR* Label, float X, float Y, bool bCenter = false)
	{
		const float W = 235.f * Scale;
		Text(FText::FromString(Label), X, Y, 25.f,
			Hover == Id ? FLinearColor(0.96f, 0.71f, 0.53f) : Ink, bCenter, Regular);
		AddHitBox(FVector2D(bCenter ? X - W * 0.5f : X - 8.f * Scale, Y - 7.f * Scale),
			FVector2D(W, 44.f * Scale), Id, true);
	};

	const float Blackout = Care.GetBlackout();
	if (Blackout > 0.f) DrawRect(FLinearColor(0, 0, 0, Blackout), 0.f, 0.f, Width, Height);
	const float White = Care.GetWhiteout();
	if (White > 0.f) DrawRect(FLinearColor(1.f, 0.99f, 0.96f, White), 0.f, 0.f, Width, Height);
	if (Care.InCredits())
	{
		if (!bCareCreditsInput)
		{
			bCareCreditsInput = true;
			SetMenuInput(true);
		}
		Text(NSLOCTEXT("CareHome", "Title", "UNDERTOW"), Mid, Height * 0.30f, 52.f,
			FLinearColor(0.78f, 0.20f, 0.16f), true, Regular);
		Text(NSLOCTEXT("CareHome", "Credits", "Stworzone przez Jakuba oraz Juliana"),
			Mid, Height * 0.51f, 27.f, Ink, true, Regular);
		Action("Menu", TEXT("Wróć do menu"), Mid, Height * 0.75f, true);
		return;
	}

	if (Care.IsEnding())
	{
		Text(Care.GetMorningLine(), Mid, Height * 0.85f, 26.f, Ink, true, Regular);
		return;
	}

	if (bPaused)
	{
		DrawRect(FLinearColor(0.018f, 0.019f, 0.021f, 0.92f), 0, 0, Width, Height);
		const float X = Mid - 210.f * Scale;
		Text(NSLOCTEXT("CareHome", "Pause", "Pauza"), X, Height * 0.26f, 45.f, Ink, false, Regular);
		Action("Resume", TEXT("Wznów"), X, Height * 0.42f);
		Action("Restart", TEXT("Zacznij od początku"), X, Height * 0.50f);
		Action("Menu", TEXT("Wróć do menu"), X, Height * 0.58f);
		return;
	}

	if (Care.InCableMenu())
	{
		if (!bCableInput) { bCableInput = true; SetMenuInput(true); }
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.78f), 0.f, 0.f, Width, Height);
		Text(NSLOCTEXT("CareHome", "Cables", "Połącz przewody tego samego koloru"), Mid, Height * 0.17f, 28.f, Ink, true, Regular);
		const FLinearColor Col[4] = { FLinearColor(0.8f, 0.15f, 0.1f), FLinearColor(0.15f, 0.4f, 0.85f),
			FLinearColor(0.9f, 0.75f, 0.15f), FLinearColor(0.2f, 0.7f, 0.3f) };
		const float LX = Mid - 260.f * Scale, RX = Mid + 260.f * Scale;
		const auto Y = [&](int32 i) { return Height * 0.32f + i * 85.f * Scale; };
		float MX = 0.f, MY = 0.f;
		if (APlayerController* PC = GetOwningPlayerController()) PC->GetMousePosition(MX, MY);
		for (int32 i = 0; i < 4; ++i)
		{
			DrawRect(Col[i], LX - 110.f * Scale, Y(i) - 6.f * Scale, 110.f * Scale, 12.f * Scale);
			DrawRect(CableSel == i ? FLinearColor::White : FLinearColor(0.75f, 0.6f, 0.4f), LX - 4.f * Scale, Y(i) - 9.f * Scale, 14.f * Scale, 18.f * Scale);
			AddHitBox(FVector2D(LX - 30.f * Scale, Y(i) - 24.f * Scale), FVector2D(60.f * Scale, 48.f * Scale), FName(*FString::Printf(TEXT("CabL%d"), i)), true);
			int32 CabOwner = 0;
			for (int32 k = 0; k < 4; ++k) if (Care.CablePerm(k) == i) CabOwner = k;
			DrawRect(Col[CabOwner], RX, Y(i) - 6.f * Scale, 110.f * Scale, 12.f * Scale);
			DrawRect(FLinearColor(0.75f, 0.6f, 0.4f), RX - 10.f * Scale, Y(i) - 9.f * Scale, 14.f * Scale, 18.f * Scale);
			AddHitBox(FVector2D(RX - 30.f * Scale, Y(i) - 24.f * Scale), FVector2D(60.f * Scale, 48.f * Scale), FName(*FString::Printf(TEXT("CabR%d"), i)), true);
		}
		for (int32 i = 0; i < 4; ++i)
			if (Care.CableDone(i)) DrawLine(LX + 10.f * Scale, Y(i), RX - 10.f * Scale, Y(Care.CablePerm(i)), Col[i], 7.f * Scale);
		if (CableSel >= 0) DrawLine(LX + 10.f * Scale, Y(CableSel), MX, MY, Col[CableSel], 6.f * Scale);
		Text(NSLOCTEXT("CareHome", "CablesHint", "Chwyć koniec przewodu po lewej i przeciągnij go do gniazda po prawej"),
			Mid, Height * 0.8f, 19.f, Muted, true, Regular);
		return;
	}
	else if (bCableInput) { bCableInput = false; CableSel = -1; SetMenuInput(false); }
	if (Care.AtOpening()) return;
	if (Care.HasNote())
	{
		const float NoteWidth = 666.f * Scale;
		const float Padding = 36.f * Scale;
		const float LineHeight = 30.f * Scale;
		const FSlateFontInfo BodyFont(Italic, FMath::Max(12, FMath::RoundToInt(24.f * Scale)));
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplicationBase::Get().GetRenderer()->GetFontMeasureService();
		TArray<FString> Paragraphs;
		Care.GetNoteBody().ToString().ParseIntoArrayLines(Paragraphs, false);
		TArray<FString> Lines;
		for (const FString& Paragraph : Paragraphs)
		{
			TArray<FString> Words;
			Paragraph.ParseIntoArrayWS(Words);
			FString Line;
			for (const FString& Word : Words)
			{
				const FString Joined = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
				if (!Line.IsEmpty() && Measure->Measure(FStringView(Joined), BodyFont).X > NoteWidth - 2.f * Padding)
				{
					Lines.Add(Line);
					Line = Word;
				}
				else
				{
					Line = Joined;
				}
			}
			Lines.Add(Line);
		}
		const float NoteHeight = 170.f * Scale + Lines.Num() * LineHeight;
		const float X = (Width - NoteWidth) * 0.5f;
		const float Y = (Height - NoteHeight) * 0.5f;
		DrawRect(FLinearColor(0, 0, 0, 0.42f), 0, 0, Width, Height);
		DrawRect(FLinearColor(0, 0, 0, 0.38f), X + 4.f * Scale, Y + 6.f * Scale, NoteWidth, NoteHeight);
		DrawRect(FLinearColor(0.031f, 0.027f, 0.022f, 0.98f), X, Y, NoteWidth, NoteHeight);
		DrawRect(FLinearColor(0.23f, 0.19f, 0.14f, 0.8f), X + Padding, Y + 74.f * Scale, NoteWidth - 2.f * Padding, FMath::Max(1.f, Scale));
		Text(Care.GetNoteTitle(), X + Padding, Y + 22.f * Scale, 30.f, Ink, false, Regular);
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			Text(FText::FromString(Lines[Index]), X + Padding, Y + 96.f * Scale + Index * LineHeight, 24.f, Ink, false, Italic);
		}
		Text(NSLOCTEXT("CareHome", "Close", "E   Odłóż"), X + Padding, Y + NoteHeight - 45.f * Scale, 21.f, Muted, false, Regular);
		return;
	}

	{
		const FText Obj = Care.GetObjective();
		const float Age = Care.GetObjectiveAge();
		const float A = FMath::Clamp(Age / 0.8f, 0.f, 1.f);
		const float Glow = 1.f - FMath::Clamp(Age / 4.f, 0.f, 1.f);
		const float BX = 32.f * Scale, BY = 30.f * Scale;
		const float OW = FMath::Max(430.f * Scale, FSlateApplicationBase::Get().GetRenderer()->GetFontMeasureService()->Measure(
			Obj.ToString(), FSlateFontInfo(Regular, FMath::Max(12, FMath::RoundToInt(21.f * Scale)))).X + 44.f * Scale);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.48f * A), BX, BY, OW, 62.f * Scale);
		DrawRect(FLinearColor(0.62f, 0.12f, 0.09f, (0.55f + 0.45f * Glow) * A), BX, BY, 3.f * Scale, 62.f * Scale);
		Text(NSLOCTEXT("CareHome", "ObjHead", "CEL"), BX + 16.f * Scale, BY + 7.f * Scale, 15.f, FLinearColor(0.72f, 0.30f, 0.24f, A), false, Regular);
		Text(Obj, BX + 16.f * Scale, BY + 27.f * Scale, 21.f, FLinearColor(0.93f, 0.89f, 0.82f, A), false, Regular);
	}
	if (Care.ShowBlinkHint())
		Text(NSLOCTEXT("CareHome", "BlinkHint", "B   Mrugnij"), Mid, Height * 0.9f, 18.f, FLinearColor(0.8f, 0.78f, 0.72f, Care.GetDryEye()), true, Regular);
	{
		const float X = 32.f * Scale, Y = Height - 52.f * Scale, W = 200.f * Scale, Hh = 9.f * Scale;
		const float V = FMath::Clamp(Care.GetSanity(), 0.f, 1.f);
		Text(NSLOCTEXT("CareHome", "Sanity", "Poczytalność"), X, Y - 30.f * Scale, 15.f, FLinearColor(0.78f, 0.72f, 0.62f, 0.75f), false, Regular);
		DrawRect(FLinearColor(0.05f, 0.04f, 0.03f, 0.75f), X - 3.f * Scale, Y - 3.f * Scale, W + 6.f * Scale, Hh + 6.f * Scale);
		DrawRect(FLinearColor(0.32f, 0.26f, 0.18f, 0.6f), X - 2.f * Scale, Y - 2.f * Scale, W + 4.f * Scale, 1.f);
		DrawRect(FLinearColor(0.32f, 0.26f, 0.18f, 0.6f), X - 2.f * Scale, Y + Hh + 1.f * Scale, W + 4.f * Scale, 1.f);
		DrawRect(FLinearColor(0.42f, 0.2f, 0.14f, 0.85f), X, Y, W * V, Hh);
		for (int32 i = 0; i < 14; ++i)  // satin streaks
			DrawRect(FLinearColor(1.f, 0.9f, 0.75f, 0.05f + 0.04f * (i % 2)), X + i * W / 14.f, Y, 1.f, Hh * V > 0 ? Hh : 0.f);
		DrawRect(FLinearColor(1.f, 0.95f, 0.85f, 0.10f), X, Y, W * V, Hh * 0.35f);
	}
	if (Care.GetObjectiveAge() > 30.f)
	{
		FVector Goal; const APawn* Me = GetOwningPawn();
		if (Me && Care.GetTargetLocation(Goal))
		{
			const FVector From = Me->GetActorLocation() - FVector(0.f, 0.f, 86.f);
			const FVector Dir = (FVector(Goal.X, Goal.Y, From.Z) - From).GetSafeNormal();
			const float T = GetWorld()->GetTimeSeconds();
			for (int32 i = 1; i <= 6; ++i)
			{
				const FVector P = Project(From + Dir * (60.f + i * 45.f));
				const float A = 0.06f * (1.f - i / 7.f) * (0.6f + 0.4f * FMath::Sin(T * 1.5f - i * 0.6f));
				if (P.Z > 0.f) DrawRect(FLinearColor(1.f, 0.78f, 0.5f, A), P.X - 10.f * Scale, P.Y - 2.f * Scale, 20.f * Scale, 4.f * Scale);
			}
		}
	}
	{
		// Insanity brain: appears when overstressed, fills with colour from the bottom as insanity grows.
		const float Ins = FMath::Clamp(Care.GetInsanity(), 0.f, 1.f);
		const float Show = FMath::Max(FMath::SmoothStep(0.7f, 0.85f, 1.f - Care.GetSanity()), FMath::SmoothStep(0.f, 0.05f, Ins));
		UTexture2D* BOut = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Insanity/T_Brain_Outline.T_Brain_Outline"));
		UTexture2D* BFill = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Insanity/T_Brain_Fill.T_Brain_Fill"));
		if (Show > 0.01f && BOut && BFill)
		{
			const float T = GetWorld()->GetTimeSeconds();
			const float Beat = FMath::Pow(FMath::Max(0.f, FMath::Sin(T * (4.f + 6.f * Ins))), 6.f);
			const float Sz = (64.f + 10.f * Beat * Ins) * Scale;
			const float BX = Width * 0.5f - Sz * 0.5f + FMath::Sin(T * 37.f) * 2.f * Ins * Scale, BY = Height * 0.5f + 40.f * Scale;
			DrawTexture(BOut, BX, BY, Sz, Sz, 0.f, 0.f, 1.f, 1.f, FLinearColor(1.f, 1.f, 1.f, 0.55f * Show));
			if (Ins > 0.001f)
				DrawTexture(BFill, BX, BY + Sz * (1.f - Ins), Sz, Sz * Ins, 0.f, 1.f - Ins, 1.f, Ins, FLinearColor(1.f, 1.f, 1.f, (0.75f + 0.25f * Beat) * Show));
				// Cracks: one jagged fissure per insanity quarter crossed (0.25 / 0.5 / 0.75).
				static const FVector2D Cracks[3][4] = {
					{ {0.50f, 0.18f}, {0.46f, 0.34f}, {0.53f, 0.48f}, {0.48f, 0.62f} },
					{ {0.24f, 0.36f}, {0.34f, 0.44f}, {0.30f, 0.55f}, {0.40f, 0.63f} },
					{ {0.78f, 0.32f}, {0.68f, 0.42f}, {0.73f, 0.52f}, {0.62f, 0.60f} } };
				const int32 Tiers = FMath::Clamp(FMath::FloorToInt(Ins * 4.f), 0, 3);
				for (int32 c = 0; c < Tiers; ++c)
					for (int32 s = 0; s < 3; ++s)
						DrawLine(BX + Cracks[c][s].X * Sz, BY + Cracks[c][s].Y * Sz, BX + Cracks[c][s + 1].X * Sz, BY + Cracks[c][s + 1].Y * Sz, FLinearColor(0.05f, 0.f, 0.f, 0.9f * Show), 1.6f * Scale);
		}
	}
	const float Glyph = Care.GetGlyphStrength();
	if (CareGlyphs && Glyph > 0.f)
	{
		const float Size = 34.f * Scale;
		const float Color = 0.61f * Glyph;
		DrawTexture(CareGlyphs, Width * 0.86f, Height * 0.31f, Size, Size, 0.375f, 0.25f, 0.125f, 0.25f,
			FLinearColor(0.69f, 0.60f, 0.54f, Color), BLEND_Translucent);
	}

	const AUndertowCharacter* Player = Cast<AUndertowCharacter>(GetOwningPawn());
	const FText Prompt = Player ? Player->GetFocusPrompt() : FText::GetEmpty();
	const float CenterY = Height * 0.5f;
	const float Radius = FMath::Max(3.f, 3.8f * Scale);
	const FLinearColor Reticle(0.95f, 0.91f, 0.86f, Prompt.IsEmpty() ? 0.44f : 0.84f);
	for (int32 Segment = 0; Segment < 20; ++Segment)
	{
		const float A = Segment * UE_TWO_PI / 20.f;
		const float B = (Segment + 1) * UE_TWO_PI / 20.f;
		DrawLine(Mid + FMath::Cos(A) * Radius, CenterY + FMath::Sin(A) * Radius,
			Mid + FMath::Cos(B) * Radius, CenterY + FMath::Sin(B) * Radius, Reticle, FMath::Max(1.f, Scale));
	}
	if (!Prompt.IsEmpty())
	{
		const float PW = 190.f * Scale, PH = 38.f * Scale, PY = CenterY + 26.f * Scale;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), Mid - PW * 0.5f, PY, PW, PH);
		DrawRect(FLinearColor(0.9f, 0.86f, 0.78f, 0.7f), Mid - PW * 0.5f, PY + PH - FMath::Max(1.f, Scale), PW, FMath::Max(1.f, Scale));
		Text(NSLOCTEXT("CareHome", "InteractE", "Interact: E"), Mid, PY + 7.f * Scale, 21.f, Ink, true, Regular);
		Text(Prompt, Mid, PY + PH + 6.f * Scale, 18.f, Muted, true, Regular);
	}
}

void AUndertowHUD::NotifyHitBoxRelease(FName Box)
{
	const FString B = Box.ToString();
	if (B.StartsWith(TEXT("CabR")) && CableSel >= 0)
	{
		if (AUndertowCareHome* Care = AUndertowCareHome::Get(this)) Care->ConnectCable(CableSel, FCString::Atoi(*B.RightChop(4)));
		CableSel = -1;
	}
}

void AUndertowHUD::NotifyHitBoxClick(FName Box)
{
	{
		const FString B = Box.ToString();
		if (B.StartsWith(TEXT("CabL"))) { CableSel = FCString::Atoi(*B.RightChop(4)); return; }
		if (B.StartsWith(TEXT("CabR"))) { NotifyHitBoxRelease(Box); return; }
	}
	if (Box == "Resume") TogglePause();
	else if (Box == "Restart")
	{
		TogglePause();
		if (AUndertowCareHome::Get(this)) AUndertowCareHome::Open(this);
		else if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this)) N->RestartNight();
	}
	else if (Box == "Menu")
	{
		UGameplayStatics::SetGamePaused(this, false);
		UGameplayStatics::OpenLevel(this, AUndertowCareHome::Get(this)
			? FName(TEXT("/Game/Maps/L_CareHomeTitle")) : FName(TEXT("/Game/Maps/L_Title")));
	}
}
