#include "UndertowHUD.h"
#include "UndertowCharacter.h"
#include "UndertowNightDirector.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Kismet/GameplayStatics.h"

void AUndertowHUD::BeginPlay()
{
	Super::BeginPlay();
	TryBind();
}

void AUndertowHUD::TryBind()
{
	if (bBound) return;
	if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this))
	{
		N->OnObjectiveChanged.AddDynamic(this, &AUndertowHUD::HandleObjective);
		N->OnStoryText.AddDynamic(this, &AUndertowHUD::HandleStory);
		HandleObjective(N->GetObjective()); // director may have started before the HUD
		bBound = true;
	}
}

void AUndertowHUD::HandleObjective(const FText& InObjective)
{
	Objective = InObjective;
	ObjectiveShownAt = GetWorld()->GetTimeSeconds();
}

void AUndertowHUD::HandleStory(FName Key, const FText& Text)
{
	Story = Text;
	StoryShownAt = GetWorld()->GetTimeSeconds();
}

static float FadeAlpha(float Age, float Hold)
{
	return Age < Hold ? 1.f : FMath::Clamp(1.f - (Age - Hold) / 1.5f, 0.f, 1.f);
}

void AUndertowHUD::DrawHUD()
{
	Super::DrawHUD();
	TryBind();
	if (!Canvas) return;

	const float Now = GetWorld()->GetTimeSeconds();
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	UFont* Font = GEngine->GetMediumFont();
	const float Scale = H / 720.f;

	// Objective, top-left, fades after 6 s.
	const float OA = FadeAlpha(Now - ObjectiveShownAt, 6.f);
	if (OA > 0.f && !Objective.IsEmpty())
	{
		DrawText(Objective.ToString(), FLinearColor(0.82f, 0.85f, 0.8f, OA), 40.f * Scale, 36.f * Scale, Font, 1.1f * Scale);
	}

	// Interact prompt, just below centre.
	if (const AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		const FText Prompt = P->GetFocusPrompt();
		if (!Prompt.IsEmpty())
		{
			const FString S = FString::Printf(TEXT("[E]  %s"), *Prompt.ToString());
			float TW, TH; GetTextSize(S, TW, TH, Font, 1.f * Scale);
			DrawText(S, FLinearColor(0.9f, 0.88f, 0.8f, 0.9f), (W - TW) * 0.5f, H * 0.56f, Font, 1.f * Scale);
		}
		// Tiny dot reticle so players can aim at small targets.
		DrawRect(FLinearColor(1, 1, 1, 0.35f), W * 0.5f - 1.5f, H * 0.5f - 1.5f, 3.f, 3.f);
	}

	// Story text (card, voicemail, death), lower centre, fades after 8 s.
	const float SA = FadeAlpha(Now - StoryShownAt, 8.f);
	if (SA > 0.f && !Story.IsEmpty())
	{
		const FString S = Story.ToString();
		float TW, TH; GetTextSize(S, TW, TH, Font, 1.05f * Scale);
		DrawRect(FLinearColor(0, 0, 0, 0.55f * SA), (W - TW) * 0.5f - 24.f, H * 0.74f - 14.f, TW + 48.f, TH + 28.f);
		DrawText(S, FLinearColor(0.93f, 0.9f, 0.82f, SA), (W - TW) * 0.5f, H * 0.74f, Font, 1.05f * Scale);
	}
}
