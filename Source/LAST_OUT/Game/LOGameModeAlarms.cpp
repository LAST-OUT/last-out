// LAST OUT - building alarms: a bell where it rings, and an alert for the players who can hear it.
#include "Game/LOGameMode.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Player/LOPlayerController.h"
#include "TimerManager.h"
#include "World/LOGuard.h"
#include "World/LOWorldActors.h"

/** Players this close hear a local alarm. */
static constexpr double AlarmHearing = 6000.0;

void ALOGameMode::SoundAlarm(AActor* Source, const FText& Title, const FVector& Location, bool bServerWide, float RingSeconds, bool bBell)
{
	if (!Source)
	{
		return;
	}
	FLORinging& Ring = RingingAlarms.FindOrAdd(Source);
	if (!Ring.Id.IsValid())
	{
		Ring.Id = FGuid::NewGuid();
	}
	Ring.bServerWide = Ring.bServerWide || bServerWide;
	if (bBell)
	{
		ALOAlarmBell* Bell = Cast<ALOAlarmBell>(Ring.Bell.Get());
		if (!Bell)
		{
			const FTransform At(Location);
			Bell = GetWorld()->SpawnActorDeferred<ALOAlarmBell>(ALOAlarmBell::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Bell->bMajor = Ring.bServerWide;
			Bell->bAlwaysRelevant = Ring.bServerWide;
			Bell->FinishSpawning(At);
			Ring.Bell = Bell;
		}
		Bell->SetLifeSpan(RingSeconds > 0.f ? RingSeconds : 0.f);
	}
	FLOAlarm Alarm;
	Alarm.Id = Ring.Id;
	Alarm.Title = Title;
	Alarm.Place = ULOGameSettings::FindZone(ALOZoneVolume::GetZoneAt(GetWorld(), Location)).DisplayName;
	Alarm.Location = Location;
	Alarm.bServerWide = Ring.bServerWide;
	Alarm.Seconds = RingSeconds;
	int32 Heard = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ALOPlayerController* PC = Cast<ALOPlayerController>(It->Get());
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (PC && (Alarm.bServerWide || (Pawn && FVector::Dist(Pawn->GetActorLocation(), Location) < AlarmHearing)))
		{
			PC->ClientAlarm(Alarm);
			++Heard;
		}
	}
	// Forget it once it has run out, so the next one is a new alarm.
	GetWorldTimerManager().ClearTimer(Ring.Timer);
	if (RingSeconds > 0.f)
	{
		const TWeakObjectPtr<AActor> Key(Source);
		GetWorldTimerManager().SetTimer(Ring.Timer, FTimerDelegate::CreateWeakLambda(this, [this, Key]() { RingingAlarms.Remove(Key); }), RingSeconds, false);
	}
	UE_LOG(LogLastOut, Log, TEXT("ALARM %s at %s (%s, %d heard)"), *Title.ToString(), *Alarm.Place.ToString(), Alarm.bServerWide ? TEXT("server") : TEXT("local"), Heard);
}

void ALOGameMode::ClearAlarm(AActor* Source)
{
	FLORinging Ring;
	if (!RingingAlarms.RemoveAndCopyValue(Source, Ring))
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(Ring.Timer);
	if (AActor* Bell = Ring.Bell.Get())
	{
		Bell->Destroy();
	}
	FLOAlarm Alarm;
	Alarm.Id = Ring.Id;
	Alarm.bClear = true;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ALOPlayerController* PC = Cast<ALOPlayerController>(It->Get()))
		{
			PC->ClientAlarm(Alarm);
		}
	}
}
