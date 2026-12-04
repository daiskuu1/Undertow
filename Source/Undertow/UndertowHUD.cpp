#include "UndertowHUD.h"
#include "UndertowCharacter.h"
#include "UndertowTenant.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

static float FadeAlpha(float Age, float Hold) { return Age < Hold ? FMath::Clamp(Age / 0.4f, 0.f, 1.f) : FMath::Clamp(1.f - (Age - Hold) / 1.5f, 0.f, 1.f); }

void AUndertowHUD::BeginPlay() { Super::BeginPlay(); TryBind(); }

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

void AUndertowHUD::SetMenuInput(bool bMenu)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC) return;
	PC->bShowMouseCursor = bMenu;
	PC->bEnableClickEvents = bMenu;
	PC->bEnableMouseOverEvents = bMenu;
	if (bMenu) PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
	else PC->SetInputMode(FInputModeGameOnly());
}

void AUndertowHUD::TogglePause()
{
	if (EndingAt >= 0.f) return;
	bPaused = !bPaused;
	UGameplayStatics::SetGamePaused(this, bPaused);
	SetMenuInput(bPaused);
}

void AUndertowHUD::Button(FName Id, const FString& Label, float X, float Y, float W, float H, float S)
{
	const bool bHot = Hover == Id;
	DrawRect(FLinearColor(0.02f, 0.02f, 0.025f, bHot ? 0.88f : 0.7f), X, Y, W, H);
	DrawRect(FLinearColor(0.55f, 0.06f, 0.05f, bHot ? 0.95f : 0.4f), X, Y, 4.f * S, H);
	float TW, TH; GetTextSize(Label, TW, TH, GEngine->GetLargeFont(), 2.2f * S);
	DrawText(Label, bHot ? FLinearColor(1.f, 0.93f, 0.85f) : FLinearColor(0.82f, 0.8f, 0.76f), X + 30.f * S, Y + (H - TH) * 0.5f, GEngine->GetLargeFont(), 2.2f * S);
	AddHitBox(FVector2D(X, Y), FVector2D(W, H), Id, true);
}

void AUndertowHUD::DrawHUD()
{
	Super::DrawHUD();
	TryBind();
	if (!Canvas) return;
	const float Now = GetWorld()->GetRealTimeSeconds() > 0 ? GetWorld()->GetTimeSeconds() : 0.f;
	const float W = Canvas->ClipX, H = Canvas->ClipY, S = H / 720.f;
	UFont* Med = GEngine->GetMediumFont();
	UFont* Big = GEngine->GetLargeFont();
	const AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));

	// ---- Ending / credits screen ----
	if (EndingAt >= 0.f)
	{
		const float A = FMath::Clamp((GetWorld()->GetTimeSeconds() - EndingAt) / 2.f, 0.f, 1.f);
		DrawRect(FLinearColor(0, 0, 0, A), 0, 0, W, H);
		const FString Line = Ending == EUndertowEnding::Open4B
			? TEXT("You opened the door. The kettle was still warm.")
			: TEXT("You left. Something rode with you.");
		float TW, TH;
		GetTextSize(TEXT("UNDERTOW"), TW, TH, Big, 5.f * S);
		DrawText(TEXT("UNDERTOW"), FLinearColor(0.62f, 0.04f, 0.035f, A), (W - TW) * 0.5f, H * 0.18f, Big, 5.f * S);
		GetTextSize(Line, TW, TH, Med, 2.f * S);
		DrawText(Line, FLinearColor(0.9f, 0.87f, 0.8f, A), (W - TW) * 0.5f, H * 0.36f, Med, 2.f * S);
		const TCHAR* Credits[] = { TEXT("Design & Programming - Claude + team"), TEXT("UI & Direction - David"), TEXT("Sound - CC0 recordings, see Audio/Raw/SOURCES.md"), TEXT("Thank you for playing.") };
		for (int32 i = 0; i < 4; ++i)
		{
			GetTextSize(Credits[i], TW, TH, Med, 1.4f * S);
			DrawText(Credits[i], FLinearColor(0.7f, 0.68f, 0.64f, A), (W - TW) * 0.5f, H * 0.48f + i * 34.f * S, Med, 1.4f * S);
		}
		if (A >= 1.f) Button("Menu", TEXT("MENU"), (W - 300.f * S) * 0.5f, H * 0.8f, 300.f * S, 70.f * S, S);
		return;
	}

	// ---- Objective ----
	const float OA = FadeAlpha(Now - ObjectiveShownAt, 6.f);
	if (OA > 0.f && !Objective.IsEmpty())
	{
		DrawRect(FLinearColor(0.55f, 0.06f, 0.05f, 0.7f * OA), 40.f * S, 40.f * S, 3.f * S, 30.f * S);
		DrawText(Objective.ToString(), FLinearColor(0.86f, 0.86f, 0.8f, OA), 54.f * S, 40.f * S, Med, 1.8f * S);
	}

	// ---- Night title card ----
	const float NA = FadeAlpha(Now - NightShownAt, 3.f);
	if (NA > 0.f && NightShown > 0)
	{
		const FString T = FString::Printf(TEXT("NIGHT %d"), NightShown);
		float TW, TH; GetTextSize(T, TW, TH, Big, 4.f * S);
		DrawText(T, FLinearColor(0.85f, 0.82f, 0.76f, NA), (W - TW) * 0.5f, H * 0.3f, Big, 4.f * S);
	}

	if (P)
	{
		// Reticle + prompt
		DrawRect(FLinearColor(1, 1, 1, 0.4f), W * 0.5f - 2.f, H * 0.5f - 2.f, 4.f, 4.f);
		const FText Prompt = P->GetFocusPrompt();
		if (!Prompt.IsEmpty())
		{
			const FString Str = FString::Printf(TEXT("[E]  %s"), *Prompt.ToString());
			float TW, TH; GetTextSize(Str, TW, TH, Med, 1.7f * S);
			DrawRect(FLinearColor(0, 0, 0, 0.5f), (W - TW) * 0.5f - 14.f * S, H * 0.56f - 6.f * S, TW + 28.f * S, TH + 12.f * S);
			DrawText(Str, FLinearColor(0.95f, 0.92f, 0.84f), (W - TW) * 0.5f, H * 0.56f, Med, 1.7f * S);
		}

		// Battery bar, bottom-left
		const float Bat = P->GetBatteryPercent();
		const bool bDim = P->GetFlashlightState() == EFlashlightState::Dim || P->GetFlashlightState() == EFlashlightState::Dead;
		const float BX = 40.f * S, BY = H - 60.f * S, BW = 180.f * S, BH = 10.f * S;
		DrawText(TEXT("F"), FLinearColor(0.75f, 0.73f, 0.68f, 0.8f), BX, BY - 26.f * S, Med, 1.3f * S);
		DrawRect(FLinearColor(0, 0, 0, 0.55f), BX, BY, BW, BH);
		DrawRect(bDim ? FLinearColor(0.7f, 0.08f, 0.06f, 0.9f) : FLinearColor(0.85f, 0.8f, 0.6f, 0.85f), BX, BY, BW * Bat, BH);

		// Breath meter while hiding
		if (P->IsHiding())
		{
			const float Br = P->GetBreathPercent();
			const float MX = (W - 300.f * S) * 0.5f, MY = H * 0.93f;
			if (AUndertowTenant::AnyListening(this)) { const float Bl = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 10.f); float TW2, TH2; GetTextSize(TEXT("HOLD YOUR BREATH"), TW2, TH2, Big, 2.4f * S); DrawText(TEXT("HOLD YOUR BREATH"), FLinearColor(0.8f, 0.07f, 0.05f, Bl), (W - TW2) * 0.5f, H * 0.4f, Big, 2.4f * S); }
			DrawText(TEXT("[Q] hold your breath"), FLinearColor(0.85f, 0.83f, 0.78f, 0.85f), MX, MY - 30.f * S, Med, 1.4f * S);
			DrawRect(FLinearColor(0, 0, 0, 0.6f), MX, MY, 300.f * S, 8.f * S);
			DrawRect(P->IsHoldingBreath() ? FLinearColor(0.6f, 0.75f, 0.85f, 0.9f) : FLinearColor(0.5f, 0.5f, 0.5f, 0.6f), MX, MY, 300.f * S * Br, 8.f * S);
		}
	}

	// ---- Story panel ----
	const float SA = FadeAlpha(Now - StoryShownAt, StoryKey == "death" ? 3.f : 9.f);
	if (SA > 0.f && !Story.IsEmpty())
	{
		const bool bDeath = StoryKey == "death";
		FString L1 = Story.ToString(), L2;
		float TW, TH; GetTextSize(L1, TW, TH, Med, 1.6f * S);
		if (TW > W * 0.8f)
		{
			int32 Mid = L1.Len() / 2, Cut = Mid;
			for (int32 d = 0; d < Mid; ++d) { if (L1[Mid + d] == ' ') { Cut = Mid + d; break; } if (L1[Mid - d] == ' ') { Cut = Mid - d; break; } }
			L2 = L1.Mid(Cut + 1); L1 = L1.Left(Cut);
		}
		float W1, W2 = 0.f, H1, H2 = 0.f;
		GetTextSize(L1, W1, H1, Med, 1.6f * S);
		if (!L2.IsEmpty()) GetTextSize(L2, W2, H2, Med, 1.6f * S);
		const float TextW = FMath::Max(W1, W2), TextH = H1 + (L2.IsEmpty() ? 0.f : H2 + 6.f * S);
		const float PW = TextW + 80.f * S, X = (W - PW) * 0.5f, Y = H * 0.66f;
		const FLinearColor C = bDeath ? FLinearColor(0.7f, 0.06f, 0.05f, SA) : FLinearColor(0.12f, 0.1f, 0.08f, SA);
		if (bDeath) DrawRect(FLinearColor(0, 0, 0, 0.85f * SA), 0, 0, W, H);
		else DrawRect(FLinearColor(0.86f, 0.82f, 0.72f, 0.92f * SA), X, Y, PW, TextH + 50.f * S); // paper
		const float TY = bDeath ? H * 0.45f : Y + 25.f * S;
		DrawText(L1, C, (W - W1) * 0.5f, TY, Med, 1.6f * S);
		if (!L2.IsEmpty()) DrawText(L2, C, (W - W2) * 0.5f, TY + H1 + 6.f * S, Med, 1.6f * S);
	}

	// ---- Pause menu ----
	if (bPaused)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.7f), 0, 0, W, H);
		DrawText(TEXT("PAUZA"), FLinearColor(0.62f, 0.04f, 0.035f), 120.f * S, 110.f * S, Big, 4.f * S);
		Button("Resume", TEXT("WZNOW"), 120.f * S, 230.f * S, 380.f * S, 76.f * S, S);
		Button("Restart", TEXT("RESTART NOCY"), 120.f * S, 330.f * S, 380.f * S, 76.f * S, S);
		Button("Menu", TEXT("MENU"), 120.f * S, 430.f * S, 380.f * S, 76.f * S, S);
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
		UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/L_Undertow_Staging"));
	}
}
