#include "UndertowCareHome.h"

#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr uint8 OpeningClues = 0b111;
	constexpr ECareClue ValveOrder[] = { ECareClue::DrainValve, ECareClue::FeedValve, ECareClue::ReturnValve };
	constexpr ECareClue SignalOrder[] = { ECareClue::SignalLow, ECareClue::SignalHigh, ECareClue::SignalMid };
}

bool AUndertowCareHome::HasCompleteStory() const
{
	return (ReadClues & OpeningClues) == OpeningClues
		&& (!bExpandedStory || StoryClues.Contains(ECareClue::LastLetter));
}

void AUndertowCareHome::OpenStoryGate(FName Tag)
{
	TWeakObjectPtr<AActor>* Entry = StoryGates.Find(Tag);
	AActor* Door = Entry ? Entry->Get() : nullptr;
	if (!Door || !Door->GetActorEnableCollision()) return;

	const FVector Center = Door->GetActorLocation();
	const FVector Scale = Door->GetActorScale3D();
	const FVector Wing = Scale.X > Scale.Y ? FVector(Scale.X * 50.f, 0.f, 0.f)
		: FVector(0.f, Scale.Y * 50.f, 0.f);
	PlayBuildingSound(ChairCreak, Center, 0.6f, 0.79f);
	if (USceneComponent* Root = Door->GetRootComponent())
	{
		Root->SetMobility(EComponentMobility::Movable);
	}
	Door->SetActorEnableCollision(false);
	if (!Door->SetActorLocationAndRotation(Center - Wing + Wing.RotateAngleAxis(90.f, FVector::UpVector),
		FRotator(0.f, 90.f, 0.f)))
	{
		Door->SetActorHiddenInGame(true);
	}
	UE_LOG(LogTemp, Display, TEXT("CareStory: opened %s"), *Tag.ToString());
}

void AUndertowCareHome::ReadSequence(ECareClue Clue, TConstArrayView<ECareClue> Order, uint8& Position,
	ECareClue Instruction, FName GateTag, const TCHAR* Title, const TCHAR* Reset, const TCHAR* Opened)
{
	if (Position >= Order.Num())
	{
		SetNote(Title, Opened);
		return;
	}
	if (!StoryClues.Contains(Instruction))
	{
		SetNote(Title, TEXT("Przy wejściu wisi kartka z kolejnością. Musisz ją odczytać."));
		return;
	}
	if (Order[Position] != Clue)
	{
		Position = 0;
		UGameplayStatics::PlaySound2D(this, Knock, 0.26f, 0.78f);
		SetNote(Title, Reset);
		UE_LOG(LogTemp, Display, TEXT("CareStory: reset %s"), *GateTag.ToString());
		return;
	}

	++Position;
	if (Position == Order.Num())
	{
		OpenStoryGate(GateTag);
		SetNote(Title, Opened);
		return;
	}
	SetNote(Title, Position == 1
		? TEXT("Pierwsze z trzech. Mechanizm odpowiada.")
		: TEXT("Drugie z trzech. Za ścianą coś drgnęło."));
}

void AUndertowCareHome::ReadStory(ECareClue Clue)
{
	switch (Clue)
	{
	case ECareClue::Manifest:
		SetNote(TEXT("Karta zwrotów"),
			TEXT("14:12. Jedną kopertę zostawiono na wózku. Adresat: pokój 31.\n\n"
			     "Przesyłka ze srebrną kreską została odłożona do sortowni. W archiwum sprawdzić, pod jaką literą ją przyjęto."));
		break;
	case ECareClue::ArchiveIndex:
		SetNote(TEXT("Spis przesyłek"),
			TEXT("A — rzeczy z pokoi. B — korespondencja od gości. C — rzeczy do wydania.\n\n"
			     "Srebrna kreska: odłożone na później. Ostatni regał za przeszkloną ścianką."));
		break;
	case ECareClue::WrongFile:
		SetNote(TEXT("Teczka A-31"), TEXT("Dwa swetry i pudełko po okularach. Srebrnej kreski nie ma."));
		return;
	case ECareClue::Parcel:
		if (!StoryClues.Contains(ECareClue::Manifest) || !StoryClues.Contains(ECareClue::ArchiveIndex))
		{
			SetNote(TEXT("Teczka B-31"), TEXT("Na grzbiecie srebrna kreska. Sprawdź kartę przy wózku i spis na biurku, żeby upewnić się, że to ta przesyłka."));
			return;
		}
		SetNote(TEXT("Teczka B-31"),
			TEXT("Koperta jest pusta. Został tylko kwit z nocnej zmiany.\n\n"
			     "„Dzwoniła córka z portierni. Na łącznicy przełożyć przewód z gniazda 3 do gniazda W. W jak weranda. Zapis rozmowy wewnątrz, przy słuchawce.”"));
		break;
	case ECareClue::Switchboard:
		if (!StoryClues.Contains(ECareClue::Parcel))
		{
			SetNote(TEXT("Łącznica"), TEXT("Wtyczka jest wolna, ale nie pamiętasz numeru. W archiwum leżą kwity nocnej zmiany."));
			return;
		}
		UGameplayStatics::PlaySound2D(this, Knock, 0.28f, 1.28f);
		SetNote(TEXT("Łącznica"), TEXT("Wtyczka zatrzaskuje się w gnieździe W. Z drugiego pokoju dobiega jeden dzwonek."));
		break;
	case ECareClue::CallDesk:
		if (!StoryClues.Contains(ECareClue::Switchboard))
		{
			SetNote(TEXT("Telefon"), TEXT("Głucha linia. Przewód prowadzi do łącznicy po drugiej stronie korytarza."));
			return;
		}
		OpenStoryGate(TEXT("UT_Care_GateLaundry"));
		UGameplayStatics::PlaySound2D(this, Radio, 0.14f, 0.9f);
		SetNote(TEXT("14:12"),
			TEXT("— Jestem pod drzwiami. Tato, odłóż słuchawkę, jeśli mnie słyszysz.\n"
			     "Cisza. Potem szczęk zamka.\n\n"
			     "Pod aparatem leży klucz na gumce. Na blaszce wybito: PRALNIA. Wejście jest na placu dostaw, obok zadaszonego wózka."));
		break;
	case ECareClue::PlantDiagram:
		SetNote(TEXT("Instrukcja po zalaniu"),
			TEXT("Najpierw wypuścić starą wodę. Dopiero wtedy wpuścić świeżą. Obieg zamknąć na końcu.\n\n"
			     "Odpływ — przy kracie. Dopływ — za suszarnią. Powrót — obok drzwi do hydroterapii. Gdy układ syknie, zacząć od początku."));
		break;
	case ECareClue::FeedValve:
	case ECareClue::DrainValve:
	case ECareClue::ReturnValve:
		ReadSequence(Clue, MakeArrayView(ValveOrder), ValvePosition, ECareClue::PlantDiagram,
			TEXT("UT_Care_GateTherapy"), TEXT("Instalacja"),
			TEXT("Zawór odbija. Cały układ się opróżnia. Najpierw wypuść starą wodę."),
			TEXT("W rurze przestaje stukać. Zwolniła się zapadka w drzwiach do hydroterapii."));
		return;
	case ECareClue::TreatmentRegister:
		SetNote(TEXT("Zeszyt zabiegów"),
			TEXT("Pokój 31. Hydroterapia odwołana na życzenie pacjenta. Pozostał przy oknie.\n\n"
			     "Przyniesiono granatowy termos. Przełożyć do szafki odpowiadającej numerowi pokoju, skrzydło północne. Nie do szatni gości."));
		break;
	case ECareClue::LockerNotice:
		SetNote(TEXT("Szafki"),
			TEXT("Mosiężne numery są dla mieszkańców. Białe tabliczki należą do gości.\n\n"
			     "Rzeczy należące do mieszkańca można zabrać do oszklonego ogrodu. Klucz w środku, przypięty do niebieskiej tasiemki."));
		break;
	case ECareClue::WrongLocker:
		SetNote(TEXT("Szafka gości"), TEXT("W środku wisi za duży płaszcz. Pod podszewką zaszeleścił paragon, ale szafka jest pusta."));
		return;
	case ECareClue::Locker31:
		if (!StoryClues.Contains(ECareClue::TreatmentRegister) || !StoryClues.Contains(ECareClue::LockerNotice))
		{
			SetNote(TEXT("Szafka 31"), TEXT("Zamek nie jest zamknięty. Na ławce zostawiono kartę szafek, a za drzwiami leży zeszyt zabiegów."));
			return;
		}
		OpenStoryGate(TEXT("UT_Care_GateGlasshouse"));
		OpenStoryGate(TEXT("UT_Care_GateHydroReturn"));
		SetNote(TEXT("Granatowy termos"),
			TEXT("Na dnie dwie krzywe litery: K.W. Pamiętasz, kiedy je wyrzeźbiłeś. Pod uszczelką jest klucz z niebieską tasiemką.\n\n"
			     "Łącznik przy szafkach prowadzi do korytarza za jadalnią. W ogrodzie omiń zardzewiałą bramę. Do szklarni dojdziesz boczną ścieżką za lewym murem."));
		break;
	case ECareClue::SignalLog:
		SetNote(TEXT("Trzy tony"),
			TEXT("Kiedy byłam mała, dzwoniłam do domu trzy razy: najniżej, najwyżej, a ostatni raz pomiędzy.\n\n"
			     "Tu też założyli takie dzwonki. Na obudowach znajdziesz nazwy tonów. Jeśli melodia się urwała, zacznij od początku.\n\n"
			     "K."));
		break;
	case ECareClue::SignalLow:
	case ECareClue::SignalHigh:
	case ECareClue::SignalMid:
		if (StoryClues.Contains(ECareClue::SignalLog))
		{
			const float Pitch = Clue == ECareClue::SignalLow ? 0.72f : Clue == ECareClue::SignalHigh ? 1.36f : 1.f;
			UGameplayStatics::PlaySound2D(this, Radio, 0.12f, Pitch);
		}
		ReadSequence(Clue, MakeArrayView(SignalOrder), SignalPosition, ECareClue::SignalLog,
			TEXT("UT_Care_GateMemorial"), TEXT("Dzwonki"),
			TEXT("Pochód dźwięków się urwał. Odzywa się szum, jak w odłożonej słuchawce."),
			TEXT("Ostatni ton przechodzi przez szkło. W końcu otwiera się wąskie przejście przy ścianie."));
		return;
	case ECareClue::LastLetter:
		if (SignalPosition != UE_ARRAY_COUNT(SignalOrder)) return;
		OpenStoryGate(TEXT("UT_Care_GateEcho"));
		SetNote(TEXT("Kartka, druga strona"),
			TEXT("Tato, przyszłam. Widziałam cię przez szybę. Trzymałeś oczy zamknięte, więc nie pukałam znowu. "
			     "Zostawiłam termos. Jeśli jutro zapytasz, powiem ci jeszcze raz.\n\n"
			     "Klara\n\n"
			     "Dalej między drzewami widać to samo okno i pusty fotel. Ścieżka skraca drogę do zachodniego skrzydła."));
		break;
	case ECareClue::Lighter:
		if (StoryClues.Contains(Clue)) return;
		HideProp(TEXT("UT_Care_PropLighter"));
		UGameplayStatics::PlaySound2D(this, Knock, 0.18f, 1.9f);
		SetNote(TEXT("Zapalniczka"), TEXT("Metalowa, wytarta od kciuka. Ktoś ją tu zostawił, jakby wiedział, że się obudzisz.\n\nPłomień jest mały. Nie oświetli wiele, ale wystarczy, żeby nie iść po omacku.\n\nF — zapal."));
		break;
	case ECareClue::BreakerKey:
		if (StoryClues.Contains(Clue)) return;
		if (!StoryClues.Contains(ECareClue::Lighter)) { SetNote(TEXT("Donica"), TEXT("Zimna ziemia. Po ciemku niczego tu nie znajdziesz.")); return; }
		HideProp(TEXT("UT_Care_PropKey"));
		SetNote(TEXT("Klucz"), TEXT("Wciśnięty głęboko w ziemię, pod zeschniętymi łodygami. Jakby ktoś chciał zakopać to miejsce razem z nim.\n\nNa przywieszce wytarty napis: ROZDZIELNIA."));
		break;
	case ECareClue::BreakerDoor:
		if (StoryClues.Contains(Clue)) return;
		if (!StoryClues.Contains(ECareClue::BreakerKey))
		{
			UGameplayStatics::PlaySound2D(this, Knock, 0.22f, 0.7f);
			SetNote(TEXT("Drzwi"), TEXT("Zamknięte. Na blaszce: ROZDZIELNIA. Za drzwiami coś cicho brzęczy."));
			return;
		}
		OpenStoryGate(TEXT("UT_Care_GateBreaker"));
		SetNote(TEXT("Rozdzielnia"), TEXT("Klucz obraca się z oporem. Ze środka czuć spaleniznę i wilgoć."));
		break;
	case ECareClue::Breaker:
		if (!StoryClues.Contains(ECareClue::BreakerDoor)) return;
		if (!StoryClues.Contains(ECareClue::Fluid)) { SetNote(TEXT("Rozdzielnica"), TEXT("Styki pokrywa gruba warstwa rdzy. Prąd tędy nie przejdzie.")); return; }
		if (!bCablesFixed && !bPower) { bCableMenu = true; return; }
		if (bPower) { SetNote(TEXT("Dźwignia"), TEXT("Podniesiona. Więcej prądu tu nie ma.")); return; }
		UGameplayStatics::PlaySound2D(this, Knock, 0.5f, 0.55f);
		RestorePower();
		SetNote(TEXT("Dźwignia"), TEXT("Trzask. Gdzieś daleko coś buczy i się zacina. Tylko część lamp się zapaliła, i to nie na długo.\n\nGdzieś w budynku musi być coś jaśniejszego niż zapalniczka."));
		break;
	case ECareClue::Lamp:
		if (StoryClues.Contains(Clue) || !StoryClues.Contains(ECareClue::ClosetDoor)) return;
		HideProp(TEXT("UT_Care_PropLamp"));
		StartTask(1, 2.8f);
		SetNote(TEXT("Lampa naftowa"), TEXT("Obok stoi puszka nafty. Dolewasz do zbiornika. Knot łapie płomień od zapalniczki i świeci jaśniej niż ona."));
		break;
	case ECareClue::Fluid:
		if (StoryClues.Contains(Clue)) return;
		if (!StoryClues.Contains(ECareClue::BreakerDoor)) return;
		HideProp(TEXT("UT_Care_PropFluid"));
		StartTask(1, 3.2f);
		UGameplayStatics::PlaySound2D(this, Knock, 0.15f, 0.5f);
		break;
	case ECareClue::Piano:
		if (bPianoPlayed) { SetNote(TEXT("Pianino"), TEXT("Klawisze są zimne. Melodia wciąż dźwięczy ci w głowie.")); return; }
		bPianoPlayed = true;
		if (RadioSong) RadioSong->SetVolumeMultiplier(0.f);
		if (Rain) Rain->SetVolumeMultiplier(0.05f);
		UGameplayStatics::PlaySound2D(this, LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Ambience/S_CareHome_Piano.S_CareHome_Piano")), 0.85f);
		break;
	case ECareClue::ClosetKey:
		if (StoryClues.Contains(Clue)) return;
		HideProp(TEXT("UT_Care_PropClosetKey"));
		SetNote(TEXT("Klucz na haczyku"), TEXT("Mały, mosiężny. Na przywieszce ktoś napisał ołówkiem: SCHOWEK."));
		break;
	case ECareClue::ClosetDoor:
		if (StoryClues.Contains(Clue)) return;
		if (!StoryClues.Contains(ECareClue::ClosetKey)) { UGameplayStatics::PlaySound2D(this, Knock, 0.2f, 0.9f); SetNote(TEXT("Schowek"), TEXT("Zamknięty na klucz. Gdzieś w tym pokoju musiał wisieć.")); return; }
		OpenStoryGate(TEXT("UT_Care_GateCloset"));
		SetNote(TEXT("Schowek"), TEXT("Drzwi ustępują z trzaskiem. W środku gruz, miotła, butelki. Na półce stoi lampa naftowa."));
		break;
	default:
		return;
	}

	const bool bFirstRead = !StoryClues.Contains(Clue);
	StoryClues.Add(Clue);
	if (bFirstRead)
	{
		Pressure = FMath::Min(0.98f, Pressure + 0.025f);
		StoryBeat();
		UE_LOG(LogTemp, Display, TEXT("CareStory: read %d"), static_cast<int32>(Clue));
	}
}
