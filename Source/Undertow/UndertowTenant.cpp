#include "UndertowTenant.h"
#include "UndertowAudioDirector.h"
#include "UndertowNightDirector.h"
#include "UndertowCharacter.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr float CapsuleRadius = 34.f;
	constexpr float CapsuleHalfHeight = 99.f;
}

AUndertowTenant::AUndertowTenant()
{
	PrimaryActorTick.bCanEverTick = true;
	Body = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Body"));
	RootComponent = Body;
	Body->InitCapsuleSize(CapsuleRadius, CapsuleHalfHeight);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Body->SetCollisionObjectType(ECC_Pawn);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Body->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Body);
	Mesh->SetRelativeLocation(FVector(0, 0, -CapsuleHalfHeight));
	Mesh->SetRelativeRotation(FRotator(0, -90, 0));
	// Visible but never blocks the pawn or the interact trace.
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(true);
	WalkingMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WalkingMesh"));
	WalkingMesh->SetupAttachment(Body);
	WalkingMesh->SetRelativeLocation(FVector(0, 0, -CapsuleHalfHeight));
	WalkingMesh->SetRelativeRotation(FRotator(0, -90, 0));
	WalkingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WalkingMesh->SetCastShadow(true);
}

void AUndertowTenant::BeginPlay()
{
	Super::BeginPlay();
	USkeletalMesh* Rig = LoadObject<USkeletalMesh>(nullptr,
		TEXT("/Game/Environment/Tenant/Rig/SK_Tenant_Rig.SK_Tenant_Rig"));
	UAnimSequence* Walk = LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/Environment/Tenant/Rig/A_TenantWalk.A_TenantWalk"));
	if (Rig && Walk && Rig->GetSkeleton() && Walk->GetSkeleton() == Rig->GetSkeleton())
	{
		WalkingMesh->SetSkeletalMesh(Rig);
		WalkingMesh->PlayAnimation(Walk, true);
		WalkingMesh->SetPlayRate(0.f);
		Mesh->SetVisibility(false);
		UE_LOG(LogTemp, Log, TEXT("Tenant: skeletal mesh and walk animation ready"));
	}
	else if (UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Environment/Tenant/SM_Tenant_WetCoat.SM_Tenant_WetCoat")))
	{
		Mesh->SetStaticMesh(SM);
		UE_LOG(LogTemp, Warning, TEXT("Tenant: walk rig unavailable, loaded the still coat"));
	}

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
	SetActorLocationAndRotation(FloorLocation + FVector(0, 0, CapsuleHalfHeight), FRotator(0, Yaw, 0),
		false, nullptr, ETeleportType::TeleportPhysics);
	StepDistance = 0.f;
	Mesh->SetRelativeLocation(FVector(0, 0, -CapsuleHalfHeight));
	Mesh->SetRelativeRotation(FRotator(0, -90, 0));
	if (WalkingMesh->GetSkeletalMeshAsset())
	{
		WalkingMesh->SetPosition(0.f, false);
		WalkingMesh->SetPlayRate(0.f);
	}
}

FVector AUndertowTenant::FloorPosition() const
{
	return GetActorLocation() - FVector(0, 0, CapsuleHalfHeight);
}

void AUndertowTenant::SetState(ETenantState NewState)
{
	State = NewState;
	StateTime = 0.f;
	SearchWaypoint = 0;
	AtSpotTime = 0.f;
	WatchedTime = 0.f;
	SetActorHiddenInGame(State == ETenantState::Dormant);
	Body->SetCollisionEnabled(State == ETenantState::Dormant ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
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
	const FVector Chest = FloorPosition() + FVector(0, 0, 149);
	const FVector To = Chest - Eye;
	OutDistance = To.Size();
	if (FVector::DotProduct(To.GetSafeNormal(), Cam->GetCameraRotation().Vector()) < 0.8f) return false; // outside ~37 deg
	FCollisionQueryParams Q(SCENE_QUERY_STAT(TenantSight), false, this);
	Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this, 0));
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Chest, ECC_Visibility, Q);
}

FVector AUndertowTenant::PursuitTarget(const FVector& Target) const
{
	const FVector Here = FloorPosition();
	if (Here.Y < 239.f && Target.Y > 310.f && FMath::Abs(Here.X - 368.f) > 18.f)
	{
		return FVector(368.f, 192.f, Here.Z);
	}
	if (Here.Y > 310.f && Target.Y < 239.f && FMath::Abs(Here.X - 368.f) > 18.f)
	{
		return FVector(368.f, 358.f, Here.Z);
	}
	if (Here.Y > 222.f && Here.Y < 326.f && (Target.Y > 326.f || Target.Y < 222.f))
	{
		return FVector(368.f, Target.Y > 326.f ? 358.f : 190.f, Here.Z);
	}
	return Target;
}

void AUndertowTenant::Face(const FVector& Target, float DeltaSeconds)
{
	const FVector Direction = (Target - FloorPosition()).GetSafeNormal2D();
	if (!Direction.IsNearlyZero())
	{
		const FRotator Desired(0.f, Direction.Rotation().Yaw, 0.f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Desired, DeltaSeconds, 6.f));
	}
}

void AUndertowTenant::MoveToward(const FVector& Target, float Speed, float DeltaSeconds)
{
	const FVector Foot = FloorPosition();
	const FVector Dir = (Target - Foot).GetSafeNormal2D();
	if (Dir.IsNearlyZero()) return;
	Face(Target, DeltaSeconds);
	const float Distance = FMath::Min(Speed * DeltaSeconds, FVector::Dist2D(Target, Foot));
	const FVector Next = Foot + Dir * Distance;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(TenantFloor), false, this);
	FHitResult Ground;
	if (!GetWorld()->LineTraceSingleByObjectType(Ground, Next + FVector(0, 0, 19.f),
		Next - FVector(0, 0, 23.f), FCollisionObjectQueryParams(ECC_WorldStatic), Params)
		|| Ground.ImpactNormal.Z < 0.60f)
	{
		return;
	}
	FHitResult Block;
	const FVector Before = GetActorLocation();
	SetActorLocation(FVector(Next.X, Next.Y, Ground.ImpactPoint.Z + CapsuleHalfHeight + 1.f), true, &Block);
	const float Travel = FVector::Dist2D(Before, GetActorLocation());
	if (Travel > 0.01f && !WalkingMesh->GetSkeletalMeshAsset())
	{
		StepDistance += Travel;
		const float Phase = StepDistance * (UE_TWO_PI / 125.f);
		Mesh->SetRelativeLocation(FVector(0, 0, -CapsuleHalfHeight + FMath::Abs(FMath::Sin(Phase)) * 1.1f));
		Mesh->SetRelativeRotation(FRotator(0.f, -90.f, FMath::Sin(Phase) * 2.8f));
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
	const FVector Before = GetActorLocation();
	const float Dist = FVector::Dist2D(PLoc, GetActorLocation());
	const bool bSameFloor = FMath::Abs(PLoc.Z - GetActorLocation().Z) < 103.f;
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
		WatchedTime = bSeen ? WatchedTime + DeltaSeconds : 0.f;
		if ((!bSeen || WatchedTime > 2.6f) && bSameFloor) MoveToward(PursuitTarget(PLoc), bSeen ? 65.f : 110.f, DeltaSeconds);
		else if (bSameFloor) Face(PLoc, DeltaSeconds);
		if (bSameFloor && Dist < (PlayerIsHidden() ? 610.f : 450.f) && StateTime > 4.f) SetState(ETenantState::Hunt);
		break;

	case ETenantState::Hunt:
		if (bSameFloor && PlayerIsHidden())
		{
			LastSeenPlayer = PLoc;
			SetState(ETenantState::Search);
			break;
		}
		if (bSameFloor) MoveToward(PursuitTarget(PLoc), 215.f, DeltaSeconds);
		if (Dist < 85.f && bSameFloor)
		{
			FCollisionQueryParams Guard(SCENE_QUERY_STAT(TenantCatch), false, this);
			Guard.AddIgnoredActor(Player);
			FHitResult Wall;
			if (GetWorld()->LineTraceSingleByObjectType(Wall, GetActorLocation(), PLoc,
				FCollisionObjectQueryParams(ECC_WorldStatic), Guard))
			{
				break;
			}
			UE_LOG(LogTemp, Log, TEXT("Tenant: CAUGHT player at %s"), *PLoc.ToString());
			SetState(ETenantState::Dormant);
			if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this)) N->OnPlayerCaught();
		}
		break;

	case ETenantState::Search:
		{
			// Route through the 3B doorway (outside, inside, around the open leaf) toward the hiding spot.
			const float Z = FloorPosition().Z;
			const FVector Path[] = { FVector(368, 190, Z), FVector(368, 360, Z), FVector(368, 470, Z), FVector(PLoc.X, PLoc.Y - 70.f, Z) };
			if (StateTime > 2.f && SearchWaypoint < UE_ARRAY_COUNT(Path))
			{
				if (FVector::Dist2D(GetActorLocation(), Path[SearchWaypoint]) < 30.f) ++SearchWaypoint;
				else MoveToward(Path[SearchWaypoint], 110.f, DeltaSeconds);
			}
			else if (StateTime <= 2.f) Face(LastSeenPlayer, DeltaSeconds);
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
	if (WalkingMesh->GetSkeletalMeshAsset())
	{
		const float Speed = FVector::Dist2D(Before, GetActorLocation()) / FMath::Max(DeltaSeconds, UE_SMALL_NUMBER);
		WalkingMesh->SetPlayRate(FMath::Clamp(Speed / 115.f, 0.f, 1.9f));
	}
}

bool AUndertowTenant::AnyListening(const UObject* Ctx)
{
	for (TActorIterator<AUndertowTenant> It(Ctx->GetWorld()); It; ++It) if (It->IsListening()) return true;
	return false;
}
