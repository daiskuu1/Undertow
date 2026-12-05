#include "UndertowAudioDirector.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "UndertowNightDirector.h"
#include "TimerManager.h"

AUndertowAudioDirector::AUndertowAudioDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AUndertowAudioDirector* AUndertowAudioDirector::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) return nullptr;
	for (TActorIterator<AUndertowAudioDirector> It(World); It; ++It) return *It;
	return nullptr;
}

USoundBase* AUndertowAudioDirector::Load(const TCHAR* Name) const
{
	const FString Path = FString::Printf(TEXT("/Game/Audio/Ambience/%s.%s"), Name, Name);
	USoundBase* S = LoadObject<USoundBase>(nullptr, *Path);
	UE_LOG(LogTemp, Log, TEXT("Audio: load %s -> %s"), Name, S ? TEXT("ok") : TEXT("MISSING"));
	return S;
}

bool AUndertowAudioDirector::MarkerLocation(FName Tag, FVector& Out) const
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag)) { Out = It->GetActorLocation(); return true; }
	}
	return false;
}

void AUndertowAudioDirector::PlayAt(USoundBase* Sound, const FVector& Loc, float Volume, float Pitch) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Loc, Volume, Pitch, 0.f, RoomAttenuation);
	}
}

void AUndertowAudioDirector::BeginPlay()
{
	Super::BeginPlay();
	const FString Map = GetWorld()->GetMapName();
	bTitle = Map.EndsWith(TEXT("L_Title")) || Map.EndsWith(TEXT("L_CareHomeTitle"));
	if (AUndertowNightDirector* N = AUndertowNightDirector::Get(this)) Night = N->GetNight();
	UE_LOG(LogTemp, Log, TEXT("Audio: night %d"), Night);
	if (USoundBase* Rain = Load(TEXT("S_Rain_Interior_Loop")))
	{
		RainBed = UGameplayStatics::SpawnSound2D(this, Rain, bTitle ? 0.24f : RainVolume, 1.f, 0.f, nullptr, false, false);
	}
	if (bTitle) return;

	RoomAttenuation = NewObject<USoundAttenuation>(this);
	RoomAttenuation->Attenuation.bAttenuate = true;
	RoomAttenuation->Attenuation.bSpatialize = true;
	RoomAttenuation->Attenuation.AttenuationShapeExtents = FVector(90.f, 0.f, 0.f);
	RoomAttenuation->Attenuation.FalloffDistance = 1500.f;
	if (USoundBase* Heart = Load(TEXT("S_Heartbeat")))
	{
		HeartLoop = UGameplayStatics::SpawnSound2D(this, Heart, 0.001f, 1.f, 0.f, nullptr, false, false);
	}
	if (USoundBase* Breath = Load(TEXT("S_Breath")))
	{
		BreathLoop = UGameplayStatics::SpawnSound2D(this, Breath, 0.001f, 1.f, 0.f, nullptr, false, false);
	}
	Steps = { Load(TEXT("S_Step_Concrete_01")), Load(TEXT("S_Step_Concrete_02")), Load(TEXT("S_Step_Concrete_03")) };
	Foghorn = Load(TEXT("S_Foghorn"));
	Pipe = Load(TEXT("S_Pipe_Knock"));
	Lift = Load(TEXT("S_Lift_Travel"));
	RadioStatic = Load(TEXT("S_Radio_Static"));
	RadioMelody = Load(TEXT("S_Radio_Melody"));
	Voicemail = Load(TEXT("S_Grandmother_Voicemail"));
	Broadcast = Load(TEXT("S_Grandmother_Broadcast"));
	DeathLine = Load(TEXT("S_Grandmother_TooLate"));
	Door = Load(TEXT("S_Wardrobe_Creak"));
}

void AUndertowAudioDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(RadioTimer);
	for (UAudioComponent* Component : {RainBed.Get(), HeartLoop.Get(), BreathLoop.Get()})
	{
		if (IsValid(Component))
		{
			Component->Stop();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AUndertowAudioDirector::SetNight(int32 InNight)
{
	Night = InNight;
	bFinale = false;
	Threat = 0.f;
	RainVolume = 0.37f;
	EchoQueue.Reset();
	GetWorldTimerManager().ClearTimer(RadioTimer);
}

void AUndertowAudioDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bTitle) return;
	Clock += DeltaSeconds;

	// Distant building sounds on randomized timers; more frequent on later nights.
	const float Rate = 1.f + 0.4f * (Night - 1);
	FVector Loc;
	if (!bFinale && (FoghornTimer -= DeltaSeconds * Rate) <= 0.f)
	{
		if (MarkerLocation(TEXT("UT_CoastHorn"), Loc)) PlayAt(Foghorn, Loc, 0.8f);
		FoghornTimer = FMath::FRandRange(35.f, 70.f);
	}
	if (!bFinale && (PipeTimer -= DeltaSeconds * Rate) <= 0.f)
	{
		if (MarkerLocation(TEXT("UT_PipeAudio"), Loc)) PlayAt(Pipe, Loc, 0.7f, FMath::FRandRange(0.85f, 1.1f));
		PipeTimer = FMath::FRandRange(20.f, 45.f);
	}
	if (!bFinale && (LiftTimer -= DeltaSeconds * Rate) <= 0.f)
	{
		if (MarkerLocation(TEXT("UT_LiftAudio"), Loc)) PlayAt(Lift, Loc, 0.6f);
		LiftTimer = FMath::FRandRange(60.f, 110.f);
	}

	// Copied footsteps: replay the player's steps from behind, after a delay.
	while (EchoQueue.Num() && EchoQueue[0].Key <= Clock)
	{
		if (Steps.Num()) PlayAt(Steps[FMath::RandRange(0, Steps.Num() - 1)], EchoQueue[0].Value, 0.55f, 0.92f);
		EchoQueue.RemoveAt(0);
	}

	// Heartbeat and breath follow threat smoothly.
	SmoothedThreat = FMath::FInterpTo(SmoothedThreat, Threat, DeltaSeconds, 1.5f);
	if (HeartLoop)  { HeartLoop->SetVolumeMultiplier(FMath::Max(0.001f, SmoothedThreat * 0.9f)); HeartLoop->SetPitchMultiplier(1.f + SmoothedThreat * 0.35f); }
	if (BreathLoop) { BreathLoop->SetVolumeMultiplier(FMath::Max(0.001f, FMath::Square(SmoothedThreat) * 0.8f)); }
	if (RainBed)    { RainBed->SetVolumeMultiplier(RainVolume * (1.f - 0.45f * SmoothedThreat)); }
}

void AUndertowAudioDirector::PlayerStep(const FVector& Location)
{
	if (bFinale || Steps.IsEmpty()) return;
	PlayAt(Steps[StepIndex++ % Steps.Num()], Location - FVector(0, 0, 80), 0.35f, FMath::FRandRange(0.95f, 1.05f));
	if (Night >= 2 && FMath::FRand() < 0.6f)
	{
		APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
		const FVector Behind = Pawn ? Location - Pawn->GetActorForwardVector() * 450.f : Location;
		EchoQueue.Add(TPair<float, FVector>(Clock + 0.35f, Behind));
	}
}

void AUndertowAudioDirector::PlayRadioAt(const FVector& Location)
{
	PlayAt(RadioStatic, Location, 0.17f);
	GetWorldTimerManager().SetTimer(RadioTimer, FTimerDelegate::CreateWeakLambda(this, [this, Location]()
	{
		PlayAt(RadioMelody, Location, 0.4f);
	}), 0.45f, false);
}

void AUndertowAudioDirector::PlayVoicemailAt(const FVector& Location)
{
	PlayAt(Voicemail, Location, 0.92f);
	UE_LOG(LogTemp, Log, TEXT("Audio: voicemail cue (asset=%s)"), Voicemail ? TEXT("ready") : TEXT("missing"));
}

void AUndertowAudioDirector::PlayBroadcastAt(const FVector& Location)
{
	PlayAt(Broadcast, Location, 0.98f);
	UE_LOG(LogTemp, Log, TEXT("Audio: broadcast cue (asset=%s)"), Broadcast ? TEXT("ready") : TEXT("missing"));
}

void AUndertowAudioDirector::PlayValveAt(const FVector& Location)
{
	PlayAt(Pipe, Location, .85f, .82f);
}

void AUndertowAudioDirector::PlayDeathLine()
{
	if (DeathLine)
	{
		UGameplayStatics::PlaySound2D(this, DeathLine, 0.96f);
	}
	UE_LOG(LogTemp, Log, TEXT("Audio: death cue (asset=%s)"), DeathLine ? TEXT("ready") : TEXT("missing"));
}

void AUndertowAudioDirector::PlayDoorAt(const FVector& Location)
{
	PlayAt(Door, Location, 0.58f);
}

void AUndertowAudioDirector::SetFinaleMix(bool bCabin)
{
	bFinale = true;
	RainVolume = bCabin ? 0.12f : 0.20f;
	Threat = bCabin ? 0.22f : 0.f;
	EchoQueue.Reset();
	GetWorldTimerManager().ClearTimer(RadioTimer);
}
