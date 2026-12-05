#include "UndertowViewHand.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "Materials/MaterialInterface.h"

namespace
{
	UMaterialInterface* M(const TCHAR* Path) { return LoadObject<UMaterialInterface>(nullptr, Path); }
	// Lowered pose (light off) and raised pose (light on), relative to the camera.
	const FVector LoweredLoc(28.f, 20.f, -42.f);
	const FVector RaisedLoc(34.f, 17.f, -20.f);
	const FRotator LoweredRot(-38.f, -8.f, 6.f);
	const FRotator RaisedRot(-3.f, -4.f, 2.f);
}

UUndertowViewHand::UUndertowViewHand()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

UStaticMeshComponent* UUndertowViewHand::Part(const TCHAR* Shape, const FVector& Loc, const FVector& Size,
	UMaterialInterface* Mat, const FRotator& Rot, USceneComponent* Parent)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape));
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
	C->SetStaticMesh(Mesh);
	C->SetupAttachment(Parent ? Parent : Rig.Get());
	C->SetRelativeLocation(Loc);
	C->SetRelativeRotation(Rot);
	C->SetRelativeScale3D(Size / 100.f);
	if (Mat) C->SetMaterial(0, Mat);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->bOnlyOwnerSee = true;
	C->RegisterComponent();
	return C;
}

void UUndertowViewHand::OnRegister()
{
	Super::OnRegister();
	if (bBuilt || !GetWorld() || !GetWorld()->IsGameWorld()) return;
	bBuilt = true;

	Rig = NewObject<USceneComponent>(GetOwner());
	Rig->SetupAttachment(this);
	Rig->SetRelativeLocation(LoweredLoc);
	Rig->SetRelativeRotation(LoweredRot);
	Rig->RegisterComponent();
	if (GetWorld()->GetMapName().EndsWith(TEXT("L_CareHome")))
	{
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
			TEXT("/Game/Player/CareHome/SM_CareViewHand.SM_CareViewHand")))
		{
			CareMesh = NewObject<UStaticMeshComponent>(GetOwner());
			CareMesh->SetStaticMesh(Mesh);
			CareMesh->SetupAttachment(Rig);
			CareMesh->SetRelativeScale3D(FVector(0.01f));
			CareMesh->SetRelativeRotation(FRotator(0.f, 0.f, 180.f));
			CareMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			CareMesh->SetLightingChannels(false, true, false);
			CareMesh->SetCastShadow(false);
			CareMesh->bOnlyOwnerSee = true;
			CareMesh->SetVisibility(false);
			CareMesh->RegisterComponent();

			CareFill = NewObject<UPointLightComponent>(GetOwner());
			CareFill->SetupAttachment(this);
			CareFill->SetRelativeLocation(FVector(7.f, 18.f, 3.f));
			CareFill->SetLightingChannels(false, true, false);
			CareFill->SetIntensityUnits(ELightUnits::Lumens);
			CareFill->SetIntensity(13.f);
			CareFill->SetLightColor(FLinearColor(0.83f, 0.88f, 1.f));
			CareFill->SetAttenuationRadius(69.f);
			CareFill->SetCastShadows(false);
			CareFill->SetVisibility(false);
			CareFill->RegisterComponent();
		}
		return;
	}

	UMaterialInterface* Sleeve = M(TEXT("/Game/Environment/Props/PanelVan/M_Van_Cloth.M_Van_Cloth"));
	UMaterialInterface* Glove = M(TEXT("/Game/Environment/Props/Campaign/M_Campaign_Leather.M_Campaign_Leather"));
	UMaterialInterface* Body = M(TEXT("/Game/Environment/Staging/M_DarkSteel.M_DarkSteel"));
	UMaterialInterface* Grip = M(TEXT("/Game/Environment/Staging/M_BlackRubber.M_BlackRubber"));
	UMaterialInterface* Bezel = M(TEXT("/Game/Environment/Staging/M_GalvanizedIron.M_GalvanizedIron"));
	UMaterialInterface* Glow = M(TEXT("/Game/Environment/Staging/M_AmberDiffuser.M_AmberDiffuser"));

	// Forearm in a jacket sleeve, coming in from the lower right of the screen.
	Part(TEXT("Cylinder"), FVector(-22, 4, -6), FVector(11, 11, 34), Sleeve, FRotator(-90, 0, 0));
	Part(TEXT("Cylinder"), FVector(-6, 4, -5), FVector(12.5f, 12.5f, 4), Sleeve, FRotator(-90, 0, 0)); // cuff
	// Gloved hand: palm block, wrapped fingers, thumb over the top.
	Part(TEXT("Cube"), FVector(2, 4, -4), FVector(9, 8, 7), Glove);
	for (int32 i = 0; i < 4; ++i)
	{
		Part(TEXT("Cylinder"), FVector(-1.5f + i * 2.4f, -0.5f, -1.f), FVector(2.2f, 2.2f, 6.5f), Glove, FRotator(0, 0, 90));
		Part(TEXT("Sphere"), FVector(-1.5f + i * 2.4f, -3.2f, 1.2f), FVector(2.3f, 2.3f, 2.3f), Glove);
	}
	Part(TEXT("Cylinder"), FVector(4, 1.5f, 2.6f), FVector(2.4f, 2.4f, 6), Glove, FRotator(-70, 0, 0)); // thumb

	// Flashlight: rubber grip, ribbed steel body, flared head, bezel ring, lit lens.
	Torch = NewObject<USceneComponent>(GetOwner());
	Torch->SetupAttachment(Rig);
	Torch->SetRelativeLocation(FVector(2, 2, 0.5f));
	Torch->RegisterComponent();
	Part(TEXT("Cylinder"), FVector(-6, 0, 0), FVector(4.4f, 4.4f, 9), Grip, FRotator(-90, 0, 0), Torch);
	Part(TEXT("Cylinder"), FVector(6, 0, 0), FVector(4.2f, 4.2f, 14), Body, FRotator(-90, 0, 0), Torch);
	for (int32 r = 0; r < 4; ++r)
	{
		Part(TEXT("Cylinder"), FVector(1 + r * 3.f, 0, 0), FVector(4.6f, 4.6f, 0.8f), Body, FRotator(-90, 0, 0), Torch);
	}
	Part(TEXT("Cone"), FVector(15.5f, 0, 0), FVector(6.4f, 6.4f, 5), Body, FRotator(-90, 0, 0), Torch);
	Part(TEXT("Cylinder"), FVector(18.2f, 0, 0), FVector(6.6f, 6.6f, 1.2f), Bezel, FRotator(-90, 0, 0), Torch);
	Part(TEXT("Cube"), FVector(5, 0, 2.4f), FVector(2, 1.2f, 0.8f), Grip, FRotator::ZeroRotator, Torch); // switch
	Lens = Part(TEXT("Cylinder"), FVector(18.9f, 0, 0), FVector(5.6f, 5.6f, 0.3f), Glow, FRotator(-90, 0, 0), Torch);
	Lens->SetVisibility(false);
}

FTransform UUndertowViewHand::GetLensTransform() const
{
	if (CareMesh)
	{
		return FTransform(Rig->GetComponentQuat(), Rig->GetComponentTransform().TransformPosition(FVector(15.f, 0.f, 0.f)));
	}
	return Torch ? FTransform(Torch->GetComponentRotation(), Torch->GetComponentLocation() + Torch->GetForwardVector() * 20.f)
		: GetComponentTransform();
}

void UUndertowViewHand::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Rig) return;

	Raise = FMath::FInterpTo(Raise, bRaised ? 1.f : 0.f, DeltaTime, 7.f);
	if (CareMesh)
	{
		const bool bCareMeshVisible = Raise > 0.19f;
		CareMesh->SetVisibility(bCareMeshVisible);
		CareFill->SetVisibility(bCareMeshVisible);
	}
	if (Lens) Lens->SetVisibility(bRaised && Raise > 0.6f);

	// Lag behind fast mouse turns, then settle (weight of the arm).
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const FRotator View = Pawn && Pawn->GetController() ? Pawn->GetController()->GetControlRotation() : FRotator::ZeroRotator;
	const FRotator Delta = (View - LastView).GetNormalized();
	LastView = View;
	Sway.X = FMath::Clamp(FMath::FInterpTo(Sway.X, -Delta.Yaw * 0.9f, DeltaTime, 9.f), -4.f, 4.f);
	Sway.Y = FMath::Clamp(FMath::FInterpTo(Sway.Y, Delta.Pitch * 0.9f, DeltaTime, 9.f), -4.f, 4.f);

	// Walk bob scales with ground speed; a slow breathing drift when standing.
	const float Speed = Pawn ? Pawn->GetVelocity().Size2D() : 0.f;
	const float Walk = FMath::Clamp(Speed / 300.f, 0.f, 1.f);
	BobTime += DeltaTime * (1.2f + 7.5f * Walk);
	const FVector Bob(0.f, FMath::Sin(BobTime) * (0.25f + 1.1f * Walk), FMath::Abs(FMath::Cos(BobTime)) * (0.2f + 1.0f * Walk));

	const FVector CareGrip(27.f, 14.f, -10.5f);
	Rig->SetRelativeLocation(FMath::Lerp(LoweredLoc, CareMesh ? CareGrip : RaisedLoc, Raise) + Bob + FVector(0.f, Sway.X, Sway.Y));
	Rig->SetRelativeRotation(FMath::Lerp(LoweredRot, RaisedRot, Raise) + FRotator(Sway.Y * 1.5f, Sway.X * 1.5f, Sway.X));
}
