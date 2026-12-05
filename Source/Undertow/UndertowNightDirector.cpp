#include "UndertowNightDirector.h"
#include "Internationalization/TextNamespaceUtil.h"
#include "Internationalization/Text.h"
#include "UndertowStoryInteract.h"
#include "UndertowBusIntro.h"
#include "UndertowLiftChase.h"
#include "UndertowCharacter.h"
#include "UndertowAudioDirector.h"
#include "UndertowTenant.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/ConfigCacheIni.h"

#define LOCTEXT_NAMESPACE "UndertowNight"

namespace
{
	const TCHAR* SaveSection = TEXT("Undertow.Progress");
	constexpr int32 NightTwoReturnToFlat = 5;
	constexpr int32 NightTwoTapeFound = 6;
	constexpr int32 NightTwoVoiceHeard = 7;
	constexpr int32 NightTwoCarryingRadio = 8;

	bool IsOptionalMemory(FName Key)
	{
		return Key == "toy" || Key == "tide_glass" || Key == "lift_ticket"
			|| Key == "bus_photo" || Key == "watch_signal";
	}

	bool IsBattery(FName Key)
	{
		return Key == "battery_caretaker" || Key == "battery_watch" || Key == "battery_pump";
	}
}

AUndertowNightDirector::AUndertowNightDirector()
{
	PrimaryActorTick.bCanEverTick = true;
}

AUndertowNightDirector* AUndertowNightDirector::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) return nullptr;
	for (TActorIterator<AUndertowNightDirector> It(World); It; ++It) return *It;
	return nullptr;
}

void AUndertowNightDirector::BeginPlay()
{
	Super::BeginPlay();
	SpawnTargets();
	for (TActorIterator<AActor> Actor(GetWorld()); Actor; ++Actor)
	{
		const bool bHinged = Actor->ActorHasTag(TEXT("UT_ForestGateLeaf"));
		const bool bReceiver = Actor->ActorHasTag(TEXT("UT_ReceiverDoorLeaf"));
		if (!bHinged && !bReceiver && !Actor->ActorHasTag(TEXT("UT_PumpDoorLeaf"))) continue;
		FDoorMotion& Door = Doors.AddDefaulted_GetRef();
		Door.Actor = *Actor;
		Door.Closed = Actor->GetActorTransform();
		Door.bHinged = bHinged || bReceiver;
		Door.bReceiver = bReceiver;
	}
#if !UE_BUILD_SHIPPING
	bQAStory = FParse::Value(FCommandLine::Get(), TEXT("UndertowQAStory="), QABranch);
	int32 ForcedNight = 0;
	bIgnoreCheckpointWrite = bQAStory || FParse::Value(FCommandLine::Get(), TEXT("UndertowNight="), ForcedNight);
#endif
	StartNight(bQAStory ? 1 : LoadNight(), bQAStory ? 0 : LoadCheckpointStep());
	const bool bQAAny = FParse::Param(FCommandLine::Get(), TEXT("UndertowQA"));
	if (Night == 1 && Step == 0 && !bQAStory && !bQAAny && !bIgnoreCheckpointWrite)
	{
		// Fresh start: open with the night bus drive. Wait one tick so the player pawn is possessed.
		GetWorldTimerManager().SetTimerForNextTick([this]()
		{
			AUndertowBusIntro* Bus = AUndertowBusIntro::Begin(this);
			if (!Bus) return;
			const FText After = Objective;
			SetObjective(Bus->GetIntroObjective());
			TWeakObjectPtr<AUndertowBusIntro> WeakBus = Bus;
			GetWorldTimerManager().SetTimer(BusIntroTimer, [this, WeakBus, After]()
			{
				if (WeakBus.IsValid() && !WeakBus->IsFinished()) return;
				GetWorldTimerManager().ClearTimer(BusIntroTimer);
				SetObjective(After);
			}, 0.25f, true);
		});
	}
}

void AUndertowNightDirector::SpawnTarget(FName Tag, FName Key, const FVector& HalfExtent, const FVector& Offset)
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (!It->ActorHasTag(Tag)) continue;
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AUndertowStoryInteract* T = GetWorld()->SpawnActor<AUndertowStoryInteract>(
			It->GetActorLocation() + Offset, FRotator::ZeroRotator, P);
		if (T)
		{
			T->Setup(this, Key, HalfExtent);
			Targets.Add(T);
			UE_LOG(LogTemp, Log, TEXT("Night: target %s on %s at %s"), *Key.ToString(), *Tag.ToString(), *T->GetActorLocation().ToString());
		}
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("Night: marker %s not found"), *Tag.ToString());
}

void AUndertowNightDirector::SpawnTargets()
{
	// Volumes sit slightly in front of the surface so the approach trace hits them first.
	SpawnTarget(TEXT("UT_Memory_3B"), TEXT("memory"), FVector(24, 28, 22), FVector(0, 0, 14));
	SpawnTarget(TEXT("UT_Pack_3B"), TEXT("pack"), FVector(24, 20, 18), FVector(0, -12, 0));
	SpawnTarget(TEXT("UT_Van_Interact"), TEXT("van"), FVector(12, 70, 50), FVector(15, 0, 0));
	SpawnTarget(TEXT("UT_End_4B"), TEXT("door4b"), FVector(55, 10, 100), FVector(0, -12, 0));
	SpawnTarget(TEXT("UT_Hide_3B"), TEXT("wardrobe"), FVector(60, 12, 100), FVector(0, -6, 0));
	SpawnTarget(TEXT("UT_MailboxNote"), TEXT("mailbox"), FVector(20, 15, 23), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_Registry"), TEXT("registry"), FVector(20, 33, 22), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_CaretakerKey"), TEXT("key"), FVector(28, 22, 23), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_ForestGate"), TEXT("forest_gate"), FVector(18, 85, 66), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_CabinReceipt"), TEXT("cabin_log"), FVector(28, 21, 28), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_PumpDoor"), TEXT("pump_door"), FVector(93, 18, 81), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_PressureValve"), TEXT("valve"), FVector(23, 28, 31), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_PressureBypass"), TEXT("bypass"), FVector(26, 34, 36), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_PumpLog"), TEXT("pump_log"), FVector(31, 24, 24), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_CassetteHidden"), TEXT("cassette"), FVector(22, 32, 25), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_ReceiverKey"), TEXT("receiver_key"), FVector(25, 29, 34), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_Broadcast"), TEXT("broadcast"), FVector(23, 46, 37), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_CabinToy"), TEXT("toy"), FVector(15, 16, 25), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_BreakwaterCache"), TEXT("tide_glass"), FVector(16, 18, 22), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_LiftMemento"), TEXT("lift_ticket"), FVector(18, 11, 19), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_BusPhoto"), TEXT("bus_photo"), FVector(23, 18, 21), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_WatchSignal"), TEXT("watch_signal"), FVector(23, 22, 23), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_BatteryCaretaker"), TEXT("battery_caretaker"), FVector(17, 15, 17), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_BatteryWatch"), TEXT("battery_watch"), FVector(17, 15, 17), FVector::ZeroVector);
	SpawnTarget(TEXT("UT_BatteryPump"), TEXT("battery_pump"), FVector(17, 15, 17), FVector::ZeroVector);
	FActorSpawnParameters TP; TP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Tenant = GetWorld()->SpawnActor<AUndertowTenant>(FVector::ZeroVector, FRotator::ZeroRotator, TP);
}

void AUndertowNightDirector::StartNight(int32 NewNight, int32 RestoredStep)
{
	Night = FMath::Clamp(NewNight, 1, 3);
	Step = Night == 2 && RestoredStep == NightTwoReturnToFlat ? NightTwoReturnToFlat : 0;
	bEnded = false;
	bRestarting = false;
	CompletedEnding = EUndertowEnding::None;
	bHuntDone = false;
	bIntakeClosed = false;
	if (Tenant) Tenant->SetState(ETenantState::Dormant);
	UpdatePackedProps();
	UpdateDoors(true);
	if (AUndertowCharacter* Player = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Player->ResetForNight();
	}
	SaveNight();

	// 4B story light follows Night 3 only.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("UT_FinaleLight")) || It->ActorHasTag(TEXT("UT_FinaleLightLens")))
		{
			It->GetRootComponent()->SetVisibility(Night == 3, true);
		}
	}

	switch (Night)
	{
	case 1: SetObjective(LOCTEXT("N1Mailbox", "Sprawdź otwartą skrzynkę pocztową przy wejściu.")); break;
	case 2:
		SetObjective(Step == NightTwoReturnToFlat
			? LOCTEXT("ReturnTo3B", "W 3B poszukaj kasety w szafce za drewnianą ścianką.")
			: LOCTEXT("N2Expanded", "Użyj klucza do leśnej bramy. Idź drogą za autem."));
		break;
	default:
		SetObjective(LOCTEXT("N3Expanded", "Zabierz klucz z metalowej skrzynki na falochronie."));
		break;
	}
	if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this)) Audio->SetNight(Night);
	UE_LOG(LogTemp, Log, TEXT("Night: start night %d"), Night);
	OnNightChanged.Broadcast(Night);
}

void AUndertowNightDirector::AdvanceTo(int32 NextStep, const FText& NextObjective)
{
	Step = NextStep;
	UpdateDoors();
	UpdatePackedProps();
	SetObjective(NextObjective);
}

void AUndertowNightDirector::UpdateDoors(bool bSnap)
{
	const bool bForestOpen = Night == 3 || (Night == 2 && Step >= 1);
	const bool bPumpOpen = Night == 3 || (Night == 2 && Step >= 3);
	for (FDoorMotion& Door : Doors)
	{
		Door.bOpen = Door.bReceiver ? (Night == 3 && Step >= 1)
			: (Door.bHinged ? bForestOpen : bPumpOpen);
	}
	if (bSnap)
	{
		TickDoors(10.f);
	}
}

void AUndertowNightDirector::TickDoors(float DeltaSeconds)
{
	for (FDoorMotion& Door : Doors)
	{
		AActor* Actor = Door.Actor.Get();
		const float Goal = Door.bOpen ? 1.f : 0.f;
		if (!Actor || FMath::IsNearlyEqual(Door.Progress, Goal)) continue;
		Door.Progress = FMath::FInterpConstantTo(Door.Progress, Goal, DeltaSeconds, 0.94f);
		const float Alpha = FMath::SmoothStep(0.f, 1.f, Door.Progress);
		if (Door.bHinged)
		{
			const float HalfWidth = FMath::Abs(Door.Closed.GetScale3D().Y) * 50.f;
			const FVector Arm = Door.Closed.GetRotation().RotateVector(FVector(0, HalfWidth, 0));
			const FVector Pivot = Door.Closed.GetLocation() - Arm;
			const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(91.f * Alpha));
			Actor->SetActorLocationAndRotation(Pivot + Turn.RotateVector(Arm), Turn * Door.Closed.GetRotation());
		}
		else
		{
			Actor->SetActorLocation(Door.Closed.GetLocation() + FVector(286.f * Alpha, 0, 0));
		}
	}
}

void AUndertowNightDirector::SetObjective(const FText& Text)
{
	Objective = Text;
	// Waypoint: each objective key points at the marker it asks the player to reach.
	static const TMap<FString, FName> WaypointTargets = {
		{TEXT("FindCard"), TEXT("UT_Memory_3B")}, {TEXT("TakeBox"), TEXT("UT_Van_Interact")},
		{TEXT("TakeRadio"), TEXT("UT_Van_Interact")}, {TEXT("FindCaretaker"), TEXT("UT_Registry")},
		{TEXT("TakeGateKey"), TEXT("UT_CaretakerKey")}, {TEXT("CloseFirstNight"), TEXT("UT_Van_Interact")},
		{TEXT("WalkToCabin"), TEXT("UT_CabinReceipt")}, {TEXT("GoToPump"), TEXT("UT_PumpDoor")},
		{TEXT("OpenValve"), TEXT("UT_PressureValve")}, {TEXT("OpenBypass"), TEXT("UT_PressureBypass")},
		{TEXT("ReadPumpLog"), TEXT("UT_PumpLog")}, {TEXT("ReturnTo3B"), TEXT("UT_CassetteHidden")},
		{TEXT("PlayTape"), TEXT("UT_Radio_3B")}, {TEXT("TakeRadioToReceiver"), TEXT("UT_Broadcast")},
		{TEXT("ChooseWhatRemains"), TEXT("UT_End_4B")}, {TEXT("N1Mailbox"), TEXT("UT_MailboxNote")}, {TEXT("RunToLift"), TEXT("UT_LiftInside")},
	};
	bHasWaypoint = false;
	const TOptional<FString> Key = FTextInspector::GetKey(Text);
	if (const FName* Tag = Key.IsSet() ? WaypointTargets.Find(Key.GetValue()) : nullptr)
	{
		FTransform T;
		if (MarkerTransform(*Tag, T)) { Waypoint = T.GetLocation(); bHasWaypoint = true; }
	}
	UE_LOG(LogTemp, Log, TEXT("Night: objective \"%s\""), *Text.ToString());
	OnObjectiveChanged.Broadcast(Text);
}

bool AUndertowNightDirector::IsAvailable(FName Key) const
{
	if (bEnded || bRestarting) return false;
	if (IsOptionalMemory(Key) || IsBattery(Key)) return !FoundExtras.Contains(Key);
	if (Key == "mailbox") return Night == 1 && Step == 0;
	if (Key == "memory") return (Night == 1 && Step == 1) || (Night == 2 && Step == NightTwoTapeFound);
	if (Key == "pack") return (Night == 1 && Step == 2) || (Night == 2 && Step == NightTwoVoiceHeard);
	if (Key == "van")
	{
		switch (Night)
		{
		case 1: return Step == 0 || Step == 3 || Step == 6;
		case 2: return Step == NightTwoCarryingRadio;
		case 3: return Step == 2;
		default: return false;
		}
	}
	if (Key == "door4b") return Night == 3 && Step == 2;
	if (Key == "wardrobe") return Night == 2 && Step >= NightTwoReturnToFlat;
	if (Key == "registry") return Night == 1 && Step == 4;
	if (Key == "key") return Night == 1 && Step == 5;
	if (Key == "forest_gate") return Night == 2 && Step == 0;
	if (Key == "cabin_log") return Night == 2 && Step == 1;
	if (Key == "pump_door") return Night == 2 && Step == 2;
	if (Key == "valve") return Night == 2 && Step == 3 && !bIntakeClosed;
	if (Key == "bypass") return Night == 2 && Step == 3;
	if (Key == "pump_log") return Night == 2 && Step == 4;
	if (Key == "cassette") return Night == 2 && Step == NightTwoReturnToFlat;
	if (Key == "receiver_key") return Night == 3 && Step == 0;
	if (Key == "broadcast") return Night == 3 && Step == 1;
	return false;
}

FText AUndertowNightDirector::GetPromptFor(FName Key) const
{
	if (Key == TEXT("memory")) return Night == 1 ? LOCTEXT("PCard", "Przeczytaj kartkę") : LOCTEXT("PTape", "Odsłuchaj wiadomość");
	if (Key == TEXT("pack"))   return Night == 1 ? LOCTEXT("PBox", "Weź pudło") : LOCTEXT("PRadio", "Weź radio");
	if (Key == TEXT("van"))    return Night == 3 ? LOCTEXT("PLeave", "Odjedź") : LOCTEXT("PVan", "Otwórz bagażnik");
	if (Key == TEXT("door4b")) return LOCTEXT("P4B", "Otwórz 4B");
	if (Key == TEXT("wardrobe")) { const AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); return P && P->IsHiding() ? LOCTEXT("PLeaveW", "Wyjdź z szafy") : LOCTEXT("PHide", "Schowaj się"); }
	if (Key == "mailbox") return LOCTEXT("PMailbox", "Sprawdź skrzynkę 3B");
	if (Key == "registry") return LOCTEXT("PRegistry", "Przejrzyj zeszyt dozorcy");
	if (Key == "key") return LOCTEXT("PCaretakerKey", "Weź klucz do bramy");
	if (Key == "forest_gate") return LOCTEXT("PForestGate", "Otwórz leśną bramę");
	if (Key == "cabin_log") return LOCTEXT("PCabinLog", "Przeczytaj rejestr odpraw");
	if (Key == "pump_door") return LOCTEXT("PPumpDoor", "Otwórz pompownię");
	if (Key == "valve") return LOCTEXT("PPressureValve", "Zamknij dopływ");
	if (Key == "bypass") return LOCTEXT("PPressureBypass", "Otwórz obejście");
	if (Key == "pump_log") return LOCTEXT("PPumpLog", "Weź raport z pompowni");
	if (Key == "broadcast") return LOCTEXT("PBroadcast", "Podłącz radio do anteny");
	if (Key == "cassette") return LOCTEXT("PCassette", "Wyjmij kasetę z szuflady");
	if (Key == "receiver_key") return LOCTEXT("PReceiverKey", "Weź klucz do stacji nasłuchu");
	if (Key == "toy") return LOCTEXT("PInspectToy", "Obejrzyj zabawkę");
	if (Key == "tide_glass") return LOCTEXT("PInspectGlass", "Obejrzyj szkło");
	if (Key == "lift_ticket") return LOCTEXT("PInspectLiftTicket", "Przeczytaj kartkę przy windzie");
	if (Key == "bus_photo") return LOCTEXT("PInspectBusPhoto", "Obejrzyj zdjęcie przy rozkładzie");
	if (Key == "watch_signal") return LOCTEXT("PInspectSignal", "Przeczytaj sygnały alarmowe");
	if (IsBattery(Key)) return LOCTEXT("PBattery", "Wymień baterie w latarce");
	return FText::GetEmpty();
}

void AUndertowNightDirector::HandleInteract(FName Key, AUndertowCharacter* Player)
{
	if (!IsAvailable(Key)) return;
	UE_LOG(LogTemp, Log, TEXT("Night: use %s (night %d step %d)"), *Key.ToString(), Night, Step);

	if (Key == "mailbox")
	{
		AdvanceTo(1, LOCTEXT("FindCard", "Wejdź do 3B na trzecim poziomie. Na stole czeka kartka."));
		OnStoryText.Broadcast("card", LOCTEXT("Mailbox", "Poczta dla 3B. Na ostatniej kopercie dopisano: „Nie ma jej od wtorku. Jeśli jesteś z rodziny, zacznij od stołu w kuchni.”"));
	}
	else if (Key == TEXT("memory"))
	{
		const bool bCard = Night == 1;
		if (!bCard)
		{
			FTransform Radio;
			if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this);
				Audio && MarkerTransform(TEXT("UT_Radio_3B"), Radio))
			{
				Audio->PlayVoicemailAt(Radio.GetLocation());
			}
		}
		OnStoryText.Broadcast(bCard ? FName("card") : FName("voicemail"), bCard
			? LOCTEXT("Card", "Wszystkiego najlepszego. Chciałam dać Ci tę kartkę osobiście. Wpadnij, jak przestanie padać. Zostawię zapalone światło.")
			: LOCTEXT("Voice", "To ja. Nastawiłam wodę na herbatę. Jak jeszcze wpadniesz, masz klucz. Znowu zgasło światło nad twoimi drzwiami. U mnie będzie się paliło."));
		AdvanceTo(bCard ? 2 : NightTwoVoiceHeard, bCard ? LOCTEXT("TakeBox", "Zanieś pudło do auta.")
			: LOCTEXT("TakeRadio", "Weź radio. W środku została taśma z tamtej nocy."));
	}
	else if (Key == TEXT("pack"))
	{
		if (Night == 2)
		{
			FTransform Radio;
			if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this);
				Audio && MarkerTransform(TEXT("UT_Radio_3B"), Radio))
			{
				Audio->PlayRadioAt(Radio.GetLocation());
			}
		}
		AdvanceTo(Night == 1 ? 3 : NightTwoCarryingRadio, Night == 1
			? LOCTEXT("BoxVan", "Włóż pudło do bagażnika.") : LOCTEXT("RadioVan", "Zanieś radio do auta."));
		StageTenantForNight();
	}
	else if (Key == TEXT("van"))
	{
		if (Night == 3)
		{
			bEnded = true;
			UE_LOG(LogTemp, Log, TEXT("Night: ENDING LeaveInVan"));
			PlayEnding(EUndertowEnding::LeaveInVan);
			return;
		}
		if (Night == 1 && Step == 0)
		{
			OnStoryText.Broadcast("van_empty", LOCTEXT("VanEmpty", "Jeszcze nic do załadowania."));
			return;
		}
		if (Night == 1 && Step == 3)
		{
			AdvanceTo(4, LOCTEXT("FindCaretaker", "Sprawdź zeszyt dozorcy w 2A, na piętrze nad wejściem."));
			OnStoryText.Broadcast("card", LOCTEXT("BoxContainsNote", "Na dnie pudła leży kartka od babci. „Gdyby znowu zamknęli bramę do lasu, klucz będzie u dozorcy. On wie, gdzie szukać papierów.”"));
			return;
		}
		OnStoryText.Broadcast(NAME_None, FText::GetEmpty());
		if (Night == 1 && Step == 6)
		{
			// End of the first street: the Tenant hunts the player to the service lift.
			AdvanceTo(7, LOCTEXT("RunToLift", "Biegnij do windy! Nie oglądaj się."));
			if (AUndertowLiftChase* Chase = AUndertowLiftChase::Begin(this, Tenant))
			{
				TWeakObjectPtr<AUndertowLiftChase> WeakChase = Chase;
				GetWorldTimerManager().SetTimer(LiftChaseTimer, [this, WeakChase]()
				{
					if (WeakChase.IsValid() && !WeakChase->IsFinished()) return;
					GetWorldTimerManager().ClearTimer(LiftChaseTimer);
					const bool bCaught = WeakChase.IsValid() && WeakChase->WasCaught();
					if (WeakChase.IsValid()) WeakChase->Destroy();
					if (bCaught) return; // normal catch/death flow already took over
					StartNight(Night + 1);
					TeleportPlayerToLobby();
				}, 0.25f, true);
				return;
			}
		}
		StartNight(Night + 1);
		TeleportPlayerToLobby();
	}
	else if (Key == TEXT("wardrobe"))
	{
		FTransform T;
		const bool bIn = !Player->IsHiding();
		if (MarkerTransform(bIn ? FName("UT_Hide_3B_Inside") : FName("UT_Hide_3B_Exit"), T)) Player->SetHiding(bIn, T);
	}
	else if (Key == TEXT("door4b"))
	{
		bEnded = true;
		UE_LOG(LogTemp, Log, TEXT("Night: ENDING Open4B"));
		PlayEnding(EUndertowEnding::Open4B);
	}
	else if (Key == "registry")
	{
		AdvanceTo(5, LOCTEXT("TakeGateKey", "Weź klucz ze stolika przy metalowej szafce."));
		OnStoryText.Broadcast("card", LOCTEXT("CaretakerBook", "25 listopada. Prąd odłączono o 23.17. Dyżurny z pompowni nie wrócił. Pani z 3B czekała na wnuka i nie chciała oddać klucza. Ostatecznie zostawiła go na biurku."));
	}
	else if (Key == "key")
	{
		AdvanceTo(6, LOCTEXT("CloseFirstNight", "Zamknij bagażnik. Do lasu wrócisz jutro."));
	}
	else if (Key == "forest_gate")
	{
		AdvanceTo(1, LOCTEXT("WalkToCabin", "Na rozwidleniu skręć do leśniczówki. Poszukaj rejestru odpraw."));
		if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this))
		{
			Audio->PlayDoorAt(Player->GetActorLocation());
		}
	}
	else if (Key == "cabin_log")
	{
		AdvanceTo(2, LOCTEXT("GoToPump", "Wróć na drogę i skręć przy znaku POMPOWNIA."));
		OnStoryText.Broadcast("card", LOCTEXT("ForestLog", "23.04. W meldunku skreślono słowo „ewakuacja”. Dopisek babci pod spodem: „Nikt po nich nie zszedł. Mam taśmę. Kod do pompowni jest na odwrocie.”"));
	}
	else if (Key == "pump_door")
	{
		AdvanceTo(3, LOCTEXT("OpenValve", "Zamknij czerwony dopływ, potem otwórz żółte obejście w głębi hali."));
		if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this))
		{
			Audio->PlayDoorAt(Player->GetActorLocation());
		}
	}
	else if (Key == "valve")
	{
		bIntakeClosed = true;
		SetObjective(LOCTEXT("OpenBypass", "Otwórz żółte obejście w głębi hali, żeby zrzucić ciśnienie."));
		if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this))
		{
			Audio->PlayValveAt(Player->GetActorLocation());
		}
	}
	else if (Key == "bypass")
	{
		if (!bIntakeClosed)
		{
			OnStoryText.Broadcast("van_empty", LOCTEXT("PressureLimit", "Wskazówka jest na czerwonym. Najpierw zamknij dopływ przy wejściu."));
			return;
		}
		AdvanceTo(4, LOCTEXT("ReadPumpLog", "Zabierz raport ze stolika w biurze za przepierzeniem."));
		OnStoryText.Broadcast("van_empty", LOCTEXT("ValveFeedback", "Rura drgnęła. Po chwili woda ucichła."));
		if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this))
		{
			Audio->PlayValveAt(Player->GetActorLocation());
		}
	}
	else if (Key == "pump_log")
	{
		AdvanceTo(NightTwoReturnToFlat, LOCTEXT("ReturnTo3B", "W 3B poszukaj kasety w szafce za drewnianą ścianką."));
		OnStoryText.Broadcast("card", LOCTEXT("PumpLog", "Oryginał raportu. Podpis dyżurnego dopisano po jego zaginięciu. Babcia dodała swój adres, 3B, i godzinę nagrania: 23.17. Została w bloku, bo miała nadzieję, że jeszcze przyjdziesz."));
		SaveNight();
	}
	else if (Key == "cassette")
	{
		AdvanceTo(NightTwoTapeFound, LOCTEXT("PlayTape", "Włóż kasetę do radia na stole w kuchni."));
		OnStoryText.Broadcast("card", LOCTEXT("CassetteLabel", "Na etykiecie widać datę 25 listopada i skreślone nazwisko dyżurnego. Babcia ręcznie dopisała: „Strona A: dla ciebie. Strona B: puścić w radiu.”"));
	}
	else if (Key == "receiver_key")
	{
		AdvanceTo(1, LOCTEXT("TakeRadioToReceiver", "Otwórz stację nasłuchu na końcu falochronu i podłącz radio."));
	}
	else if (Key == "broadcast")
	{
		AdvanceTo(2, LOCTEXT("ChooseWhatRemains", "Zanieś raport pod 4B albo wróć do auta i odjedź z taśmą."));
		OnStoryText.Broadcast("voicemail", LOCTEXT("Broadcast", "Jeśli ktoś tego słucha, o 23.17 na dole wciąż byli ludzie. Ich nazwiska są w raporcie. Nie pozwólcie wyrwać tej kartki."));
		if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this))
		{
			Audio->PlayBroadcastAt(Player->GetActorLocation());
		}
	}
	else if (IsOptionalMemory(Key))
	{
		FoundExtras.Add(Key);
		FText Detail;
		if (Key == "toy")
			Detail = LOCTEXT("ForestToy", "Pod zabawką schowano paragon z 1998 roku. Na drugiej stronie babcia narysowała kredką ten sam las i dopisała: „Tu też się bałeś.”");
		else if (Key == "tide_glass")
			Detail = LOCTEXT("TideGlass", "Szkło z dna butelki. Patrząc pod światło, można przeczytać wydrapane „23:17”.");
		else if (Key == "bus_photo")
			Detail = LOCTEXT("BusMemory", "Przy rozkładzie ktoś wsunął zdjęcie z ostatniego dnia lata. Babcia stoi na przystanku w tym samym płaszczu, który pamiętasz z dzieciństwa. Z tyłu: „Daj znać, kiedy ruszysz.”");
		else if (Key == "watch_signal")
			Detail = LOCTEXT("WatchMemory", "Przy brzegu wołali o pomoc światłem. Trzy krótkie błyski, przerwa, znowu trzy. Pod tabelką ktoś dopisał, że po północy z lasu odpowiadało czwarte.");
		else
			Detail = LOCTEXT("LiftTicket", "Z tyłu starego biletu z windy ktoś napisał: „Jeśli zatrzyma się między piętrami, nie odpowiadaj.”");
		OnStoryText.Broadcast("card", Detail);
	}
	else if (IsBattery(Key) && Player)
	{
		if (!Player->TryRechargeFlashlight(63.f))
		{
			OnStoryText.Broadcast("van_empty", LOCTEXT("BatteryFull", "Baterie w latarce są jeszcze pełne."));
			return;
		}
		FoundExtras.Add(Key);
		const FName PropTag(*FString::Printf(TEXT("UT_Cell_%s"), *Key.ToString()));
		for (TActorIterator<AActor> Actor(GetWorld()); Actor; ++Actor)
		{
			if (Actor->ActorHasTag(PropTag)) Actor->SetActorHiddenInGame(true);
		}
		OnStoryText.Broadcast("van_empty", LOCTEXT("BatteryChanged", "Nowe baterie. Latarka znów świeci jasno."));
	}
}

void AUndertowNightDirector::RestartNight()
{
	const bool bWasCaught = bRestarting;
	GetWorldTimerManager().ClearTimer(CatchTimer);
	if (AUndertowCharacter* Player = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		Player && Player->IsHiding())
	{
		Player->SetHiding(false, Player->GetActorTransform());
	}
	OnStoryText.Broadcast(NAME_None, FText::GetEmpty());
	StartNight(Night, bWasCaught && Step >= NightTwoReturnToFlat ? NightTwoReturnToFlat : 0);
	TeleportPlayerToLobby();
	if (bWasCaught)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			PC->SetIgnoreMoveInput(false);
			PC->SetIgnoreLookInput(false);
			if (PC->PlayerCameraManager)
			{
				PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.6f, FLinearColor::Black);
			}
		}
	}
}

void AUndertowNightDirector::TeleportPlayerToLobby() const
{
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (Pawn && It->ActorHasTag(TEXT("UT_LobbyStart")))
		{
			Pawn->TeleportTo(It->GetActorLocation(), It->GetActorRotation());
			if (AController* C = Pawn->GetController()) C->SetControlRotation(It->GetActorRotation());
			return;
		}
	}
}

void AUndertowNightDirector::SaveNight() const
{
	if (bIgnoreCheckpointWrite)
	{
		return;
	}
	GConfig->SetInt(SaveSection, TEXT("Night"), Night, GGameUserSettingsIni);
	GConfig->SetInt(SaveSection, TEXT("CheckpointStep"),
		Night == 2 && Step >= NightTwoReturnToFlat ? NightTwoReturnToFlat : 0, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

int32 AUndertowNightDirector::LoadCheckpointStep() const
{
	int32 SavedStep = 0;
	if (!bIgnoreCheckpointWrite)
	{
		GConfig->GetInt(SaveSection, TEXT("CheckpointStep"), SavedStep, GGameUserSettingsIni);
	}
	return SavedStep;
}

int32 AUndertowNightDirector::LoadNight() const
{
	int32 Saved = 1;
	GConfig->GetInt(SaveSection, TEXT("Night"), Saved, GGameUserSettingsIni);
#if !UE_BUILD_SHIPPING
	int32 Forced = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("UndertowNight="), Forced)) Saved = Forced;
#endif
	return Saved;
}


bool AUndertowNightDirector::MarkerTransform(FName Tag, FTransform& Out) const
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag)) { Out = It->GetActorTransform(); return true; }
	}
	return false;
}

void AUndertowNightDirector::UpdatePackedProps() const
{
	for (TActorIterator<AActor> Actor(GetWorld()); Actor; ++Actor)
	{
		if (Actor->ActorHasTag(TEXT("UT_Packing_3B_Model")))
		{
			Actor->SetActorHiddenInGame(Night != 1 || Step >= 3);
		}
		else if (Actor->ActorHasTag(TEXT("UT_Radio_3B_Model")))
		{
			Actor->SetActorHiddenInGame(Night == 3 || (Night == 2 && Step >= NightTwoCarryingRadio));
		}
		else if (Actor->ActorHasTag(TEXT("UT_CaretakerKeyProp")))
		{
			Actor->SetActorHiddenInGame(Night != 1 || Step >= 6);
		}
		else if (Actor->ActorHasTag(TEXT("UT_ReportIn4B")))
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
}

void AUndertowNightDirector::StageTenantForNight()
{
	if (!Tenant) return;
	FTransform T;
	if (Night == 1 && MarkerTransform(TEXT("UT_Tenant_N1_Glimpse"), T))
	{
		Tenant->PlaceAt(T.GetLocation() - FVector(0, 0, 0), T.Rotator().Yaw);
		Tenant->SetState(ETenantState::Glimpse);
	}
	else if (Night == 2 && !bHuntDone && MarkerTransform(TEXT("UT_Tenant_N2_Enter"), T))
	{
		Tenant->PlaceAt(T.GetLocation(), T.Rotator().Yaw);
		Tenant->SetState(ETenantState::Stalk);
		SetObjective(LOCTEXT("Hide", "Ktoś jest na korytarzu."));
	}
}

void AUndertowNightDirector::OnPlayerCaught()
{
	if (bEnded || bRestarting)
	{
		return;
	}
	bRestarting = true;
	if (Tenant) Tenant->SetState(ETenantState::Dormant);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, 0.4f, FLinearColor::Black, false, true);
		}
	}
	OnStoryText.Broadcast("death", LOCTEXT("Death", "Już za późno."));
	if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this))
	{
		Audio->SetThreat(0.f);
		Audio->PlayDeathLine();
	}
	GetWorldTimerManager().SetTimer(CatchTimer, this, &AUndertowNightDirector::RestartNight, 2.2f, false);
}

void AUndertowNightDirector::OnTenantPassed()
{
	bHuntDone = true;
	SetObjective(LOCTEXT("RadioVan2", "Cicho. Czas wrócić do auta."));
}


bool AUndertowNightDirector::BuildVanShot(FTransform& OutCamera)
{
	UWorld* World = GetWorld();
	const FVector Origin(0.f, -8500.f, 280.f);
	UStaticMesh* CabinMesh = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/Environment/Props/PanelVan/SM_PanelVan_Cabin.SM_PanelVan_Cabin"));
	UStaticMesh* CoatMesh = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/Environment/Tenant/SM_Tenant_WetCoat.SM_Tenant_WetCoat"));
	if (!CabinMesh || !CoatMesh)
	{
		UE_LOG(LogTemp, Error, TEXT("Ending: cabin or coat mesh failed to load."));
		return false;
	}

	const auto PlaceMesh = [World](UStaticMesh* Asset, const FVector& Position, const FRotator& Rotation, const FVector& Scale)
	{
		AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Position, Rotation);
		if (Actor)
		{
			UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
			Mesh->SetMobility(EComponentMobility::Movable);
			Mesh->SetStaticMesh(Asset);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Actor->SetActorScale3D(Scale);
		}
		return Actor;
	};
	AStaticMeshActor* Cabin = PlaceMesh(CabinMesh, Origin, FRotator::ZeroRotator, FVector::OneVector);
	AStaticMeshActor* Passenger = PlaceMesh(CoatMesh, Origin + FVector(25.f, -43.f, 36.f),
		FRotator(0.f, -90.f, 0.f), FVector(0.65f, 0.65f, 0.54f));
	if (!Cabin || !Passenger)
	{
		return false;
	}

	const auto AddLight = [World, Origin](const FVector& Offset, const FLinearColor& Color, float Intensity)
	{
		if (APointLight* Actor = World->SpawnActor<APointLight>(Origin + Offset, FRotator::ZeroRotator))
		{
			UPointLightComponent* Light = Actor->PointLightComponent;
			Light->SetMobility(EComponentMobility::Movable);
			Light->SetAttenuationRadius(280.f);
			Light->SetIntensity(Intensity);
			Light->SetLightColor(Color);
			Light->SetSourceRadius(20.f);
			Light->SetCastShadows(false);
		}
	};

	AddLight(FVector(-53.f, -51.f, 167.f), FLinearColor(0.48f, 0.65f, 0.88f), 195.f);
	AddLight(FVector(-95.f, 56.f, 148.f), FLinearColor(0.65f, 0.76f, 0.90f), 200.f);
	AddLight(FVector(-126.f, 25.f, 116.f), FLinearColor(0.91f, 0.53f, 0.29f), 68.f);

	const FVector Mirror = Origin + FVector(-103.6f, 0.f, 173.6f);
	const FVector ReflectFrom = Mirror + FVector(3.5f, 0.f, 0.f);
	const FVector ReflectToward = Origin + FVector(27.f, -46.f, 143.f);
	ASceneCapture2D* Capture = World->SpawnActor<ASceneCapture2D>(ReflectFrom, (ReflectToward - ReflectFrom).Rotation());
	UStaticMeshComponent* Glass = Cabin->GetStaticMeshComponent();
	const int32 WindowIndex = Glass->GetMaterialIndex(TEXT("Van_Glass"));
	if (WindowIndex != INDEX_NONE)
	{
		if (UMaterialInterface* Rain = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/Environment/Staging/M_WindowRain.M_WindowRain")))
		{
			Glass->SetMaterial(WindowIndex, Rain);
		}
	}
	const int32 MirrorIndex = Glass->GetMaterialIndex(TEXT("Van_Mirror"));
	if (!Capture || MirrorIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Error, TEXT("Ending: missing van mirror capture or material slot."));
		return false;
	}

	UTextureRenderTarget2D* Reflection = NewObject<UTextureRenderTarget2D>(Capture);
	Reflection->RenderTargetFormat = RTF_RGBA16f;
	Reflection->ClearColor = FLinearColor::Black;
	Reflection->InitAutoFormat(512, 156);
	Reflection->UpdateResourceImmediate(true);
	if (UMaterialInstanceDynamic* MirrorMaterial = Glass->CreateDynamicMaterialInstance(MirrorIndex))
	{
		MirrorMaterial->SetTextureParameterValue(TEXT("ReflectionFrame"), Reflection);
	}
	else
	{
		return false;
	}
	USceneCaptureComponent2D* ReflectionCamera = Capture->GetCaptureComponent2D();
	ReflectionCamera->TextureTarget = Reflection;
	ReflectionCamera->CaptureSource = SCS_SceneColorHDR;
	ReflectionCamera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	ReflectionCamera->ShowOnlyActorComponents(Passenger);
	ReflectionCamera->FOVAngle = 50.f;
	ReflectionCamera->bCaptureEveryFrame = true;
	ReflectionCamera->bCaptureOnMovement = false;
	FTimerHandle MirrorTimer;
	GetWorldTimerManager().SetTimer(MirrorTimer,
		FTimerDelegate::CreateWeakLambda(ReflectionCamera, [ReflectionCamera]()
		{
			ReflectionCamera->bCaptureEveryFrame = false;
			ReflectionCamera->CaptureScene();
		}), 1.4f, false);

	const FVector Eye = Origin + FVector(19.f, 42.f, 149.f);
	OutCamera = FTransform((Mirror - Eye).Rotation(), Eye);
	UE_LOG(LogTemp, Log, TEXT("Ending: passenger in cabin; mirror captured at 512x156."));
	return true;
}

void AUndertowNightDirector::PlayEnding(EUndertowEnding Ending)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		CompletedEnding = Ending;
		OnEnding.Broadcast(Ending);
		return;
	}
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	if (Tenant) Tenant->SetState(ETenantState::Dormant);
	OnStoryText.Broadcast(NAME_None, FText::GetEmpty());

	FTransform View = PC->GetViewTarget() ? PC->GetViewTarget()->GetActorTransform() : FTransform::Identity;
	FTransform Door;
	const bool bCabin = Ending == EUndertowEnding::LeaveInVan;
	bool bHasShot = false;
	if (bCabin)
	{
		bHasShot = BuildVanShot(View);
		MarkerTransform(TEXT("UT_Van_Interact"), Door);
	}
	else
	{
		bHasShot = MarkerTransform(TEXT("UT_End_4B_Camera"), View);
		MarkerTransform(TEXT("UT_End_4B"), Door);
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("UT_AcceptDoorMesh")))
			{
				It->SetActorEnableCollision(false);
				It->SetActorHiddenInGame(true);
			}
			else if (It->ActorHasTag(TEXT("UT_ReportIn4B")))
			{
				It->SetActorHiddenInGame(false);
			}
		}
	}
	if (AUndertowAudioDirector* Audio = AUndertowAudioDirector::Get(this))
	{
		Audio->SetFinaleMix(bCabin);
		if (!bCabin)
		{
			Audio->PlayDoorAt(Door.GetLocation());
		}
	}

	ACameraActor* Shot = bHasShot
		? GetWorld()->SpawnActor<ACameraActor>(View.GetLocation(), View.Rotator())
		: nullptr;
	if (Shot)
	{
		UCameraComponent* Camera = Shot->GetCameraComponent();
		Camera->SetFieldOfView(bCabin ? 51.f : 71.f);
		if (bCabin)
		{
			// A fixed exposure keeps the windshield dark while the mirror is readable.
			FPostProcessSettings& Settings = Camera->PostProcessSettings;
			Settings.bOverride_AutoExposureMethod = true;
			Settings.AutoExposureMethod = AEM_Manual;
			Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
			Settings.AutoExposureApplyPhysicalCameraExposure = false;
			Settings.bOverride_AutoExposureBias = true;
			Settings.AutoExposureBias = -0.30f;
		}
	}
	if (!Shot)
	{
		UE_LOG(LogTemp, Error, TEXT("Ending: shot unavailable for %s."), *UEnum::GetValueAsString(Ending));
	}
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, 0.7f, FLinearColor::Black, false, true);
	}
	const TWeakObjectPtr<APlayerController> Player = PC;
	const TWeakObjectPtr<ACameraActor> Camera = Shot;
	FTimerHandle RevealTimer;
	GetWorldTimerManager().SetTimer(RevealTimer, FTimerDelegate::CreateWeakLambda(this, [Player, Camera]()
	{
		if (APlayerController* Controller = Player.Get())
		{
			if (ACameraActor* EndingCamera = Camera.Get())
			{
				Controller->SetViewTarget(EndingCamera);
			}
			if (Controller->PlayerCameraManager)
			{
				Controller->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.75f, FLinearColor::Black);
			}
		}
	}), 0.72f, false);

	FTimerHandle FadeTimer;
	GetWorldTimerManager().SetTimer(FadeTimer, FTimerDelegate::CreateWeakLambda(this, [Player]()
	{
		if (APlayerController* Controller = Player.Get(); Controller && Controller->PlayerCameraManager)
		{
			Controller->PlayerCameraManager->StartCameraFade(0.f, 1.f, 1.7f, FLinearColor::Black, false, true);
		}
	}), 6.2f, false);

	FTimerHandle CreditsTimer;
	GetWorldTimerManager().SetTimer(CreditsTimer, FTimerDelegate::CreateWeakLambda(this, [this, Ending]()
	{
		CompletedEnding = Ending;
		UE_LOG(LogTemp, Log, TEXT("Night: ending complete %s"), *UEnum::GetValueAsString(Ending));
		OnEnding.Broadcast(Ending);
	}), 8.f, false);
}

void AUndertowNightDirector::QATeleport(FName Tag, const FVector& Offset)
{
	FTransform T;
	APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (P && MarkerTransform(Tag, T)) P->TeleportTo(T.GetLocation() + Offset, P->GetActorRotation());
}

void AUndertowNightDirector::QAUse(FName Key)
{
	AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	UE_LOG(LogTemp, Log, TEXT("QAS: use %s available=%d prompt=\"%s\""), *Key.ToString(), IsAvailable(Key) ? 1 : 0, *GetPromptFor(Key).ToString());
	for (AUndertowStoryInteract* Target : Targets)
	{
		if (Target && Target->GetKey() == Key)
		{
			IUndertowInteractable::Execute_Interact(Target, P);
			UE_LOG(LogTemp, Log, TEXT("QAS: -> night %d step %d objective \"%s\""), Night, Step, *Objective.ToString());
			return;
		}
	}
	QAExpect(false, *FString::Printf(TEXT("missing interaction actor %s"), *Key.ToString()));
}

void AUndertowNightDirector::QAExpect(bool bOk, const TCHAR* What)
{
	if (bOk) { UE_LOG(LogTemp, Log, TEXT("QAS: PASS %s"), What); return; }
	UE_LOG(LogTemp, Error, TEXT("QAS: FAIL %s (night %d step %d tenant %s)"), What, Night, Step, Tenant ? *UEnum::GetValueAsString(Tenant->GetState()) : TEXT("none"));
	bQAStory = false;
	FPlatformMisc::RequestExitWithStatus(false, 3);
}

void AUndertowNightDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickDoors(DeltaSeconds);
	{
		// Ambience: flickering outdoor lamps and wind-swayed pines.
		TArray<FLamp>& Lamps = AmbLamps;
		TArray<FTree>& Trees = AmbTrees;
		if (!bAmbInit)
		{
			bAmbInit = true; Lamps.Reset(); Trees.Reset(); AmbTime = 0.f;
			for (TActorIterator<AActor> It(GetWorld()); It; ++It)
			{
				if (It->ActorHasTag(TEXT("UT_FlickerLamp")))
				{
					if (UPointLightComponent* L = It->FindComponentByClass<UPointLightComponent>())
					{
						L->SetMobility(EComponentMobility::Movable);
						Lamps.Add({ L, L->Intensity, FMath::FRand() * 100.f });
					}
				}
				else if (It->ActorHasTag(TEXT("UT_SwayTree")))
				{
					Trees.Add({ *It, It->GetActorRotation(), FMath::FRand() * 100.f });
				}
			}
		}
		AmbTime += DeltaSeconds;
		for (const FLamp& Lamp : Lamps)
		{
			UPointLightComponent* L = Lamp.L.Get(); if (!L) continue;
			const float Noise = FMath::PerlinNoise1D(AmbTime * 3.f + Lamp.Seed);
			const bool bDrop = FMath::PerlinNoise1D(AmbTime * 0.7f + Lamp.Seed * 2.f) > 0.42f;
			L->SetIntensity(Lamp.Base * (bDrop ? 0.15f : 0.9f + 0.1f * Noise));
		}
		const float Gust = 0.6f + 0.4f * FMath::Sin(AmbTime * 0.3f);
		for (const FTree& Tree : Trees)
		{
			AActor* A = Tree.A.Get(); if (!A) continue;
			const float Sway = FMath::Sin(AmbTime * 0.9f + Tree.Seed) * 1.4f * Gust;
			A->SetActorRotation(Tree.Base + FRotator(Sway * 0.5f, 0.f, Sway));
		}
	}
	{
		// Swinging house doors (tag UT_SwingDoor): hinge on the leaf's west edge, open as the player nears.
		TArray<FSwingPart>& Parts = SwingParts;
		FVector& Hinge = SwingHinge;
		float& Open = SwingOpen;
		if (!bSwingInit)
		{
			bSwingInit = true; Parts.Reset(); Open = 0.f;
			float MinX = TNumericLimits<float>::Max(); float SumY = 0.f;
			for (TActorIterator<AActor> It(GetWorld()); It; ++It)
			{
				if (!It->ActorHasTag(TEXT("UT_SwingDoor"))) continue;
				Parts.Add({ *It, It->GetActorTransform() });
				FVector O, E; It->GetActorBounds(false, O, E);
				MinX = FMath::Min(MinX, O.X - E.X); SumY += O.Y;
			}
			if (Parts.Num()) Hinge = FVector(MinX, SumY / Parts.Num(), 0.f);
		}
		if (Parts.Num())
		{
			const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
			const bool bNear = P && FVector::Dist2D(P->GetActorLocation(), Hinge + FVector(130.f, 0.f, 0.f)) < 320.f;
			const float Goal = bNear ? 1.f : 0.f;
			if (!FMath::IsNearlyEqual(Open, Goal))
			{
				Open = FMath::FInterpTo(Open, Goal, DeltaSeconds, bNear ? 3.f : 1.6f);
				const FQuat Swing(FVector::UpVector, FMath::DegreesToRadians(95.f * FMath::SmoothStep(0.f, 1.f, Open)));
				for (const FSwingPart& Part : Parts)
				{
					AActor* A = Part.Actor.Get(); if (!A) continue;
					const FVector Rel = Part.Closed.GetLocation() - FVector(Hinge.X, Hinge.Y, Part.Closed.GetLocation().Z);
					A->SetActorLocationAndRotation(FVector(Hinge.X, Hinge.Y, Part.Closed.GetLocation().Z) + Swing.RotateVector(Rel),
						Swing * Part.Closed.GetRotation());
				}
			}
		}
	}
	if (!bQAStory) return;
	AUndertowCharacter* P = Cast<AUndertowCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bCatch = QABranch == TEXT("catch");
	const bool bShot = QABranch == TEXT("shot-van");
	const bool bVan = bShot || QABranch == TEXT("van");
	const bool bFinish = bVan || QABranch == TEXT("door");
	QATime += DeltaSeconds;
	if (bShot && QAStep == 0 && QATime >= 1.5f)
	{
		StartNight(3);
		QAUse("receiver_key");
		QAUse("broadcast");
		QAStep = 105;
	}
	// Hiding phase is driven continuously (react to the listening cue like a player).
	if (QAStep == 100)
	{
		const bool bListen = Tenant && Tenant->IsListening();
		if (bListen && !bCatch && P && !P->IsHoldingBreath()) { UE_LOG(LogTemp, Log, TEXT("QAS: cue seen, holding breath (breath=%.2f)"), P->GetBreathPercent()); P->BreathPressed(); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/HUD_Hiding_Cue.png"), true, false); }
		if (Night != 2 || (Tenant && Tenant->GetState() == ETenantState::Dormant) || QATime > 60.f) { QAStep = 101; QATime = 0.f; }
		return;
	}
	// Lift ride: wait for the chase sequence to carry the player down into night 2.
	if (QAStep == 8 && Night == 1)
	{
		if (QATime > 45.f) { QAExpect(false, TEXT("lift ride reached night 2")); QATime = 0.f; }
		return;
	}
	if (QAStep == 8 && QATime >= 1.5f) QAExpect(Night == 2 && IsAvailable("forest_gate"), TEXT("lift ride advanced to night 2"));
	if (QATime < 1.5f) return;
	QATime = 0.f;
	switch (QAStep++)
	{
	case 0: QAExpect(Night == 1, TEXT("start on night 1")); QAUse("van"); QAExpect(Step == 0, TEXT("empty van does not advance night")); break;
	case 1: QAUse("mailbox"); break;
	case 2: QAUse("memory"); break;
	case 3: FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/HUD_Card.png"), true, false); QAUse("pack"); break;
	case 4: QAUse("van"); QAExpect(Night == 1 && IsAvailable("registry"), TEXT("box unloaded and 2A objective unlocked")); break;
	case 5: QAUse("registry"); break;
	case 6: QAUse("key"); QAExpect(IsAvailable("van"), TEXT("collected the forest key")); break;
	case 7: QAUse("van"); QAExpect(Night == 1 && Step == 7, TEXT("trunk starts the lift chase")); QATeleport("UT_LiftInside", FVector::ZeroVector); break;
	case 8: QAUse("forest_gate"); QAExpect(IsAvailable("cabin_log"), TEXT("gate unlocked the woodland route")); break;
	case 9: QAUse("cabin_log"); break;
	case 10: QAUse("pump_door"); QAExpect(IsAvailable("valve"), TEXT("cabin register unlocked the pump house")); break;
	case 11: QAUse("bypass"); QAExpect(!IsAvailable("pump_log"), TEXT("bypass first does not clear pressure")); break;
	case 12: QAUse("valve"); QAUse("bypass"); QAExpect(IsAvailable("pump_log"), TEXT("ordered valves clear pressure")); break;
	case 13: QAUse("pump_log"); QAExpect(Step == NightTwoReturnToFlat && IsAvailable("cassette"), TEXT("pump report unlocked the cassette checkpoint")); break;
	case 14: QAUse("cassette"); break;
	case 15: QAUse("memory"); QATeleport("UT_Hide_3B_Exit", FVector::ZeroVector); break;
	case 16: QAUse("pack"); QAExpect(Tenant && Tenant->GetState() == ETenantState::Stalk, TEXT("tenant stalking after radio")); break;
	case 17: QAUse("wardrobe"); QAExpect(P && P->IsHiding(), TEXT("player hidden")); QAStep = 100; QATime = 0.f; break;
	case 101:
		if (bCatch && bRestarting)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/HUD_Death.png"), true, false);
		}
		break;
	case 102:
		if (bCatch)
		{
			QAExpect(Night == 2 && Step == NightTwoReturnToFlat && P && !P->IsHiding(),
				TEXT("CATCH branch: breathing was heard, reset to the 3B checkpoint"));
			UE_LOG(LogTemp, Log, TEXT("QAS: branch catch complete")); bQAStory = false; UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false); break;
		}
		QAExpect(Night == 2 && bHuntDone && P && P->IsHiding(), TEXT("SUCCESS branch: tenant retreated, player still hidden"));
		if (P) P->BreathReleased();
		QAUse("wardrobe"); break;
	case 103: QAUse("van"); QAExpect(Night == 3 && !IsAvailable("door4b") && !IsAvailable("van"),
		TEXT("night 3 requires the broadcast")); break;
	case 104: QAUse("receiver_key"); QAUse("broadcast"); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/HUD_Night3.png"), true, false);
		QAExpect(IsAvailable("door4b") && IsAvailable("van"), TEXT("broadcast unlocked both endings")); break;
	case 105:
		if (bFinish)
		{
			QAUse(bVan ? FName("van") : FName("door4b"));
			QAExpect(bEnded, TEXT("ending sequence started"));
			break;
		}
		UE_LOG(LogTemp, Log, TEXT("QAS: branch success complete"));
		bQAStory = false;
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		break;
	case 107:
	{
		const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		QAExpect(PC && Cast<ACameraActor>(PC->GetViewTarget()), TEXT("view cut to the ending camera"));
		if (bQAStory)
		{
			const TCHAR* File = bVan ? TEXT("Screenshots/UI/Ending_Van.png") : TEXT("Screenshots/UI/Ending_4B.png");
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / File, true, false);
		}
		break;
	}
	case 111:
		QAExpect(CompletedEnding == (bVan ? EUndertowEnding::LeaveInVan : EUndertowEnding::Open4B),
			TEXT("correct ending reached credits"));
		break;
	case 112:
		if (bQAStory)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/UI/Credits.png"), true, false);
		}
		break;
	case 113:
		if (bQAStory)
		{
			UE_LOG(LogTemp, Log, TEXT("QAS: branch %s complete"), *QABranch);
			bQAStory = false;
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		break;
	default: break;
	}
}

#undef LOCTEXT_NAMESPACE
