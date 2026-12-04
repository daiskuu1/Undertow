#include "UndertowStoryInteract.h"
#include "UndertowNightDirector.h"
#include "Components/BoxComponent.h"

AUndertowStoryInteract::AUndertowStoryInteract()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	// Query only, Visibility block only: the camera trace hits it, the pawn walks through it.
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Box->SetHiddenInGame(true);
}

void AUndertowStoryInteract::Setup(AUndertowNightDirector* InDirector, FName InKey, const FVector& HalfExtent)
{
	Director = InDirector;
	Key = InKey;
	Box->SetBoxExtent(HalfExtent);
}

FText AUndertowStoryInteract::GetInteractionText_Implementation() const
{
	return Director ? Director->GetPromptFor(Key) : FText::GetEmpty();
}

bool AUndertowStoryInteract::CanInteract_Implementation(AUndertowCharacter* Player) const
{
	return Director && Director->IsAvailable(Key);
}

void AUndertowStoryInteract::Interact_Implementation(AUndertowCharacter* Player)
{
	if (Director)
	{
		Director->HandleInteract(Key, Player);
	}
}
