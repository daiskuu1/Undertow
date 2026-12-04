#include "UndertowTenant.h"
#include "UndertowAudioDirector.h"
#include "UndertowNightDirector.h"
#include "UndertowCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Sound/SoundBase.h"

AUndertowTenant::AUndertowTenant()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	// Visible but never blocks the pawn or the interact trace.
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(true);
}

void AUndertowTenant::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Environment/Tenant/SM_Tenant_WetCoat.SM_Tenant_WetCoat")))
	{
		Mesh->SetStaticMesh(SM);
	}
	UE_LOG(LogTemp, Log, TEXT("Tenant: mesh %s"), Mesh->GetStaticMesh() ? TEXT("ok") : TEXT("MISSING"));

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("UT_PressureLight"))) continue;
		if (UPointLightComponent* L = It->FindComponentByClass<UPointLightComponent>())
		{
			PressureLights.Add(L);
			BaseIntensity.Add(L->Intensity);
		}
	}
	SetState(ETenantState::Dormant);
}

void AUndertowTenant::PlaceAt(const FVector& FloorLocation, float Yaw)
{
	SetActorLocationAndRotation(FloorLocation, FRotator(0.f, Yaw, 0.f));
}

void AUndertowTenant::SetState(ETenantState NewState)
{
	State = NewState;
	StateTime = 0.f;
	SearchWaypoint = 0;
	AtSpotTime = 0.f;
	WatchedTime = 0.f;
	SetActorHiddenInGame(State == ETenantState::Dormant);
	UE_LOG(LogTemp, Log, TEXT("Tenant: state %s at %s"), *UEnum::GetValueAsString(State), *GetActorLocation().ToString());
	if (State == ETenantState::Dormant)
	{
		if (AUndertowAudioDirector* A = AUndertowAudioDirector::Get(this)) A->SetThreat(0.f);
	}
}

bool AUndertowTenant::PlayerIsHidden() const
{
	const AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	return P && P->IsHiding();
}

bool AUndertowTenant::PlayerCanSeeMe(float& OutDistance) const
{
	APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	OutDistance = TNumericLimits<float>::Max();
	if (!Cam || IsHidden()) return false;
	const FVector Eye = Cam->GetCameraLocation();
	const FVector Chest = GetActorLocation() + FVector(0, 0, 150);
	const FVector To = Chest - Eye;
	OutDistance = To.Size();
	if (FVector::DotProduct(To.GetSafeNormal(), Cam->GetCameraRotation().Vector()) < 0.8f) return false; // outside ~37 deg
	FCollisionQueryParams Q(SCENE_QUERY_STAT(TenantSight), false, this);
	Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this, 0));
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Chest, ECC_Visibility, Q);
}

void AUndertowTenant::MoveToward(const FVector& Target, float Speed, float DeltaSeconds)
{
	FVector Dir = Target - GetActorLocation();
	Dir.Z = 0.f;
	if (Dir.SizeSquared() < 1.f) return;
	Dir.Normalize();
	SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
	// Swept move against static walls; slide sideways if blocked.
	FHitResult Hit;
	const FVector Step = Dir * Speed * DeltaSeconds;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(TenantMove), false, this);
	Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this, 0));
	const FVector From = GetActorLocation() + FVector(0, 0, 90);
	if (GetWorld()->SweepSingleByChannel(Hit, From, From + Step, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(30.f), Q))
	{
		const FVector Slide = FVector::VectorPlaneProject(Step, Hit.ImpactNormal);
		AddActorWorldOffset(FVector(Slide.X, Slide.Y, 0.f));
	}
	else
	{
		AddActorWorldOffset(Step);
	}
}

void AUndertowTenant::FlickerLights(float DeltaSeconds)
{
	for (int32 i = 0; i < PressureLights.Num(); ++i)
	{
		UPointLightComponent* L = PressureLights[i];
		if (!L) continue;
		const float D = FVector::Dist(L->GetComponentLocation(), GetActorLocation());
		float Scale = 1.f;
		if (State != ETenantState::Dormant && D < 700.f)
		{
			const float Near = 1.f - D / 700.f;
			Scale = FMath::FRand() < Near * 0.35f ? FMath::FRandRange(0.f, 0.25f) : 1.f - Near * 0.6f;
		}
		L->SetIntensity(BaseIntensity[i] * Scale);
	}
}

void AUndertowTenant::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	StateTime += DeltaSeconds;
	FlickerLights(DeltaSeconds);
	if (State == ETenantState::Dormant) return;

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player) return;
	const FVector PLoc = Player->GetActorLocation();
	const float Dist = FVector::Dist2D(PLoc, GetActorLocation());
	const bool bSameFloor = FMath::Abs(PLoc.Z - GetActorLocation().Z - 90.f) < 200.f;
	float SeeDist;
	const bool bSeen = PlayerCanSeeMe(SeeDist);

	// Threat for heartbeat/breath: proximity on the same floor.
	if (AUndertowAudioDirector* A = AUndertowAudioDirector::Get(this))
	{
		A->SetThreat(bSameFloor ? FMath::Clamp(1.f - (Dist - 150.f) / 900.f, 0.f, 1.f) : 0.15f);
	}

	switch (State)
	{
	case ETenantState::Glimpse:
		// Seen for a moment, or after a while: gone. Never pursues.
		WatchedTime += bSeen ? DeltaSeconds : 0.f;
		if (WatchedTime > 0.6f || StateTime > 20.f) SetState(ETenantState::Dormant);
		break;

	case ETenantState::Stalk:
		if (!bSeen && bSameFloor) MoveToward(PLoc, 110.f, DeltaSeconds); // only moves when unwatched
		if (Dist < 450.f && StateTime > 4.f) SetState(ETenantState::Hunt);
		break;

	case ETenantState::Hunt:
		if (PlayerIsHidden())
		{
			LastSeenPlayer = PLoc;
			SetState(ETenantState::Search);
			break;
		}
		MoveToward(PLoc, 215.f, DeltaSeconds);
		if (Dist < 85.f && bSameFloor)
		{
			UE_LOG(LogTemp, Log, TEXT("Tenant: CAUGHT player at %s"), *PLoc.ToString());
			SetState(ETenantState::Dormant);
			if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this)) N->OnPlayerCaught();
		}
		break;

	case ETenantState::Search:
		{
			// Route through the 3B doorway (outside, inside, around the open leaf) toward the hiding spot.
			const float Z = GetActorLocation().Z;
			const FVector Path[] = { FVector(368, 190, Z), FVector(368, 360, Z), FVector(368, 470, Z), FVector(PLoc.X, PLoc.Y - 70.f, Z) };
			if (StateTime > 2.f && SearchWaypoint < UE_ARRAY_COUNT(Path))
			{
				if (FVector::Dist2D(GetActorLocation(), Path[SearchWaypoint]) < 30.f) ++SearchWaypoint;
				else MoveToward(Path[SearchWaypoint], 110.f, DeltaSeconds);
			}
			else if (StateTime <= 2.f) MoveToward(LastSeenPlayer, 90.f, DeltaSeconds);
		}
		if (!PlayerIsHidden() && Dist < 300.f && StateTime > 1.f) { SetState(ETenantState::Hunt); break; }
		if (SearchWaypoint >= 4)
		{
			if (AtSpotTime == 0.f)
			{
				UE_LOG(LogTemp, Log, TEXT("Tenant: listening at hiding spot"));
				if (USoundBase* Creak = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Ambience/S_Wardrobe_Creak.S_Wardrobe_Creak")))
					UGameplayStatics::PlaySoundAtLocation(this, Creak, GetActorLocation(), 0.9f);
			}
			AtSpotTime += DeltaSeconds;
			// Only breathing during the listening window gives the player away (frame-rate independent: timer based).
			if (const AUndertowCharacter* HP = Cast<AUndertowCharacter>(Player)) if (HP->IsHiding() && !HP->IsHoldingBreath() && AtSpotTime > 0.75f)
			{
				UE_LOG(LogTemp, Log, TEXT("Tenant: heard breathing"));
				SetState(ETenantState::Dormant);
				if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this)) N->OnPlayerCaught();
				break;
			}
			if (AtSpotTime > 4.75f)
			{
				UE_LOG(LogTemp, Log, TEXT("Tenant: retreats, hold succeeded"));
				SetState(ETenantState::Dormant);
				if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this)) N->OnTenantPassed();
			}
		}
		else if (StateTime > 25.f)
		{
			UE_LOG(LogTemp, Log, TEXT("Tenant: gave up search"));
			SetState(ETenantState::Dormant);
			if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this)) N->OnTenantPassed();
		}
		break;

	default:
		break;
	}
}

bool AUndertowTenant::AnyListening(const UObject* Ctx)
{
	for (TActorIterator<AUndertowTenant> It(Ctx->GetWorld()); It; ++It) if (It->IsListening()) return true;
	return false;
}
