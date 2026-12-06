#include "UndertowViewHand.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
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
	// Lantern is held out by its bail, hanging below the fist, lower right of view.
	const FVector LanternRaisedLoc(36.f, 15.f, -14.f);
	const FRotator LanternRaisedRot(0.f, -6.f, 0.f);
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
	if (GetWorld()->GetMapName().IsEmpty()) return; // built on first tick instead
	bBuilt = true;

	Rig = NewObject<USceneComponent>(GetOwner());
	Rig->SetupAttachment(this);
	Rig->SetRelativeLocation(LoweredLoc);
	Rig->SetRelativeRotation(LoweredRot);
	Rig->RegisterComponent();

	UMaterialInterface* Sleeve = M(TEXT("/Game/Environment/Props/PanelVan/M_Van_Cloth.M_Van_Cloth"));
	UMaterialInterface* Glove = M(TEXT("/Game/Environment/Props/Campaign/M_Campaign_Leather.M_Campaign_Leather"));
	UMaterialInterface* Body = M(TEXT("/Game/Environment/Staging/M_DarkSteel.M_DarkSteel"));
	UMaterialInterface* Grip = M(TEXT("/Game/Environment/Staging/M_BlackRubber.M_BlackRubber"));
	UMaterialInterface* Bezel = M(TEXT("/Game/Environment/Staging/M_GalvanizedIron.M_GalvanizedIron"));
	UMaterialInterface* Glow = M(TEXT("/Game/Environment/Staging/M_AmberDiffuser.M_AmberDiffuser"));

	bLantern = GetWorld()->GetMapName().Contains(TEXT("CareHome")) || GetWorld()->URL.Map.Contains(TEXT("CareHome"))
		|| GetWorld()->GetOutermost()->GetName().Contains(TEXT("CareHome"));
	UE_LOG(LogTemp, Display, TEXT("ViewHand: map=%s url=%s lantern=%d"), *GetWorld()->GetMapName(), *GetWorld()->URL.Map, bLantern ? 1 : 0);
	if (bLantern)
	{
		const auto Mesh = [this](const TCHAR* Path, USceneComponent* Parent, const FVector& Loc, const FRotator& Rot, float Scale)
		{
			UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, Path);
			if (!SM) return (UStaticMeshComponent*)nullptr;
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
			C->SetStaticMesh(SM);
			C->SetupAttachment(Parent);
			C->SetRelativeLocation(Loc);
			C->SetRelativeRotation(Rot);
			C->SetRelativeScale3D(FVector(Scale));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->bOnlyOwnerSee = true;
			C->RegisterComponent();
			return C;
		};
		// Realistic hand mesh (the original care-home hand).
		if (USkeletalMesh* SK = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Player/Hands/hands.hands")))
		{
			Arms = NewObject<USkeletalMeshComponent>(GetOwner());
			Arms->SetSkeletalMesh(SK);
			Arms->SetupAttachment(Rig);
			Arms->SetRelativeLocation(FVector(-22.f, -4.f, -166.f));
			if (UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Player/Hands/M_Arm_Skin.M_Arm_Skin")))
				for (int32 i = 0; i < SK->GetMaterials().Num(); ++i) Arms->SetMaterial(i, Skin);
			Arms->SetRelativeScale3D(FVector(1.5f));
			Arms->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
			Arms->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Arms->SetCastShadow(false);
			Arms->bOnlyOwnerSee = true;
			Arms->RegisterComponent();
			UE_LOG(LogTemp, Display, TEXT("ViewHand: skeletal arms loaded"));
#if !UE_BUILD_SHIPPING
			for (int32 b = 0; b < Arms->GetNumBones(); ++b) UE_LOG(LogTemp, Display, TEXT("ViewHand bone %d %s"), b, *Arms->GetBoneName(b).ToString());
#endif
		}
		if (!Arms) UE_LOG(LogTemp, Error, TEXT("ViewHand: skeletal arms MISSING from build")); // never fall back to the flashlight mesh
		if (CareMesh)
		{
			UMaterialInterface* Inv = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/CareHome/Materials/M_CH_Invisible.M_CH_Invisible"));
			for (int32 Slot = 0; Slot < 3; ++Slot) CareMesh->SetMaterial(Slot, Inv);
		}
		// Lantern hangs by its top handle from the fist.
		Torch = NewObject<USceneComponent>(GetOwner());
		Torch->SetupAttachment(Rig); // rig space, upright: lantern hangs by its bail from the fist
		Torch->SetRelativeLocation(Arms ? FVector(20.f, 22.f, 0.f) : FVector(15.f, 0.f, 0.f));
		Torch->SetUsingAbsoluteScale(true); Torch->SetWorldScale3D(FVector(1.f)); // bone carries import scale
		Torch->RegisterComponent();
		Mesh(TEXT("/Game/CareHome/Props/Lantern_01/Lantern_01.Lantern_01"), Torch, FVector(0, 0, -29.f), FRotator::ZeroRotator, 1.f);
		Mesh(TEXT("/Game/CareHome/Props/Lantern_01/Lantern_01_glass1.Lantern_01_glass1"), Torch, FVector(0, 0, -29.f), FRotator::ZeroRotator, 1.f);
		Lens = Part(TEXT("Sphere"), FVector(0, 0, -19.5f), FVector(2.f, 2.f, 3.2f),
			LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/CareHome/Materials/M_CH_LampFlame.M_CH_LampFlame")), FRotator::ZeroRotator, Torch);
		Lens->SetVisibility(false);
		// Lighter held upright between thumb and fingers; lid hinged open.
		LighterRoot = NewObject<USceneComponent>(GetOwner());
		LighterRoot->SetupAttachment(Rig); // rig space: the wrist bone carries a x100 import scale
		LighterRoot->SetRelativeLocation(Arms ? FVector(20.f, 22.f, -4.f) : FVector(4.f, 1.f, 3.f)); // between thumb and fingers
		LighterRoot->SetUsingAbsoluteScale(true); LighterRoot->SetWorldScale3D(FVector(1.f)); // bone carries import scale
		LighterRoot->SetRelativeRotation(FRotator(0.f, 90.f, 0.f)); // upright in the grip, lid away from fingers
#if !UE_BUILD_SHIPPING
		{ FString L; if (FParse::Value(FCommandLine::Get(), TEXT("UndertowLighter="), L, false)) { TArray<FString> P; L.ParseIntoArray(P, TEXT(",")); if (P.Num() >= 6) { LighterRoot->SetRelativeLocation(FVector(FCString::Atof(*P[0]), FCString::Atof(*P[1]), FCString::Atof(*P[2]))); LighterRoot->SetRelativeRotation(FRotator(FCString::Atof(*P[3]), FCString::Atof(*P[4]), FCString::Atof(*P[5]))); } } }
#endif
		LighterRoot->RegisterComponent();
		for (const TCHAR* P : { TEXT("vintage_lighter_body"), TEXT("vintage_lighter_hinge"), TEXT("vintage_lighter_flintstone"), TEXT("vintage_lighter_hammer") })
		{
			Mesh(*FString::Printf(TEXT("/Game/CareHome/Props/vintage_lighter/%s.%s"), P, P), LighterRoot, FVector::ZeroVector, FRotator::ZeroRotator, 1.7f);
		}
		Flame = Part(TEXT("Sphere"), FVector(0.f, 0.f, 7.1f), FVector(1.5f, 1.5f, 3.7f),
			LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/CareHome/Materials/M_CH_LampFlame.M_CH_LampFlame")), FRotator::ZeroRotator, LighterRoot);
		LighterRoot->SetVisibility(false, true);
		PourItem = Arms ? Mesh(TEXT("/Game/CareHome/HorrorItems/SM_Chem_Fluid.SM_Chem_Fluid"), Rig, FVector(8.f, -14.f, 2.f), FRotator::ZeroRotator, 1.f) : nullptr;
		if (PourItem) PourItem->SetVisibility(false);
		return;
	}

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
	Torch->SetUsingAbsoluteScale(true); Torch->SetWorldScale3D(FVector(1.f)); // bone carries import scale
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
	if (bLantern && LightMode == 1 && Flame)
	{
		return FTransform(Flame->GetComponentQuat(), Flame->GetComponentLocation());
	}
	if (bLantern && Lens)
	{
		return FTransform(Lens->GetComponentQuat(), Lens->GetComponentLocation());
	}
	return Torch ? FTransform(Torch->GetComponentRotation(), Torch->GetComponentLocation() + Torch->GetForwardVector() * 20.f)
		: GetComponentTransform();
}

void UUndertowViewHand::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bBuilt) { OnRegister(); }
#if !UE_BUILD_SHIPPING
	static int32 ArmLog = 0;
	if (Arms && ArmLog < 3 && Raise > 0.9f)
	{
		++ArmLog;
		FVector O, E; Arms->Bounds.GetBox().GetCenterAndExtents(O, E);
		const FTransform Cam = GetComponentTransform();
		UE_LOG(LogTemp, Display, TEXT("ViewHand: arms center in view space=%s extent=%s visible=%d"),
			*Cam.InverseTransformPosition(O).ToCompactString(), *E.ToCompactString(), Arms->IsVisible() ? 1 : 0);
		if (ArmLog == 3)
		{
			TArray<UPrimitiveComponent*> Prims;
			GetOwner()->GetComponents<UPrimitiveComponent>(Prims);
			for (UPrimitiveComponent* P : Prims)
			{
				if (!P->IsVisible() || P->bHiddenInGame) continue;
				FVector PO, PE; P->Bounds.GetBox().GetCenterAndExtents(PO, PE);
				const UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(P);
				const UMaterialInterface* M = P->GetMaterial(0);
				UE_LOG(LogTemp, Display, TEXT("ViewHand part: %s mesh=%s mat=%s view=%s extent=%s"), *P->GetName(),
					SM && SM->GetStaticMesh() ? *SM->GetStaticMesh()->GetName() : TEXT("-"), M ? *M->GetName() : TEXT("-"),
					*Cam.InverseTransformPosition(PO).ToCompactString(), *PE.ToCompactString());
			}
		}
	}
#endif
	if (!Rig) return;

	Raise = FMath::FInterpTo(Raise, bRaised ? 1.f : 0.f, DeltaTime, 7.f);
	if (TaskKind == 1)
	{
		// Pour: bring the bottle in, tip it over the target, hold, level it, lower.
		const float P = FMath::Sin(TaskAlpha * PI);
		const float Tip = FMath::SmoothStep(0.15f, 0.4f, TaskAlpha) * (1.f - FMath::SmoothStep(0.75f, 0.95f, TaskAlpha));
		Rig->AddRelativeLocation(FVector(12.f * P, -6.f * P, 8.f * P));
		if (PourItem)
		{
			PourItem->SetVisibility(true);
			PourItem->SetRelativeRotation(FRotator(0.f, 0.f, -105.f * Tip + 3.f * FMath::Sin(TaskAlpha * 40.f) * Tip));
		}
	}
	else if (PourItem) PourItem->SetVisibility(false);
	if (TaskKind == 2)
	{
		// Reach in and twist the bare ends together.
		const float P = FMath::Sin(TaskAlpha * PI);
		Rig->AddRelativeLocation(FVector(20.f * P, -6.f * P, 2.f * P));
		Rig->AddRelativeRotation(FRotator(-10.f * P, 0.f, 45.f * FMath::Sin(TaskAlpha * PI * 6.f) * P));
	}
	if (bLantern && LighterRoot && LightMode == 1 && bRaised)
	{
		if (OutAge < 0.f) { NextOut -= DeltaTime; if (NextOut <= 0.f) OutAge = 0.f; }
		else
		{
			OutAge += DeltaTime;
			// Shake, then two strikes of the wheel (thumb flick = small roll), then it catches.
			const float Shake = OutAge < 0.8f ? FMath::Sin(OutAge * 40.f) * 12.f : 0.f;
			const float Strike = (OutAge > 1.0f && OutAge < 1.25f) || (OutAge > 1.6f && OutAge < 1.85f) ? -18.f : 0.f;
			LighterRoot->SetRelativeRotation(FRotator(Strike, 90.f, Shake));
			if (OutAge > 2.2f) { OutAge = -1.f; NextOut = FMath::FRandRange(35.f, 80.f); LighterRoot->SetRelativeRotation(FRotator(0.f, 90.f, 0.f)); }
		}
	}
	if (bLantern && Torch && LighterRoot)
	{
		if (CareMesh) CareMesh->SetVisibility(Raise > 0.19f && LightMode > 0);
		if (Arms) Arms->SetVisibility((Raise > 0.19f && LightMode > 0) || TaskKind > 0);
		Torch->SetVisibility(LightMode == 2, true);
		LighterRoot->SetVisibility(LightMode == 1, true);
		if (Flame)
		{
			Flame->SetVisibility(LightMode == 1 && bRaised && Raise > 0.6f && OutAge < 0.f);
			const float Wob = 1.f + 0.18f * FMath::Sin(BobTime * 13.f) + 0.1f * FMath::Sin(BobTime * 31.f);
			Flame->SetRelativeScale3D(FVector(0.009f, 0.009f, 0.022f * Wob));
		}
	}
	if (Lens) Lens->SetVisibility(LightMode == 2 && bRaised && Raise > 0.6f);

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

	const FVector Up = bLantern ? LanternRaisedLoc : RaisedLoc;
	const FRotator UpRot = bLantern ? LanternRaisedRot : RaisedRot;
	Rig->SetRelativeLocation(FMath::Lerp(LoweredLoc, Up, Raise) + Bob + FVector(0.f, Sway.X, Sway.Y));
	Rig->SetRelativeRotation(FMath::Lerp(LoweredRot, UpRot, Raise) + FRotator(Sway.Y * 1.5f, Sway.X * 1.5f, Sway.X));

	if (bLantern && Torch)
	{
		// Lantern swings on its bail: stays roughly plumb against arm tilt, sways with turns and steps.
		const FRotator Arm = Rig->GetRelativeRotation();
		const float Swing = FMath::Sin(BobTime * 0.5f) * (1.f + 5.f * Walk);
		Torch->SetRelativeRotation(FRotator(-Arm.Pitch + Sway.Y * 2.f, 0.f, -Arm.Roll + Swing - Sway.X * 3.f));
	}
}
