#include "Game/LOGameMode.h"

#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/CoreDelegates.h"
#include "Net/LOStateClient.h"
#include "Net/LOStateService.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOBody.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "Profile/LOSocial.h"
#include "TimerManager.h"
#include "UI/LOHUD.h"
#include "World/LOBase.h"
#include "World/LORoadblock.h"
#include "World/LOCashPile.h"
#include "World/LOInfra.h"
#include "World/LOSecurity.h"
#include "World/LOVehicle.h"
#include "World/LOSafeArea.h"
#include "World/LOWorldActors.h"

#define LOCTEXT_NAMESPACE "LastOut"

void ALOGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOGameState, InstanceId);
}

ALOGameMode::ALOGameMode()
{
	GameStateClass = ALOGameState::StaticClass();
	PlayerStateClass = ALOPlayerState::StaticClass();
	PlayerControllerClass = ALOPlayerController::StaticClass();
	DefaultPawnClass = ALOCharacter::StaticClass();
	HUDClass = ALOHUD::StaticClass();
	ContainerClass = ALOLootContainer::StaticClass();
}

// ---------------------------------------------------------------- Sessions

void ALOGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	InstanceId = FGuid::NewGuid();
	FreshInstanceAddress = ULOGameSettings::Get().FreshInstanceAddress;
	FParse::Value(FCommandLine::Get(), TEXT("LOFreshInstance="), FreshInstanceAddress);
	FParse::Value(FCommandLine::Get(), TEXT("LOSelf="), SelfAddress);
	FParse::Value(FCommandLine::Get(), TEXT("LOWorld="), WorldName);
	FParse::Value(FCommandLine::Get(), TEXT("LOInstanceId="), StateId);
	if (MapName.Contains(TEXT("Outskirts")) && GetNetMode() != NM_Client)
	{
		// Runs before the map's actors begin play, so plots find their records.
		GetGameInstance()->GetSubsystem<ULOWorldSubsystem>()->Open(WorldName.IsEmpty() ? TEXT("Local") : WorldName);
	}
	ShiftSeconds = ULOGameSettings::Get().ShiftSeconds;
	FParse::Value(FCommandLine::Get(), TEXT("LOShiftSeconds="), ShiftSeconds);
	ShiftSeconds = FMath::Max(10.f, ShiftSeconds);
	CellSeconds = ULOGameSettings::Get().CellSeconds;
	FParse::Value(FCommandLine::Get(), TEXT("LOCellSeconds="), CellSeconds);
	ShiftWarningSeconds = FMath::Min(ULOGameSettings::Get().ShiftWarningSeconds, ShiftSeconds * 0.5f);
	UE_LOG(LogLastOut, Log, TEXT("INSTANCE %s fresh='%s'"), *InstanceId.ToString(), *FreshInstanceAddress);
}

void ALOGameMode::InitGameState()
{
	Super::InitGameState();
	GetGameState<ALOGameState>()->InstanceId = InstanceId;
}

void ALOGameMode::BeginPlay()
{
	Super::BeginPlay();
	GetWorldTimerManager().SetTimer(SecondTimer, this, &ALOGameMode::TickSecond, 1.f, true);
	GetGameInstance()->GetSubsystem<ULOProfileSubsystem>()->OnShutdown.AddUObject(this, &ALOGameMode::CloseAllSessions);
	// Sell points move: every server process picks where the Fence sets up today.
	int32 Seed = int32(FPlatformTime::Cycles() ^ GetTypeHash(InstanceId));
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("LOTestHooks")))
	{
		FParse::Value(FCommandLine::Get(), TEXT("LOSellSeed="), Seed);
	}
#endif
	ALOSellSpot::Shuffle(GetWorld(), ULOGameSettings::Get().FenceSpots, Seed);
	// Infrastructure is dealt per world (owner: re-rolled for each server and wipe), so it stays put across restarts.
	int32 InfraSeed = int32(GetTypeHash(WorldName.IsEmpty() ? FString(TEXT("Local")) : WorldName));
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("LOTestHooks")))
	{
		FParse::Value(FCommandLine::Get(), TEXT("LOInfraSeed="), InfraSeed);
	}
#endif
	ALOInfraSite::DealAll(GetWorld(), InfraSeed);
}

FString ALOGameMode::ResolvePlayerKey(const FString& Options)
{
	// TEST IDENTITY: the client names itself. Production must use the authenticated platform id instead.
	return UGameplayStatics::ParseOption(Options, TEXT("PlayerKey"));
}

bool ALOGameMode::IsKeyConnected(const FString& Key) const
{
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
	{
		if (It->HasSession() && It->GetProfile().PlayerKey.Equals(Key, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

void ALOGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	const FString Key = ResolvePlayerKey(Options);
	if (!ErrorMessage.IsEmpty() || Key.IsEmpty())
	{
		return;
	}
	if (IsKeyConnected(Key))
	{
		ErrorMessage = TEXT("Already connected.");
		return;
	}
	// Parties may go a little over the cap so they stay together; nobody else may.
	if (LOState::IsRemote() && StateCap > 0 && GetNumPlayers() >= StateCap + LOMatch::PartySlack)
	{
		ErrorMessage = TEXT("This copy is full.");
		return;
	}
	GetGameInstance()->GetSubsystem<ULOProfileSubsystem>()->CanOpenSession(Key, InstanceId, ErrorMessage);
}

FString ALOGameMode::InitNewPlayer(APlayerController* NewPlayer, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	FString Error = Super::InitNewPlayer(NewPlayer, UniqueId, Options, Portal);
	if (!Error.IsEmpty())
	{
		return Error;
	}
	FString Key = ResolvePlayerKey(Options);
	if (Key.IsEmpty())
	{
		// Screenshot runs (-LOShots=...) play on a profile of their own, so what the tour hands out never reaches the
		// Guest1 profile a local play test uses.
		Key = FCString::Strifind(FCommandLine::Get(), TEXT("-LOShots=")) ? FString(TEXT("shot_preview")) : FString::Printf(TEXT("Guest%d"), ++GuestCount);
	}
	FLOProfile Profile;
	ULOProfileSubsystem* Profiles = GetGameInstance()->GetSubsystem<ULOProfileSubsystem>();
	// A local player is never refused: the engine treats that as a fatal error. That happens when a failed connection
	// falls back to loading the map on its own while the profile is still leased elsewhere, so play as a guest instead.
	if (NewPlayer->IsLocalController() && (IsKeyConnected(Key) || !Profiles->CanOpenSession(Key, InstanceId, Error)))
	{
		UE_LOG(LogTemp, Warning, TEXT("Local player %s could not open their profile (%s); playing as a guest."), *Key, *Error);
		Error.Reset();
		Key = FString::Printf(TEXT("Guest%d"), ++GuestCount);
	}
	if (IsKeyConnected(Key))
	{
		return TEXT("Already connected.");
	}
	if (!Profiles->OpenSession(Key, InstanceId, Profile, Error))
	{
		return Error;
	}
	if (!NewPlayer->IsLocalController() && !WorldName.IsEmpty() && !Profile.HomeWorld.IsEmpty() && Profile.HomeWorld != WorldName)
	{
		const FString Home = Profile.HomeWorld;
		Profiles->CloseSession(Profile, InstanceId);
		return FString::Printf(TEXT("Your character lives on %s."), *Home);
	}
	if (Profile.HomeWorld.IsEmpty())
	{
		Profile.HomeWorld = WorldName;
	}
	if (UGameplayStatics::HasOption(Options, TEXT("Body")))
	{
		Profile.Body = FMath::Clamp(UGameplayStatics::GetIntOption(Options, TEXT("Body"), 0), 0, 1);
		Profile.Skin = FMath::Clamp(UGameplayStatics::GetIntOption(Options, TEXT("Skin"), 0), 0, 5);
		Profile.Mark = FMath::Clamp(UGameplayStatics::GetIntOption(Options, TEXT("Mark"), 0), 0, 4);
		Profile.Style = FLOStyle::Unpack(UGameplayStatics::GetIntOption(Options, TEXT("Style"), 0)).Pack();
	}
	// The tattoo picked at the end of the intake cutscene, sent by the front end; given once.
	if (LOBoard::GiveIntakeTattoo(Profile, FName(*UGameplayStatics::ParseOption(Options, TEXT("Tattoo")))))
	{
		UE_LOG(LogLastOut, Log, TEXT("TATTOO %s picked %s"), *Key, *Profile.IntakeTattoo.ToString());
	}
	ALOPlayerState* PS = NewPlayer->GetPlayerState<ALOPlayerState>();
	FGuid Ticket;
	FGuid::Parse(UGameplayStatics::ParseOption(Options, TEXT("Ticket")), Ticket);
	const bool bReturning = Ticket.IsValid() && Ticket == Profile.TravelTicket && Profile.LastExtractionInstance != InstanceId;
	PS->AdoptProfile(MoveTemp(Profile));
	PS->SetPlayerName(Key);
	PS->bReturnedAsSettler = bReturning;
	PS->Commit([](FLOProfile& P, FLOInventoryData&) { P.TravelTicket.Invalidate(); return true; }, Error, true);
	UE_LOG(LogLastOut, Log, TEXT("LOGIN %s returned=%d items=%d currency=%lld"), *Key, bReturning, PS->Inventory.Items.Num(), PS->Currency);
	return FString();
}

void ALOGameMode::Logout(AController* Exiting)
{
	if (ALOPlayerState* PS = Exiting->GetPlayerState<ALOPlayerState>())
	{
		if (PS->HasSession())
		{
			// Leaving never secures anything: contested loot stays behind in the world.
			const bool bDropSecured = PS->PlayerRole == ELOPlayerRole::Raider && ULOGameSettings::FindZone(PS->ZoneId).bDisconnectDropsSecured;
			DropCarried(PS, bDropSecured, PS->LastPawnLocation);
			ResolveIncident(PS);
			PS->CloseSession();
			UE_LOG(LogLastOut, Log, TEXT("LOGOUT %s"), *PS->GetPlayerName());
		}
	}
	Super::Logout(Exiting);
}

/** Server shutdown: release every profile. Secured goods are kept, contested loot is never in a profile. */
void ALOGameMode::CloseAllSessions()
{
	ULOProfileSubsystem* Profiles = GetGameInstance() ? GetGameInstance()->GetSubsystem<ULOProfileSubsystem>() : nullptr;
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
	{
		const bool bClosed = It->CloseSession(Profiles);
		UE_LOG(LogLastOut, Log, TEXT("SHUTDOWN %s closed=%d"), *It->GetPlayerName(), bClosed);
	}
}

// ---------------------------------------------------------------- State service

void ALOGameMode::RegisterWithState()
{
	if (bStateCallInFlight || SelfAddress.IsEmpty())
	{
		return;
	}
	bStateCallInFlight = true;
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("location"), LOState::Location());
	Body->SetStringField(TEXT("address"), SelfAddress);
	Body->SetStringField(TEXT("id"), StateId);
	LOState::CallAsync(LOState::Address(), TEXT("/instance/register"), Body, [WeakThis = TWeakObjectPtr<ALOGameMode>(this)](TSharedPtr<FJsonObject> Reply)
	{
		ALOGameMode* This = WeakThis.Get();
		if (!This)
		{
			return;
		}
		This->bStateCallInFlight = false;
		bool bOk = false;
		if (Reply.IsValid() && Reply->TryGetBoolField(TEXT("ok"), bOk) && bOk)
		{
			This->StateId = Reply->GetStringField(TEXT("id"));
			This->StateCap = int32(Reply->GetNumberField(TEXT("cap")));
			This->bStateRegistered = true;
			UE_LOG(LogLastOut, Log, TEXT("STATE registered %s as %s cap=%d"), *LOState::Location(), *This->StateId, This->StateCap);
		}
	});
}

void ALOGameMode::BeatState()
{
	if (bStateCallInFlight)
	{
		return;
	}
	bStateCallInFlight = true;
	TArray<TSharedPtr<FJsonValue>> Players;
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
	{
		if (It->HasSession())
		{
			Players.Add(MakeShared<FJsonValueString>(It->GetProfile().PlayerKey));
		}
	}
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("id"), StateId);
	Body->SetArrayField(TEXT("players"), Players);
	LOState::CallAsync(LOState::Address(), TEXT("/instance/beat"), Body, [WeakThis = TWeakObjectPtr<ALOGameMode>(this)](TSharedPtr<FJsonObject> Reply)
	{
		ALOGameMode* This = WeakThis.Get();
		if (!This || !Reply.IsValid())
		{
			if (This)
			{
				This->bStateCallInFlight = false;
			}
			return;
		}
		This->bStateCallInFlight = false;
		bool bFlag = false;
		if (Reply->TryGetBoolField(TEXT("register"), bFlag) && bFlag)
		{
			This->bStateRegistered = false;
		}
		else if (Reply->TryGetBoolField(TEXT("stop"), bFlag) && bFlag)
		{
			// The State closes empty copies it no longer needs.
			UE_LOG(LogLastOut, Log, TEXT("STATE stop requested, closing"));
			This->CloseAllSessions();
			FPlatformMisc::RequestExit(false, TEXT("LOState"));
		}
	});
}

void ALOGameMode::TravelViaState(TWeakObjectPtr<ALOPlayerController> WeakPC, FString Location, TArray<FString> Avoid, bool bReturning, bool bBackHere, int32 Attempt)
{
	ALOPlayerController* PC = WeakPC.Get();
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}
	const FString Key = PS->GetProfile().PlayerKey;
	if (Attempt == 0)
	{
		if (StateTravelling.Contains(Key))
		{
			return;
		}
		StateTravelling.Add(Key);
	}
	TArray<TSharedPtr<FJsonValue>> AvoidList;
	for (const FString& One : Avoid)
	{
		if (!One.IsEmpty())
		{
			AvoidList.Add(MakeShared<FJsonValueString>(One));
		}
	}
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("key"), Key);
	Body->SetStringField(TEXT("location"), Location);
	Body->SetArrayField(TEXT("avoid"), AvoidList);
	LOState::CallAsync(LOState::Address(), TEXT("/travel"), Body, [WeakThis = TWeakObjectPtr<ALOGameMode>(this), WeakPC, Location, Avoid, bReturning, bBackHere, Attempt, Key](TSharedPtr<FJsonObject> Reply)
	{
		ALOGameMode* This = WeakThis.Get();
		ALOPlayerController* PC = WeakPC.Get();
		ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
		if (!This)
		{
			return;
		}
		if (!PS || !PS->HasSession())
		{
			This->StateTravelling.Remove(Key);
			return;
		}
		bool bOk = false;
		bool bStarting = false;
		FString Address;
		if (Reply.IsValid())
		{
			Reply->TryGetBoolField(TEXT("ok"), bOk);
			Reply->TryGetBoolField(TEXT("starting"), bStarting);
			Reply->TryGetStringField(TEXT("address"), Address);
		}
		// Contested goods never leave except through extraction, even if they were picked up while waiting.
		if (!bReturning && PS->Inventory.CountContested() > 0)
		{
			This->StateTravelling.Remove(Key);
			return;
		}
		if (bOk && !Address.IsEmpty())
		{
			This->StateTravelling.Remove(Key);
			This->Handoff(PC, Address, bReturning);
			return;
		}
		if (bStarting && Attempt < 45)
		{
			if (Attempt == 0)
			{
				PC->ClientNotify(LOCTEXT("Opening", "Opening another copy. One moment."));
			}
			FTimerHandle Retry;
			This->GetWorldTimerManager().SetTimer(Retry, FTimerDelegate::CreateWeakLambda(This, [This, WeakPC, Location, Avoid, bReturning, bBackHere, Attempt]()
			{
				This->TravelViaState(WeakPC, Location, Avoid, bReturning, bBackHere, Attempt + 1);
			}), 2.f, false);
			return;
		}
		This->StateTravelling.Remove(Key);
		if (bBackHere)
		{
			// Never leave the player stuck on the map screen.
			PS->bShiftOver = false;
			PS->ForceNetUpdate();
			This->RestartPlayer(PC);
			PC->ClientOpenPage(uint8(ELOMenuPage::None));
			return;
		}
		FString Error;
		if (Reply.IsValid())
		{
			Reply->TryGetStringField(TEXT("error"), Error);
		}
		PC->ClientNotify(Error.IsEmpty() ? LOCTEXT("StateDown", "Travel is unavailable right now. Try again shortly.") : FText::FromString(Error));
	});
}

void ALOGameMode::TickSecond()
{
	++Seconds;
	if (LOState::IsRemote() && Seconds % 2 == 0)
	{
		bStateRegistered ? BeatState() : RegisterWithState();
	}
	ULOSocialSubsystem* Groups = GetGameInstance()->GetSubsystem<ULOSocialSubsystem>();
	Groups->Refresh();
	TickWorld();
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
	{
		ALOPlayerState* PS = *It;
		if (PS->HasSession())
		{
			PS->ApplySocial(Groups->Get());
		}
		TickShift(PS);
		TickHeat(PS);
		TickCell(PS);
		if (PS->bIncidentActive && PS->IncidentExpiry > 0.0 && GetWorld()->GetTimeSeconds() > PS->IncidentExpiry && PS->Inventory.CountContested() == 0)
		{
			ResolveIncident(PS);
			PS->TrySettleRole();
		}
		if (Seconds % 15 == 0)
		{
			PS->RenewLease();
		}
	}
}

AActor* ALOGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// Everyone enters as a Settler. BLUEFOR respawn at their forward base.
	const ALOPlayerState* PS = Player ? Player->GetPlayerState<ALOPlayerState>() : nullptr;
	const FName Wanted = PS && PS->PlayerRole == ELOPlayerRole::Bluefor ? TEXT("Bluefor") : TEXT("Settler");
	// Scripted tests walk fixed routes from the original starts, so they skip the hub starts unless asked.
	bool bSkipHubStarts = false;
#if !UE_BUILD_SHIPPING
	bSkipHubStarts = FParse::Param(FCommandLine::Get(), TEXT("LOTestHooks")) && !FParse::Param(FCommandLine::Get(), TEXT("LOHubStarts"));
#endif
	TArray<APlayerStart*> Matches, HubMatches, SafeMatches;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag == Wanted)
		{
			const bool bHub = It->ActorHasTag(TEXT("HubStart")) || It->ActorHasTag(TEXT("LO_Hubs2")) || It->ActorHasTag(TEXT("SafeStart"));
			(bSkipHubStarts && bHub ? HubMatches : Matches).Add(*It);
			if (!bSkipHubStarts && It->ActorHasTag(TEXT("SafeStart")))
			{
				SafeMatches.Add(*It);
			}
		}
	}
	// Settlers arrive in the safe area (FOB Bravo's North Plaza) wherever else the map has starts.
	if (!SafeMatches.IsEmpty())
	{
		Matches = MoveTemp(SafeMatches);
	}
	if (Matches.IsEmpty())
	{
		Matches = MoveTemp(HubMatches);
	}
	if (Matches.IsEmpty())
	{
		return Super::ChoosePlayerStart_Implementation(Player);
	}
	return Matches[FMath::RandRange(0, Matches.Num() - 1)];
}

bool ALOGameMode::PlayerCanRestart_Implementation(APlayerController* Player)
{
	const ALOPlayerState* PS = Player ? Player->GetPlayerState<ALOPlayerState>() : nullptr;
	return PS && PS->HasSession() && !PS->bExtracted && !PS->bShiftOver && Super::PlayerCanRestart_Implementation(Player);
}

// ---------------------------------------------------------------- Roles

void ALOGameMode::RequestMask(ALOPlayerController* PC, bool bWantMask)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	if (!PS || !Character || Character->IsDead() || Character->IsDown() || PS->CellSeconds > 0)
	{
		return;
	}
	if (PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		PC->ClientNotify(LOCTEXT("MaskDuty", "Go off duty before putting on a mask."));
	}
	else if (bWantMask)
	{
		if (!ULOGameSettings::FindZone(PS->ZoneId).bAllowMaskUp)
		{
			PC->ClientNotify(LOCTEXT("MaskZone", "You cannot mask up here."));
			return;
		}
		if (PS->MaskReadyTime > 0.0)
		{
			PS->MaskReadyTime = 0.0; // Second press: never mind.
			return;
		}
		const float Delay = FMath::Max(0.05f, ULOGameSettings::Get().MaskSeconds);
		PS->MaskReadyTime = GetWorld()->GetTimeSeconds() + Delay;
		PS->ForceNetUpdate();
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &ALOGameMode::FinishMask, TWeakObjectPtr<ALOPlayerController>(PC)), Delay, false);
	}
	else if (PS->PlayerRole == ELOPlayerRole::Raider)
	{
		PS->SetRole(ELOPlayerRole::Raider, false);
		PS->TrySettleRole();
		if (PS->PlayerRole == ELOPlayerRole::Raider)
		{
			PC->ClientNotify(LOCTEXT("MaskHot", "Mask off, but you are still hot. Extract to clear it."));
		}
	}
}

void ALOGameMode::FinishMask(TWeakObjectPtr<ALOPlayerController> PC)
{
	ALOPlayerState* PS = PC.IsValid() ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || PS->MaskReadyTime <= 0.0 || GetWorld()->GetTimeSeconds() < PS->MaskReadyTime - 0.05)
	{
		return; // Cancelled, or an older timer.
	}
	PS->MaskReadyTime = 0.0;
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	if (Character && !Character->IsDead() && PS->CellSeconds <= 0 && PS->PlayerRole != ELOPlayerRole::Bluefor && ULOGameSettings::FindZone(PS->ZoneId).bAllowMaskUp)
	{
		PS->SetRole(ELOPlayerRole::Raider, true);
	}
	PS->ForceNetUpdate();
}

void ALOGameMode::AddHeat(ALOPlayerState* PS, float Amount)
{
	if (PS && PS->PlayerRole == ELOPlayerRole::Raider)
	{
		PS->Heat = FMath::Clamp(PS->Heat + Amount, 0.f, ULOGameSettings::Get().MaxHeat);
		PS->HeatHoldUntil = GetWorld()->GetTimeSeconds() + ULOGameSettings::Get().HeatHoldSeconds;
		PS->ForceNetUpdate();
	}
}

void ALOGameMode::TickHeat(ALOPlayerState* PS)
{
	const ULOGameSettings& Settings = ULOGameSettings::Get();
	if (PS->Heat <= 0.f)
	{
		return;
	}
	if (PS->PlayerRole != ELOPlayerRole::Raider)
	{
		PS->Heat = 0.f;
		return;
	}
	if (PS->Heat >= Settings.TrackHeat && PS->bIncidentActive && Seconds % 5 == 0)
	{
		if (FLORaidAlert* Alert = ActiveAlerts.Find(PS->IncidentId))
		{
			Alert->Type = ELORaidAlertType::Tracked;
			Alert->Location = PS->LastPawnLocation;
			SendAlert(*Alert);
		}
	}
	// Carrying hot goods keeps you hot.
	if (GetWorld()->GetTimeSeconds() > PS->HeatHoldUntil && PS->Inventory.CountContested() == 0)
	{
		PS->Heat = FMath::Max(0.f, PS->Heat - Settings.HeatLossPerSecond);
	}
}

void ALOGameMode::ReportSighting(ALOPlayerState* PS, const FVector& Location)
{
	AddHeat(PS, 0.5f);
	FLORaidAlert Alert;
	Alert.IncidentId = FGuid::NewGuid();
	Alert.Type = ELORaidAlertType::Sighting;
	Alert.ObjectiveName = LOCTEXT("Sighting", "Mask on camera");
	Alert.Location = Location;
	SendAlert(Alert);
	UE_LOG(LogLastOut, Log, TEXT("CAMERA saw %s heat=%.1f"), *PS->GetPlayerName(), PS->Heat);
	Alert.Type = ELORaidAlertType::Resolved;
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, Alert]() { SendAlert(Alert); }), 20.f, false);
}

void ALOGameMode::Fence(ALOPlayerController* PC, const FGuid& SaleId)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || !PS->bMaskOn || !IsAt(PC, ALOFence::StaticClass()))
	{
		return;
	}
	const ULOGameSettings& Settings = ULOGameSettings::Get();
	const float Rate = Settings.FenceRate + Settings.FenceHeatBonus * FMath::FloorToFloat(PS->Heat);
	int64 Payout = 0;
	FString Error;
	bool bRepeat = false;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv) { return LOSettlement::Fence(P, Inv, SaleId, Rate, Settings.BaseGridSize, Payout, Error, false, &bRepeat); }, Error);
	UE_LOG(LogLastOut, Log, TEXT("FENCE %s ok=%d rate=%.2f payout=%lld"), *PS->GetPlayerName(), bOk, Rate, Payout);
	if (bOk && !bRepeat)
	{
		// Every sale pays out in cash on the ground that has to be picked up.
		if (ALOCharacter* Seller = PC->GetPawn<ALOCharacter>())
		{
			ALOCashPile::Drop(Seller, Payout);
		}
		AddHeat(PS, 0.5f);
		ScheduleIncidentEnd(PS);
	}
	PC->ClientSaleResult(SaleId, bOk, bOk ? Payout : 0, FText::FromString(Error));
}

void ALOGameMode::Smuggle(ALOPlayerController* PC, const FGuid& SaleId)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	ALOCharacter* Seller = PC->GetPawn<ALOCharacter>();
	if (!PS || !Seller || PS->PlayerRole == ELOPlayerRole::Bluefor || !IsAt(PC, ALOSmugglerVan::StaticClass()) || !ALOSmugglerVan::IsResident(GetWorld(), PS))
	{
		PC->ClientSaleResult(SaleId, false, 0, LOCTEXT("VanRefused", "The van only deals with residents, at the van."));
		return;
	}
	const float Rate = ULOGameSettings::Get().SmugglerRate + ALOSmugglerVan::Bonus(GetWorld(), PS);
	int64 Payout = 0;
	bool bRepeat = false;
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv) { return LOSettlement::Smuggle(P, Inv, SaleId, Rate, Payout, Error, &bRepeat); }, Error);
	UE_LOG(LogLastOut, Log, TEXT("SMUGGLE %s ok=%d rate=%.2f payout=%lld"), *PS->GetPlayerName(), bOk, Rate, Payout);
	if (bOk && !bRepeat)
	{
		ALOCashPile::Drop(Seller, Payout);
	}
	PC->ClientSaleResult(SaleId, bOk, bOk ? Payout : 0, FText::FromString(Error));
}

void ALOGameMode::UseItem(ALOPlayerController* PC, const FGuid& ItemId)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	const FLOItemInstance* Item = PS ? PS->Inventory.Find(ItemId) : nullptr;
	if (!Item || !Character || Character->IsDead())
	{
		return;
	}
	const FName Kind = Item->ItemId;
	if (ALORoadblock::IsKit(Kind))
	{
		// Police kit: placed in front of the officer, then gone from the bag.
		FText Reason;
		if (PS->PlayerRole != ELOPlayerRole::Bluefor)
		{
			PC->ClientNotify(LOCTEXT("KitPolice", "Only officers on duty can set up a checkpoint."));
			return;
		}
		FString Error;
		const FGuid Used = ItemId;
		if (!ALORoadblock::Place(Character, Kind, Reason))
		{
			PC->ClientNotify(Reason);
			return;
		}
		PS->Commit([Used](FLOProfile&, FLOInventoryData& Inv)
		{
			FLOItemInstance* One = Inv.Items.FindByPredicate([Used](const FLOItemInstance& I) { return I.InstanceId == Used; });
			if (One && --One->Quantity <= 0)
			{
				Inv.Items.RemoveAll([Used](const FLOItemInstance& I) { return I.InstanceId == Used; });
			}
			return One != nullptr;
		}, Error);
		return;
	}
	// Rations are also a workshop input (three make a Med Kit); eating one in the field heals a little.
	static constexpr float RationHeal = 15.f;
	const bool bHurt = Character->Health < Character->GetMaxHealth();
	const bool bMed = (Kind == TEXT("MedKit") || Kind == TEXT("Rations")) && bHurt;
	auto IsWornOut = [PS](ELOGearSlot Slot)
	{
		const FLOItemInstance* Piece = PS->Inventory.Worn(Slot);
		return Piece && Piece->Charge < ULOGameSettings::FindItem(Piece->ItemId)->Protection;
	};
	const bool bPlate = Kind == TEXT("PlateSet") && (Character->Armor < ULOGameSettings::Get().PlateArmor || IsWornOut(ELOGearSlot::Armor) || IsWornOut(ELOGearSlot::Helmet));
	if (!bMed && !bPlate)
	{
		PC->ClientNotify(LOCTEXT("NoUse", "No use for that right now."));
		return;
	}
	FString Error;
	if (!PS->Commit([&ItemId, bPlate](FLOProfile&, FLOInventoryData& Inv)
	{
		for (const ELOGearSlot Slot : { ELOGearSlot::Armor, ELOGearSlot::Helmet })
		{
			if (FLOItemInstance* Piece = bPlate ? Inv.Worn(Slot) : nullptr)
			{
				Piece->Charge = FMath::Min(ULOGameSettings::FindItem(Piece->ItemId)->Protection, Piece->Charge + (Slot == ELOGearSlot::Armor ? 60 : 20));
			}
		}
		FLOItemInstance* Used = Inv.Items.FindByPredicate([&ItemId](const FLOItemInstance& I) { return I.InstanceId == ItemId; });
		if (Used && --Used->Quantity <= 0)
		{
			Inv.Items.RemoveAll([&ItemId](const FLOItemInstance& I) { return I.InstanceId == ItemId; });
		}
		return Used != nullptr;
	}, Error))
	{
		PC->ClientNotify(FText::FromString(Error));
		return;
	}
	if (bMed)
	{
		Character->Heal(Kind == TEXT("Rations") ? RationHeal : ULOGameSettings::Get().MedKitHeal);
	}
	else
	{
		Character->Armor = ULOGameSettings::Get().PlateArmor;
	}
}

void ALOGameMode::UseDutyTerminal(ALOPlayerController* PC)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	FString Error;
	if (PS->PlayerRole == ELOPlayerRole::Settler)
	{
		if (PS->bIncidentActive || PS->Inventory.CountContested() > 0)
		{
			return;
		}
		// Pay from the last shift comes first.
		if (PS->HasSalary())
		{
			CollectSalary(PC);
			return;
		}
		PC->ClientOpenPage(uint8(ELOMenuPage::Duty));
		return;
	}
	if (PS->PlayerRole != ELOPlayerRole::Bluefor)
	{
		return;
	}
	if (PS->Inventory.CountContested() > 0)
	{
		HandIn(PC, false);
		return;
	}
	EndShift(PC);
}

void ALOGameMode::Social(ALOPlayerController* PC, uint8 Action, const FString& Target, const FString& Extra)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || !PS->HasSession() || Action > uint8(ELOSocialAction::Decline) || Target.Len() > 64 || Extra.Len() > 16)
	{
		return;
	}
	const ELOSocialAction Wanted = ELOSocialAction(Action);
	const bool bCreate = Wanted == ELOSocialAction::ClanCreate;
	const int32 Price = FMath::Max(0, ULOGameSettings::Get().ClanPrice);
	FString Error;
	auto Pay = [&](int64 Amount, bool bForce)
	{
		return PS->Commit([&](FLOProfile& P, FLOInventoryData&)
		{
			if (P.Currency + Amount < 0)
			{
				Error = TEXT("Not enough scrip.");
				return false;
			}
			P.Currency += Amount;
			FLOTransaction& Record = P.Ledger.AddDefaulted_GetRef();
			Record.Id = FGuid::NewGuid();
			Record.Kind = TEXT("Clan");
			Record.Amount = Amount;
			return true;
		}, Error, bForce);
	};
	ULOSocialSubsystem* Groups = GetGameInstance()->GetSubsystem<ULOSocialSubsystem>();
	bool bOk = !bCreate || Pay(-Price, false);
	if (bOk)
	{
		bOk = Groups->Change([&](FLOSocialData& Data, FString& OutError)
		{
			return LOSocial::Apply(Data, Wanted, PS->GetProfile().PlayerKey, Target, Extra, FDateTime::UtcNow(), OutError);
		}, Error);
		if (!bOk && bCreate)
		{
			Pay(Price, true);
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("SOCIAL %s action=%d target=%s ok=%d %s"), *PS->GetPlayerName(), Action, *Target, bOk, *Error);
	if (!bOk)
	{
		PC->ClientNotify(FText::FromString(Error));
		return;
	}
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
	{
		if (It->HasSession())
		{
			It->ApplySocial(Groups->Get());
			It->ForceNetUpdate();
		}
	}
}

static void IssueGear(FLOInventoryData& Inv)
{
	for (const FName ItemId : ULOGameSettings::Get().BlueforIssue)
	{
		FLOItemInstance Item = FLOItemInstance::Make(ItemId, 1, false);
		Item.bFactionIssue = true;
		Inv.TryAdd(Item);
	}
}

void ALOGameMode::GoOnDuty(ALOPlayerController* PC, int32 Rank)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || !PS->IsProtectedSettler() || PS->HasSalary() || PS->Inventory.CountContested() > 0 || !IsAt(PC, ALODutyTerminal::StaticClass()))
	{
		return;
	}
	if (!ULOGameSettings::Get().BlueforRanks.IsValidIndex(Rank) || (Rank > 0 && PS->GetProfile().GetTickets(Rank) <= 0))
	{
		PC->ClientNotify(LOCTEXT("NoTicket", "You need a ticket for that rank."));
		return;
	}
	int32 Deployed = 0;
	FString Error;
	if (!PS->Commit([&Deployed, Rank](FLOProfile& P, FLOInventoryData& Inv)
	{
		Deployed = LOSettlement::UseTicket(P, Rank);
		LOSettlement::StowPersonal(P, Inv, ULOGameSettings::Get().BaseGridSize);
		IssueGear(Inv);
		return true;
	}, Error))
	{
		PC->ClientNotify(FText::FromString(Error));
		return;
	}
	PS->RankIndex = Deployed;
	PS->ShiftEndTime = GetWorld()->GetTimeSeconds() + ShiftSeconds;
	PS->bShiftWarned = false;
	PS->SetRole(ELOPlayerRole::Bluefor, false);
	if (ALOCharacter* Character = PC->GetPawn<ALOCharacter>())
	{
		Character->Heal(Character->GetMaxHealth());
	}
	PC->ClientOpenPage(uint8(ELOMenuPage::None));
	PC->ClientNotify(FText::Format(LOCTEXT("OnDuty", "On duty as {0}. Your own gear is locked away until the shift ends."), ULOGameSettings::GetRank(Deployed).DisplayName));
	for (const TPair<FGuid, FLORaidAlert>& Pair : ActiveAlerts)
	{
		PC->ClientRaidAlert(Pair.Value);
	}
}

void ALOGameMode::BuyTicket(ALOPlayerController* PC, int32 Rank)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || Rank <= 0 || !ULOGameSettings::Get().BlueforRanks.IsValidIndex(Rank) || !PS->IsProtectedSettler() || !IsAt(PC, ALODutyTerminal::StaticClass()))
	{
		return;
	}
	FString Error;
	const bool bOk = PS->Commit([&Error, Rank](FLOProfile& P, FLOInventoryData&)
	{
		const int32 Price = FMath::Max(0, ULOGameSettings::GetRank(Rank).TicketPrice);
		if (P.Currency < Price)
		{
			Error = TEXT("Not enough scrip.");
			return false;
		}
		P.Currency -= Price;
		LOSettlement::AddTicket(P, Rank);
		FLOTransaction& Record = P.Ledger.AddDefaulted_GetRef();
		Record.Id = FGuid::NewGuid();
		Record.Kind = TEXT("Ticket");
		Record.Amount = -Price;
		return true;
	}, Error);
	PC->ClientNotify(bOk ? FText::Format(LOCTEXT("Ticket", "{0} ticket bought."), ULOGameSettings::GetRank(Rank).DisplayName) : FText::FromString(Error));
}

TArray<ALOPlayerState*> ALOGameMode::GetOtherOfficers(const ALOPlayerState* PS) const
{
	TArray<ALOPlayerState*> Others;
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
	{
		if (*It != PS && It->PlayerRole == ELOPlayerRole::Bluefor && It->HasSession())
		{
			Others.Add(*It);
		}
	}
	return Others;
}

void ALOGameMode::Arrest(ALOPlayerController* Officer, ALOCharacter* Suspect)
{
	ALOPlayerState* PS = Officer->GetPlayerState<ALOPlayerState>();
	ALOPlayerState* Taken = Suspect ? Suspect->GetPlayerState<ALOPlayerState>() : nullptr;
	AController* SuspectController = Suspect ? Suspect->GetController() : nullptr;
	if (!PS || !Taken || !SuspectController || Suspect->IsDead())
	{
		return;
	}
	// Taken from the suspect first: a failure in between loses goods rather than duplicating them.
	TArray<FLOItemInstance> Evidence = TakeCarried(Taken, LosesSecured(Taken));
	const int32 Count = Evidence.Num();
	const TArray<ALOPlayerState*> Others = GetOtherOfficers(PS);
	const ULOGameSettings& Settings = ULOGameSettings::Get();
	int64 Share = 0;
	FString Error;
	PS->Commit([&](FLOProfile& P, FLOInventoryData&)
	{
		LOSettlement::LogEvidence(P, Evidence, Settings.RecoveryBountyRate, Others.Num() + 1, Settings.SalaryLootChance, Share);
		return true;
	}, Error, true);
	PayShares(Others, Share);
	// A criminal's cash in hand is part of the evidence. Laundered money in the bank is out of reach.
	int64 Seized = 0;
	if (Taken->PlayerRole == ELOPlayerRole::Raider)
	{
		Taken->Commit([&Seized](FLOProfile& P, FLOInventoryData&) { Seized = LOMoney::Seize(P); return Seized > 0; }, Error, true);
		if (Seized > 0)
		{
			PS->Commit([Seized](FLOProfile& P, FLOInventoryData&) { P.PendingSalary += Seized / 2; return true; }, Error, true);
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("ARREST %s by %s items=%d seized=%lld pending=%lld"), *Taken->GetPlayerName(), *PS->GetPlayerName(), Count, Seized, PS->PendingSalary);

	Suspect->Detain();
	Taken->Heat = 0.f;
	ResolveIncident(Taken);
	Taken->SetRole(ELOPlayerRole::Settler, false);
	if (ALOPlayerController* SuspectPC = Cast<ALOPlayerController>(SuspectController))
	{
		SuspectPC->ClientNotify(Seized > 0 ? FText::Format(LOCTEXT("ArrestedCash", "Arrested. Everything you carried and ${0} of your cash was confiscated. Launder your money."), FText::AsNumber(Seized))
			: LOCTEXT("Arrested", "Arrested. Everything you carried was confiscated."));
	}
	Officer->ClientNotify(FText::Format(LOCTEXT("ArrestMade", "Arrest made. {0} items confiscated. Salary waiting: {1}"), FText::AsNumber(Count), FText::AsNumber(PS->PendingSalary)));
	ScheduleRespawn(SuspectController);
}

bool ALOGameMode::HandIn(ALOPlayerController* PC, bool bForce)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const TArray<ALOPlayerState*> Others = GetOtherOfficers(PS);
	const ULOGameSettings& Settings = ULOGameSettings::Get();
	int64 Share = 0;
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv)
	{
		LOSettlement::HandInEvidence(P, Inv, Settings.RecoveryBountyRate, Others.Num() + 1, Settings.SalaryLootChance, Settings.BaseGridSize, Share);
		return true;
	}, Error, bForce);
	UE_LOG(LogLastOut, Log, TEXT("HANDIN %s ok=%d officers=%d share=%lld pending=%lld"), *PS->GetPlayerName(), bOk, Others.Num() + 1, Share, PS->PendingSalary);
	if (!bOk)
	{
		PC->ClientNotify(FText::FromString(Error));
		return false;
	}
	PayShares(Others, Share);
	PC->ClientNotify(FText::Format(LOCTEXT("TurnIn", "Evidence logged. Salary waiting: {0}"), FText::AsNumber(PS->PendingSalary)));
	return true;
}

/** The evidence is already gone when this runs, so every share is forced through. */
void ALOGameMode::PayShares(const TArray<ALOPlayerState*>& Officers, int64 Share)
{
	FString Error;
	for (ALOPlayerState* Other : Officers)
	{
		if (Share <= 0)
		{
			break;
		}
		Other->Commit([Share](FLOProfile& P, FLOInventoryData&)
		{
			P.PendingSalary += Share;
			FLOTransaction& Record = P.Ledger.AddDefaulted_GetRef();
			Record.Id = FGuid::NewGuid();
			Record.Kind = TEXT("Evidence");
			Record.Amount = Share;
			return true;
		}, Error, true);
		if (ALOPlayerController* OtherPC = Cast<ALOPlayerController>(Other->GetPlayerController()))
		{
			OtherPC->ClientNotify(FText::Format(LOCTEXT("SharePay", "Evidence logged by your shift. Your share: {0}"), FText::AsNumber(Share)));
		}
	}
}

void ALOGameMode::LeaveDuty(ALOPlayerState* PS)
{
	FString Error;
	PS->Commit([](FLOProfile& P, FLOInventoryData& Inv)
	{
		Inv.Items.RemoveAll([](const FLOItemInstance& I) { return I.bFactionIssue; });
		LOSettlement::RestorePersonal(P, Inv, ULOGameSettings::Get().BaseGridSize);
		return true;
	}, Error, true);
	PS->ShiftEndTime = 0.0;
	PS->RankIndex = 0;
	PS->SetRole(ELOPlayerRole::Settler, false);
	if (ALOCharacter* Character = PS->GetPawn<ALOCharacter>())
	{
		Character->Heal(0.f); // Clamps to normal health without rank gear.
	}
}

void ALOGameMode::EndShift(ALOPlayerController* PC)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	LeaveDuty(PS);
	PC->ClientNotify(LOCTEXT("OffDuty", "Shift ended. Your own gear is back."));
	if (PS->HasSalary())
	{
		CollectSalary(PC);
	}
}

void ALOGameMode::CollectSalary(ALOPlayerController* PC)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	int64 Money = 0;
	int32 Items = 0;
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv)
	{
		LOSettlement::CollectSalary(P, Inv, Money, Items);
		return true;
	}, Error);
	UE_LOG(LogLastOut, Log, TEXT("SALARY %s ok=%d money=%lld items=%d left=%d"), *PS->GetPlayerName(), bOk, Money, Items, PS->PendingSalaryItems);
	PC->ClientNotify(!bOk ? FText::FromString(Error)
		: FText::Format(LOCTEXT("Salary", "Salary collected: {0} scrip, {1} items."), FText::AsNumber(Money), FText::AsNumber(Items)));
	if (bOk && PS->PendingSalaryItems > 0)
	{
		PC->ClientNotify(LOCTEXT("SalaryRoom", "Make room for the rest of your salary goods."));
	}
}

void ALOGameMode::TickShift(ALOPlayerState* PS)
{
	ALOPlayerController* PC = Cast<ALOPlayerController>(PS->GetPlayerController());
	if (!PC || PS->PlayerRole != ELOPlayerRole::Bluefor || PS->ShiftEndTime <= 0.0)
	{
		return;
	}
	const double Left = PS->ShiftEndTime - GetWorld()->GetTimeSeconds();
	if (Left <= 0.0)
	{
		ExpireShift(PC);
	}
	else if (Left <= ShiftWarningSeconds && !PS->bShiftWarned)
	{
		PS->bShiftWarned = true;
		PC->ClientNotify(LOCTEXT("ShiftWarn", "Shift ending soon. End it at the duty terminal and collect your salary, or stay until the clock runs out."));
	}
}

void ALOGameMode::ExpireShift(ALOPlayerController* PC)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (PS->Inventory.CountContested() > 0)
	{
		HandIn(PC, true);
	}
	LeaveDuty(PS);
	// Seeing a whole shift through earns a Sergeant deployment.
	FString Error;
	PS->Commit([](FLOProfile& P, FLOInventoryData&) { LOSettlement::AddTicket(P, 1); return true; }, Error, true);
	PS->bShiftOver = true;
	PS->ForceNetUpdate();
	UE_LOG(LogLastOut, Log, TEXT("SHIFT over %s pending=%lld"), *PS->GetPlayerName(), PS->PendingSalary);
	if (APawn* Pawn = PC->GetPawn())
	{
		PC->UnPossess();
		Pawn->Destroy();
	}
	PC->ClientOpenPage(uint8(ELOMenuPage::ShiftOver));
}
// ---------------------------------------------------------------- Raids

void ALOGameMode::SendAlert(const FLORaidAlert& Alert)
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ALOPlayerController* PC = Cast<ALOPlayerController>(It->Get());
		const ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
		if (PS && PS->PlayerRole == ELOPlayerRole::Bluefor)
		{
			PC->ClientRaidAlert(Alert);
		}
	}
}

void ALOGameMode::BeginIncident(ALOPlayerState* PS, const FText& ObjectiveName, const FVector& Location, bool bSilent)
{
	if (!PS->bIncidentActive)
	{
		PS->IncidentId = FGuid::NewGuid();
		PS->bIncidentActive = true;
	}
	if (!PS->RunId.IsValid())
	{
		PS->RunId = FGuid::NewGuid();
	}
	PS->IncidentExpiry = 0.0;
	AddHeat(PS, bSilent ? 0.25f : 0.75f);
	if (bSilent && !ActiveAlerts.Contains(PS->IncidentId))
	{
		UE_LOG(LogLastOut, Log, TEXT("INCIDENT silent %s at %s"), *PS->GetPlayerName(), *ObjectiveName.ToString());
		return;
	}
	FLORaidAlert& Alert = ActiveAlerts.FindOrAdd(PS->IncidentId);
	Alert.IncidentId = PS->IncidentId;
	Alert.Type = ELORaidAlertType::Started;
	Alert.ObjectiveName = ObjectiveName;
	Alert.Location = Location;
	SendAlert(Alert);
	UE_LOG(LogLastOut, Log, TEXT("INCIDENT begin %s at %s"), *PS->GetPlayerName(), *ObjectiveName.ToString());
}

void ALOGameMode::ScheduleIncidentEnd(ALOPlayerState* PS)
{
	if (PS && PS->bIncidentActive)
	{
		PS->IncidentExpiry = GetWorld()->GetTimeSeconds() + ULOGameSettings::Get().IncidentLingerSeconds;
	}
}

void ALOGameMode::VaultAlarm(AActor* Door, ALOPlayerState* PS, const FText& Place)
{
	if (PS)
	{
		AddHeat(PS, 1.f);
		if (PS->IncidentId.IsValid())
		{
			FLORaidAlert& Alert = ActiveAlerts.FindOrAdd(PS->IncidentId);
			if (!Alert.IncidentId.IsValid())
			{
				Alert.IncidentId = PS->IncidentId;
				Alert.Type = ELORaidAlertType::Started;
			}
			Alert.ObjectiveName = Place;
			Alert.Location = Door->GetActorLocation();
			SendAlert(Alert);
		}
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ALOPlayerController* PC = Cast<ALOPlayerController>(It->Get()))
		{
			const bool bOwner = PS && PC->GetPlayerState<ALOPlayerState>() == PS;
			PC->ClientNotify(bOwner ? LOCTEXT("VaultOwn", "Drill placed. The whole city heard the alarm: hold the vault until it is through.")
				: FText::Format(LOCTEXT("VaultCity", "ALARM: someone is drilling the {0}. Every officer is called in."), Place));
		}
	}
	// The door plays its own bell while the drill runs.
	SoundAlarm(Door, Place, Door->GetActorLocation(), true, 180.f, false);
	UE_LOG(LogLastOut, Log, TEXT("VAULTALARM %s by %s"), *Place.ToString(), PS ? *PS->GetPlayerName() : TEXT("?"));
}

void ALOGameMode::VaultDrillPulled(AActor* Door, ALOPlayerState* Officer, ALOPlayerState* Driller)
{
	ScheduleIncidentEnd(Driller);
	ClearAlarm(Door);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ALOPlayerController* PC = Cast<ALOPlayerController>(It->Get()))
		{
			const ALOPlayerState* Other = PC->GetPlayerState<ALOPlayerState>();
			PC->ClientNotify(Other == Officer ? LOCTEXT("VaultPulledYou", "Drill taken off the vault door. The alarm is off.")
				: Other == Driller ? LOCTEXT("VaultPulledOwner", "BLUEFOR took your drill off the vault door.")
				: LOCTEXT("VaultPulledAll", "BLUEFOR stopped the vault drill. The alarm is off."));
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("VAULTDRILL pulled by %s"), Officer ? *Officer->GetPlayerName() : TEXT("?"));
}

void ALOGameMode::ResolveIncident(ALOPlayerState* PS)
{
	if (PS->bIncidentActive)
	{
		FLORaidAlert Alert;
		if (ActiveAlerts.RemoveAndCopyValue(PS->IncidentId, Alert))
		{
			Alert.Type = ELORaidAlertType::Resolved;
			SendAlert(Alert);
		}
	}
	PS->bIncidentActive = false;
	PS->IncidentId.Invalidate();
	PS->IncidentExpiry = 0.0;
	PS->RunId.Invalidate();
}

void ALOGameMode::GrantRaidLoot(ALOPlayerState* PS, FName ObjectiveId, const FVector& Location, FLOInventoryData& Into, float PickScale)
{
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	if (!Row || !PS)
	{
		return;
	}
	int32 Rolled = 0;
	auto Give = [&Into, &Rolled](const FLOLootEntry& Entry)
	{
		if (ULOGameSettings::FindItem(Entry.ItemId))
		{
			// Contested loot is never saved; it waits in the spot until someone carries it off.
			AddGrowing(Into, FLOItemInstance::Make(Entry.ItemId, FMath::RandRange(Entry.MinQuantity, FMath::Max(Entry.MinQuantity, Entry.MaxQuantity)), true));
			++Rolled;
		}
	};
	if (Row->MaxPicks > 0)
	{
		// Pool mode: a gun shop and a checkpoint share one pool, so no single spot is the one to farm.
		TArray<const FLOLootEntry*> Pool;
		for (const FLOLootEntry& Entry : Row->Loot)
		{
			if (Entry.Chance >= 1.f)
			{
				Give(Entry);
			}
			else if (Entry.Chance > 0.f)
			{
				Pool.Add(&Entry);
			}
		}
		int32 Picks = FMath::RandRange(FMath::Max(0, Row->MinPicks), FMath::Max(Row->MinPicks, Row->MaxPicks));
		Picks = FMath::FloorToInt32(Picks * PickScale);
		for (; Picks > 0 && !Pool.IsEmpty(); --Picks)
		{
			float Total = 0.f;
			for (const FLOLootEntry* Entry : Pool)
			{
				Total += Entry->Chance;
			}
			float Roll = FMath::FRand() * Total;
			int32 Chosen = Pool.Num() - 1;
			for (int32 i = 0; i < Pool.Num(); ++i)
			{
				Roll -= Pool[i]->Chance;
				if (Roll <= 0.f)
				{
					Chosen = i;
					break;
				}
			}
			Give(*Pool[Chosen]);
			Pool.RemoveAtSwap(Chosen);
		}
	}
	else
	{
		for (const FLOLootEntry& Entry : Row->Loot)
		{
			if (FMath::FRand() < Entry.Chance)
			{
				Give(Entry);
			}
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("LOOT %s rolled=%d in %s"), *PS->GetPlayerName(), Rolled, *ObjectiveId.ToString());

	AddHeat(PS, 1.f);
	if (PS->IncidentId.IsValid())
	{
		// A silent raid is only discovered here.
		FLORaidAlert& Alert = ActiveAlerts.FindOrAdd(PS->IncidentId);
		if (!Alert.IncidentId.IsValid())
		{
			Alert.IncidentId = PS->IncidentId;
			Alert.ObjectiveName = Row->DisplayName;
			Alert.Location = Location;
		}
		Alert.Type = ELORaidAlertType::LootTaken;
		SendAlert(Alert);
	}
}

void ALOGameMode::AddGrowing(FLOInventoryData& Into, FLOItemInstance Item)
{
	if (Into.Size.X <= 0 || Into.Size.Y <= 0 || (Into.Items.IsEmpty() && Into.Size == FIntPoint(8, 5)))
	{
		Into.Size = FIntPoint(6, 4);
	}
	while (!Into.TryAdd(Item) && Into.Size.Y < 60)
	{
		Into.Size.Y += 1;
	}
}

bool ALOGameMode::CanLootFrom(const ALOPlayerState* PS, const AActor* Source)
{
	if (!PS || !Source)
	{
		return false;
	}
	if (const ALOLootContainer* Bag = Cast<ALOLootContainer>(Source))
	{
		return PS->PlayerRole != ELOPlayerRole::Settler || Bag->Dropper.Get() == PS;
	}
	return Source->IsA<ALOSupplyTarget>() && PS->PlayerRole == ELOPlayerRole::Raider && PS->bMaskOn;
}

static FLOInventoryData* LootGrid(AActor* Source)
{
	ALOInteractableActor* Thing = Cast<ALOInteractableActor>(Source);
	return Thing ? Thing->GetLootContents() : nullptr;
}

void ALOGameMode::MoveLootItem(ALOPlayerController* PC, AActor* Source, const FGuid& ItemId, bool bStore)
{
	MoveLoot(PC, Source, ItemId, bStore, true);
}

bool ALOGameMode::MoveLoot(ALOPlayerController* PC, AActor* Source, const FGuid& ItemId, bool bStore, bool bTell)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	FLOInventoryData* Grid = LootGrid(Source);
	// Generous reach: a raid can end with the player a step or two away from the shelf (the page closes at 450 cm).
	if (!PS || !Grid || !Character || Character->IsDead() || Character->Vehicle || !ULOInteractionComponent::IsInRange(Character, Source, 300.f) || !CanLootFrom(PS, Source))
	{
		return false;
	}
	FLOInventoryData& From = bStore ? PS->Inventory : *Grid;
	const FLOItemInstance* Item = From.Find(ItemId);
	if (!Item || (bStore && (!Item->bContested || Item->bEquipped)))
	{
		if (bTell)
		{
			PC->ClientNotify(LOCTEXT("LootHotOnly", "Only unsecured goods go back in."));
		}
		return false;
	}
	const FLOItemInstance Moved = *Item;
	if (bStore)
	{
		AddGrowing(*Grid, Moved);
	}
	else if (!PS->Inventory.TryAdd(Moved))
	{
		if (bTell)
		{
			PC->ClientNotify(LOCTEXT("LootFull", "No room."));
		}
		return false;
	}
	From.Items.RemoveAll([&ItemId](const FLOItemInstance& I) { return I.InstanceId == ItemId; });
	UE_LOG(LogLastOut, Log, TEXT("LOOTMOVE %s %s %s"), *PS->GetPlayerName(), bStore ? TEXT("stores") : TEXT("takes"), *Moved.ItemId.ToString());
	const ALOLootContainer* Bag = Cast<ALOLootContainer>(Source);
	if (!bStore && PS->PlayerRole == ELOPlayerRole::Raider && Bag && Bag->Dropper.Get() != PS && !PS->bIncidentActive)
	{
		// Picking up someone's dropped haul is a crime of its own.
		BeginIncident(PS, LOCTEXT("Recovered", "Dropped supplies"), Source->GetActorLocation());
	}
	PS->ForceNetUpdate();
	Source->ForceNetUpdate();
	if (Grid->Items.IsEmpty() && Source->IsA<ALOLootContainer>())
	{
		Source->Destroy();
	}
	return true;
}

void ALOGameMode::LootAll(ALOPlayerController* PC, AActor* Source)
{
	const FLOInventoryData* Grid = LootGrid(Source);
	if (!Grid)
	{
		return;
	}
	TArray<FGuid> Ids;
	for (const FLOItemInstance& Item : Grid->Items)
	{
		Ids.Add(Item.InstanceId);
	}
	TWeakObjectPtr<AActor> Weak = Source;
	int32 Left = 0;
	for (const FGuid& Id : Ids)
	{
		if (!Weak.IsValid() || Weak->IsActorBeingDestroyed())
		{
			return;
		}
		Left += MoveLoot(PC, Source, Id, false, false) ? 0 : 1;
	}
	if (Left > 0)
	{
		PC->ClientNotify(LOCTEXT("GridFull", "No room for everything."));
	}
}

void ALOGameMode::DropCarried(ALOPlayerController* PC, const FGuid& ItemId)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	if (!PS || !Character || Character->IsDead() || Character->Vehicle || Character->bSurrendered)
	{
		return;
	}
	const FLOItemInstance* Found = PS->Inventory.Find(ItemId);
	if (!Found)
	{
		return;
	}
	if (Found->bEquipped)
	{
		PC->ClientNotify(LOCTEXT("DropWorn", "Take it off first."));
		return;
	}
	const FLOItemInstance Item = *Found;
	if (Item.bContested)
	{
		PS->Inventory.Items.RemoveAll([&ItemId](const FLOItemInstance& I) { return I.InstanceId == ItemId; });
		PS->ForceNetUpdate();
	}
	else
	{
		FString Error;
		if (!PS->Commit([&ItemId](FLOProfile&, FLOInventoryData& Inv) { return Inv.Items.RemoveAll([&ItemId](const FLOItemInstance& I) { return I.InstanceId == ItemId; }) > 0; }, Error))
		{
			PC->ClientNotify(FText::FromString(Error));
			return;
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("DROPITEM %s drops %d x %s"), *PS->GetPlayerName(), Item.Quantity, *Item.ItemId.ToString());
	const FVector Feet = Character->GetActorLocation() + Character->GetActorForwardVector() * 60.f;
	for (TActorIterator<ALOLootContainer> It(GetWorld()); It; ++It)
	{
		if (It->Dropper.Get() == PS && !It->IsActorBeingDestroyed() && FVector::Dist(It->GetActorLocation(), Feet) < 200.f)
		{
			TArray<FLOItemInstance> One;
			One.Add(Item);
			for (FLOItemInstance& Each : One)
			{
				if (!Each.bContested)
				{
					Each.InstanceId = FGuid::NewGuid();
					Each.ExtractionId.Invalidate();
					Each.bContested = true;
				}
			}
			It->AddItems(MoveTemp(One));
			return;
		}
	}
	TArray<FLOItemInstance> One;
	One.Add(Item);
	if (ALOLootContainer* Bag = DropItems(MoveTemp(One), Feet, PS->ZoneId))
	{
		Bag->Dropper = PS;
	}
}

// ---------------------------------------------------------------- Combat and death

bool ALOGameMode::CanDamage(const ALOPlayerState* Attacker, const ALOPlayerState* Victim)
{
	if (!Attacker || !Victim || Attacker == Victim || Attacker->PlayerRole == ELOPlayerRole::Settler || Attacker->CellSeconds > 0 || Victim->CellSeconds > 0)
	{
		return false;
	}
	// Allies are safe from each other, unless one of them is on duty.
	if (Attacker->PlayerRole == Victim->PlayerRole && (Attacker->PlayerRole == ELOPlayerRole::Bluefor || Attacker->IsAlly(Victim)))
	{
		return false;
	}
	const FLOZoneRow& Zone = ULOGameSettings::FindZone(Victim->ZoneId);
	if (Victim->IsProtectedSettler())
	{
		return Zone.bDamageProtectedSettlers;
	}
	// A hot Raider cannot hide in a safe zone, and can shoot back at BLUEFOR there.
	// A calm masked player in a safe zone (someone selling) cannot be hurt by anyone.
	return Zone.bAllowPvP || Victim->bIncidentActive || (Attacker->bIncidentActive && Victim->PlayerRole == ELOPlayerRole::Bluefor);
}

ALOLootContainer* ALOGameMode::DropItems(TArray<FLOItemInstance> Items, const FVector& Location, FName ZoneId)
{
	if (Items.IsEmpty())
	{
		return nullptr;
	}
	for (FLOItemInstance& Item : Items)
	{
		if (!Item.bContested)
		{
			// Secured goods lost to the ground become new contested loot, so their old id stays settled forever.
			Item.InstanceId = FGuid::NewGuid();
			Item.ExtractionId.Invalidate();
			Item.bContested = true;
		}
	}
	FVector Spot = Location;
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Location + FVector(0, 0, 50), Location - FVector(0, 0, 5000), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		Spot = Hit.ImpactPoint;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ALOLootContainer* Container = GetWorld()->SpawnActor<ALOLootContainer>(ContainerClass ? *ContainerClass : ALOLootContainer::StaticClass(), Spot, FRotator::ZeroRotator, Params);
	if (Container)
	{
		Container->SetLifeSpan(ULOGameSettings::FindZone(ZoneId).ContainerLifetime);
		UE_LOG(LogLastOut, Log, TEXT("DROP container with %d items"), Items.Num());
		Container->AddItems(MoveTemp(Items));
	}
	return Container;
}

bool ALOGameMode::LosesSecured(const ALOPlayerState* PS)
{
	const FLOZoneRow& Zone = ULOGameSettings::FindZone(PS->ZoneId);
	return (PS->PlayerRole == ELOPlayerRole::Raider && Zone.bRaiderDropsSecured) || (PS->PlayerRole == ELOPlayerRole::Bluefor && Zone.bBlueforDropsSecured);
}

TArray<FLOItemInstance> ALOGameMode::TakeCarried(ALOPlayerState* PS, bool bIncludeSecured)
{
	TArray<FLOItemInstance> Dropped;
	auto Drops = [bIncludeSecured](const FLOItemInstance& I) { return I.IsValid() && !I.bFactionIssue && (I.bContested || bIncludeSecured); };
	auto Remove = [&](FLOProfile&, FLOInventoryData& Inv)
	{
		Dropped = Inv.Items.FilterByPredicate(Drops);
		Inv.Items.RemoveAll([&](const FLOItemInstance& I) { return I.bFactionIssue || Drops(I); });
		if (Drops(Inv.Backpack))
		{
			Dropped.Add(Inv.Backpack);
			Inv.Backpack = FLOItemInstance();
			Inv.RefreshSize(ULOGameSettings::Get().BaseGridSize);
		}
		return true;
	};
	FString Error;
	// Saved before the container exists: a crash in between loses loot rather than duplicating it.
	PS->Commit(Remove, Error, true);
	for (FLOItemInstance& Item : Dropped)
	{
		Item.bEquipped = false;
	}
	return Dropped;
}

void ALOGameMode::DropCarried(ALOPlayerState* PS, bool bIncludeSecured, const FVector& Location)
{
	DropItems(TakeCarried(PS, bIncludeSecured), Location, PS->ZoneId);
}

void ALOGameMode::HandleDeath(ALOCharacter* Character)
{
	ALOPlayerState* PS = Character->GetPlayerState<ALOPlayerState>();
	AController* Controller = Character->GetController();
	if (!PS || !Controller)
	{
		return;
	}
	const bool bDropSecured = LosesSecured(PS);
	if (ALOPlayerState* Killer = Character->LastAttacker.Get())
	{
		AddHeat(Killer, PS->PlayerRole == ELOPlayerRole::Raider ? 0.5f : 1.5f);
	}
	PS->Heat = 0.f;
	PS->MaskReadyTime = 0.0;
	UE_LOG(LogLastOut, Log, TEXT("DEATH %s role=%s carried=%d"), *PS->GetPlayerName(), *UEnum::GetValueAsString(PS->PlayerRole), PS->Inventory.Items.Num());
	DropCarried(PS, bDropSecured, Character->GetActorLocation());
	ResolveIncident(PS);
	if (PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		// Still on shift. The next life uses another ticket, or Rookie gear when there is none.
		int32 Rank = 0;
		FString Error;
		PS->Commit([&Rank, PS](FLOProfile& P, FLOInventoryData& Inv)
		{
			Rank = LOSettlement::UseTicket(P, PS->RankIndex);
			IssueGear(Inv);
			return true;
		}, Error, true);
		PS->RankIndex = Rank;
		PS->ForceNetUpdate();
	}
	else
	{
		PS->SetRole(ELOPlayerRole::Settler, false);
	}
	ScheduleRespawn(Controller);
}

void ALOGameMode::RunOver(ALOVehicle* Vehicle, ALOCharacter* Victim)
{
	ALOCharacter* Driver = Vehicle->Seats.Num() > 0 ? Vehicle->Seats[0].Get() : nullptr;
	ALOPlayerState* PS = Driver ? Driver->GetPlayerState<ALOPlayerState>() : Vehicle->LastDriver.Get();
	ALOPlayerState* Hit = Victim->GetPlayerState<ALOPlayerState>();
	const float Speed = FMath::Abs(Vehicle->GetSpeed());
	const FVector Heading = Vehicle->GetActorForwardVector() * FMath::Sign(Vehicle->GetSpeed());
	if (!Hit || Hit->CellSeconds > 0 || !Victim->KnockDown(Heading * FMath::Min(Speed, 1800.f) * 0.55 + FVector(0, 0, 250.0 + Speed * 0.1), Vehicle))
	{
		return;
	}
	Vehicle->SlowDown(0.12f);
	const bool bHurts = PS && CanDamage(PS, Hit); // Never true for a Settler behind the wheel.
	UE_LOG(LogLastOut, Log, TEXT("RUNOVER %s by %s speed=%.0f damage=%d"), *Hit->GetPlayerName(), PS ? *PS->GetPlayerName() : TEXT("nobody"), Speed, bHurts);
	if (!PS || PS == Hit)
	{
		return;
	}
	if (bHurts)
	{
		Victim->TakeDamage(ULOGameSettings::Get().RunOverDamage * Speed / 1500.f, FDamageEvent(), PS->GetPlayerController(), Vehicle);
	}
	else if (PS->PlayerRole == ELOPlayerRole::Raider)
	{
		AddHeat(PS, 0.5f);
	}
	else if (!(PS->IsAlly(Hit) && PS->PlayerRole == Hit->PlayerRole))
	{
		AddOffence(PS);
	}
}

void ALOGameMode::AddOffence(ALOPlayerState* PS)
{
	const ULOGameSettings& Settings = ULOGameSettings::Get();
	ALOPlayerController* PC = Cast<ALOPlayerController>(PS->GetPlayerController());
	++PS->Offences;
	PS->NextForgive = GetWorld()->GetTimeSeconds() + Settings.OffenceDecaySeconds;
	PS->ForceNetUpdate();
	if (!TActorIterator<ALOHoldingCell>(GetWorld()) || PS->Offences < Settings.OffenceLimit)
	{
		if (PC)
		{
			PC->ClientNotify(LOCTEXT("OffenceWarn", "You ran someone over. Do it again and you are going to the holding cell."));
		}
		return;
	}
	PS->Offences = 0;
	FString Error;
	const FDateTime Until = FDateTime::UtcNow() + FTimespan::FromSeconds(FMath::Max(3.f, CellSeconds));
	const int64 Served = int64(FMath::Max(3.f, CellSeconds));
	PS->Commit([Until, Served](FLOProfile& P, FLOInventoryData&) { P.CellUntil = Until; LOBoard::AddFeat(P, LOBoard::CellSeconds, Served); return true; }, Error, true);
	if (PC)
	{
		PC->ClientNotify(LOCTEXT("CellIn", "Reckless driving. Cool off in the holding cell."));
	}
	UE_LOG(LogLastOut, Log, TEXT("CELL in %s"), *PS->GetPlayerName());
	TickCell(PS);
}

void ALOGameMode::TickCell(ALOPlayerState* PS)
{
	if (PS->Offences > 0 && GetWorld()->GetTimeSeconds() > PS->NextForgive)
	{
		--PS->Offences;
		PS->NextForgive = GetWorld()->GetTimeSeconds() + ULOGameSettings::Get().OffenceDecaySeconds;
	}
	if (!PS->HasSession())
	{
		return;
	}
	const int32 Before = PS->CellSeconds;
	TActorIterator<ALOHoldingCell> Cell(GetWorld());
	// An unset date is two thousand years ago, which does not fit an int32.
	PS->CellSeconds = Cell ? FMath::CeilToInt32(FMath::Clamp((PS->GetProfile().CellUntil - FDateTime::UtcNow()).GetTotalSeconds(), 0.0, 86400.0)) : 0;
	ALOCharacter* Character = PS->GetPawn<ALOCharacter>();
	if (!Character || Character->IsDead())
	{
		return;
	}
	if (PS->CellSeconds > 0)
	{
		const FVector Away = Character->GetActorLocation() - Cell->GetActorLocation();
		if (Away.Size2D() > Cell->Radius || FMath::Abs(Away.Z) > 400.0)
		{
			if (Character->Vehicle)
			{
				Character->Vehicle->Leave(Character);
			}
			Character->GetCharacterMovement()->StopMovementImmediately();
			Character->TeleportTo(Cell->GetActorLocation() + FVector(FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-90.f, 90.f), 100.0), Cell->GetActorRotation(), false, true);
		}
	}
	else if (Before > 0)
	{
		const AActor* Start = ChoosePlayerStart(PS->GetPlayerController());
		Character->TeleportTo(Start->GetActorLocation(), Start->GetActorRotation());
		if (ALOPlayerController* PC = Cast<ALOPlayerController>(PS->GetPlayerController()))
		{
			PC->ClientNotify(LOCTEXT("CellOut", "You are free to go. Mind the road."));
		}
		UE_LOG(LogLastOut, Log, TEXT("CELL out %s"), *PS->GetPlayerName());
	}
}

void ALOGameMode::ScheduleRespawn(AController* Controller)
{
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &ALOGameMode::Respawn, TWeakObjectPtr<AController>(Controller)), FMath::Max(0.1f, ULOGameSettings::Get().RespawnSeconds), false);
}

void ALOGameMode::Respawn(TWeakObjectPtr<AController> Controller)
{
	if (!Controller.IsValid())
	{
		return;
	}
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	if (!PS || !PS->HasSession() || PS->bExtracted || PS->bShiftOver)
	{
		return;
	}
	if (APawn* Old = Controller->GetPawn())
	{
		Controller->UnPossess();
		Old->Destroy();
	}
	RestartPlayer(Controller.Get());
}

// ---------------------------------------------------------------- Extraction, travel, trade

void ALOGameMode::CompleteExtraction(ALOPlayerController* PC)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || PS->bExtracted || PS->PlayerRole != ELOPlayerRole::Raider)
	{
		return;
	}
	if (!PS->RunId.IsValid())
	{
		PS->RunId = FGuid::NewGuid();
	}
	int32 Secured = 0;
	FString Error;
	const FGuid ExtractionId = PS->RunId;
	// A vehicle this player drove here brings its trunk along. The goods wait at their locker.
	ALOVehicle* Ride = nullptr;
	for (TActorIterator<ALOVehicle> It(GetWorld()); It && PC->GetPawn(); ++It)
	{
		if (It->LastDriver == PS && FVector::Dist(It->GetActorLocation(), PC->GetPawn()->GetActorLocation()) < 1500.0)
		{
			Ride = *It;
		}
	}
	if (!PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv) {
		P.LastExtractionAddress = SelfAddress;
		const bool bFirst = !P.FindTransaction(ExtractionId);
		if (!LOSettlement::Extract(P, Inv, ExtractionId, InstanceId, Secured))
		{
			return false;
		}
		for (FLOItemInstance Item : Ride && bFirst ? Ride->Trunk.Items : TArray<FLOItemInstance>())
		{
			if (!P.SettledItems.Contains(Item.InstanceId))
			{
				P.SettledItems.Add(Item.InstanceId);
				Item.bContested = false;
				Item.ExtractionId = ExtractionId;
				P.Deliveries.Add(Item);
			}
		}
		return true;
	}, Error))
	{
		// Nothing changed: the loot is still contested and the same extraction id can be retried.
		PC->ClientNotify(FText::Format(LOCTEXT("ExtractFail", "Extraction failed: {0} Try again."), FText::FromString(Error)));
		return;
	}
	if (Ride)
	{
		Ride->Trunk.Items.Reset();
		Ride->Destroy();
	}
	PS->bExtracted = true;
	PS->Heat = 0.f;
	ResolveIncident(PS);
	PS->SetRole(ELOPlayerRole::Settler, false);
	UE_LOG(LogLastOut, Log, TEXT("EXTRACT %s secured=%d id=%s"), *PS->GetPlayerName(), Secured, *ExtractionId.ToString());
	if (APawn* Pawn = PC->GetPawn())
	{
		PC->UnPossess();
		Pawn->Destroy();
	}
	PC->ClientExtracted(Secured);
}

void ALOGameMode::ReturnAsSettler(ALOPlayerController* PC)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || !PS->bExtracted)
	{
		return;
	}
	PC->ClientNotify(LOCTEXT("Returning", "Finding a fresh copy. Your goods are secured."));
	if (LOState::IsRemote())
	{
		// Another copy of this place, never the one just extracted from.
		TravelViaState(PC, LOState::Location(), { SelfAddress, StateId }, true, false, 0);
		return;
	}
	// TEST MATCHMAKING: one fixed address. Production replaces this with an instance allocator.
	if (FreshInstanceAddress.IsEmpty())
	{
		PC->ClientNotify(LOCTEXT("NoFresh", "No fresh instance is available. Your goods are secured; try again later."));
		return;
	}
	Handoff(PC, FreshInstanceAddress, true);
}

bool ALOGameMode::Handoff(ALOPlayerController* PC, const FString& Address, bool bReturning)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const FString Key = PS->GetProfile().PlayerKey;
	const FGuid Ticket = bReturning ? FGuid::NewGuid() : FGuid();
	FString Error;
	if (PS->HasSession() && !PS->Commit([&Ticket](FLOProfile& P, FLOInventoryData&) { P.TravelTicket = Ticket; return true; }, Error))
	{
		PC->ClientNotify(FText::FromString(Error));
		return false;
	}
	// Release the profile before the client leaves so the next server can take it immediately.
	if (!PS->CloseSession())
	{
		PC->ClientNotify(LOCTEXT("CloseFail", "Could not hand over your session. Try again."));
		return false;
	}
	UE_LOG(LogLastOut, Log, TEXT("HANDOFF %s -> %s"), *Key, *Address);
	PC->ClientTravel(FString::Printf(TEXT("%s?PlayerKey=%s?Ticket=%s"), *Address, *Key, *Ticket.ToString()), TRAVEL_Absolute);
	return true;
}

bool ALOGameMode::IsAt(const ALOPlayerController* PC, UClass* ActorClass) const
{
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	if (!Character || Character->IsDead())
	{
		return false;
	}
	for (TActorIterator<AActor> It(GetWorld(), ActorClass); It; ++It)
	{
		if (ULOInteractionComponent::IsInRange(Character, *It, 200.f))
		{
			return true;
		}
	}
	return false;
}

bool ALOGameMode::IsAtHomeTrader(const ALOPlayerController* PC) const
{
	if (IsAt(PC, ALOSafeDesk::StaticClass()))
	{
		return true;
	}
	const ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	return PS && Character && !Character->IsDead() && PS->ViewedPlot && PS->bPlotUsable && FVector::Dist(Character->GetActorLocation(), PS->ViewedPlot->GetActorLocation()) < 2000.0;
}

void ALOGameMode::Research(ALOPlayerController* PC, FName UnlockId)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || !PS->IsProtectedSettler())
	{
		return;
	}
	if (!IsAtHomeTrader(PC))
	{
		PC->ClientNotify(LOCTEXT("UnlockWhere", "Unlocks are arranged at the safe area's unlock board, or at a base you can use."));
		return;
	}
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData&) { return LOSettlement::Research(P, UnlockId, Error); }, Error);
	UE_LOG(LogLastOut, Log, TEXT("UNLOCK %s %s ok=%d %s"), *PS->GetPlayerName(), *UnlockId.ToString(), bOk, *Error);
	PC->ClientNotify(bOk ? FText::Format(LOCTEXT("Unlocked", "{0} unlocked."), ULOGameSettings::FindUnlock(UnlockId)->DisplayName) : FText::FromString(Error));
}

void ALOGameMode::BuyGear(ALOPlayerController* PC, const FGuid& PurchaseId, FName UnlockId)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const bool bCity = IsAt(PC, ALOOutfitter::StaticClass());
	if (!PS || PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		return;
	}
	if (!bCity && !IsAtHomeTrader(PC))
	{
		PC->ClientNotify(LOCTEXT("GearWhere", "Buy at the safe area's terminals, at a base you can use, or from an Outfitter in the city."));
		return;
	}
	// At a house (not at a safe area terminal, not in the city): an Armoury or Quartermaster nearby takes a cut off the price.
	const ALOPlot* Home = !bCity && !IsAt(PC, ALOSafeDesk::StaticClass()) ? PS->ViewedPlot.Get() : nullptr;
	const FLOUnlockRow* Unlock = ULOGameSettings::FindUnlock(UnlockId);
	const float Rate = Home && Unlock ? LOInfra::GearRate(Home->InfraMask, Unlock->ItemId) : 1.f;
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv) { return LOSettlement::BuyGear(P, Inv, PurchaseId, UnlockId, bCity, Error, Rate); }, Error);
	UE_LOG(LogLastOut, Log, TEXT("GEAR %s %s city=%d rate=%.2f ok=%d %s"), *PS->GetPlayerName(), *UnlockId.ToString(), bCity, Rate, bOk, *Error);
	PC->ClientNotify(bOk ? FText::Format(LOCTEXT("GearBought", "{0} is in your pack."), ULOGameSettings::FindUnlock(UnlockId)->DisplayName) : FText::FromString(Error));
}

void ALOGameMode::ClaimKit(ALOPlayerController* PC)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || !IsAt(PC, ALOSafeDesk::StaticClass()))
	{
		return;
	}
	FString Error;
	const bool bOk = PS->Commit([&Error](FLOProfile& P, FLOInventoryData& Inv)
	{
		return LOSettlement::ClaimStarterKit(P, Inv, ULOGameSettings::Get().StarterKit, Error);
	}, Error);
	UE_LOG(LogLastOut, Log, TEXT("KIT %s ok=%d %s"), *PS->GetPlayerName(), bOk, *Error);
	PC->ClientNotify(bOk ? LOCTEXT("KitGiven", "Kit packed. Check your inventory.") : FText::FromString(Error));
}

void ALOGameMode::CollectDeliveries(ALOPlayerController* PC)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || !PS->IsProtectedSettler() || !IsAt(PC, ALOLocker::StaticClass()))
	{
		return;
	}
	FString Error;
	int32 Moved = 0;
	PS->Commit([&Moved](FLOProfile& P, FLOInventoryData& Inv) { Moved = LOSettlement::CollectDeliveries(P, Inv); return Moved > 0; }, Error);
	PC->ClientNotify(FText::Format(LOCTEXT("Delivered", "{0} items collected, {1} still waiting."), Moved, PS->Deliveries));
}

void ALOGameMode::MoveLockerItem(ALOPlayerController* PC, const FGuid& ItemId, bool bStore)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || !PS->IsProtectedSettler() || !IsAt(PC, ALOLocker::StaticClass()))
	{
		return;
	}
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv)
	{
		return LOSettlement::MoveLockerItem(P, Inv, ItemId, bStore, ULOGameSettings::Get().LockerGridSize, Error);
	}, Error);
	UE_LOG(LogLastOut, Log, TEXT("LOCKER %s store=%d ok=%d %s"), *PS->GetPlayerName(), bStore, bOk, *Error);
	if (!bOk)
	{
		PC->ClientNotify(FText::FromString(Error));
	}
}

void ALOGameMode::TravelTo(ALOPlayerController* PC, FName Destination)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	// Nothing contested may ever leave an instance except through extraction.
	if (!PS || !PS->HasSession() || !PS->IsProtectedSettler() || PS->Inventory.CountContested() > 0 || (!PS->bShiftOver && !IsAt(PC, ALOTravelTerminal::StaticClass()) && !(PC->GetPawn() && ALOExitLine::IsNear(GetWorld(), PC->GetPawn()->GetActorLocation()))))
	{
		return;
	}
	const FLOTravelDestination* Place = ULOGameSettings::Get().Destinations.FindByPredicate([Destination](const FLOTravelDestination& D) { return D.Id == Destination; });
	if (!Place)
	{
		return;
	}
	if (LOState::IsRemote())
	{
		// The State picks the copy: the party's, else the fullest with room, else a new one.
		const bool bSamePlace = Destination.ToString() == LOState::Location();
		TArray<FString> Avoid{ PS->GetProfile().LastExtractionAddress };
		if (bSamePlace)
		{
			Avoid.Append({ SelfAddress, StateId });
		}
		TravelViaState(PC, Destination.ToString(), Avoid, false, bSamePlace && PS->bShiftOver, 0);
		return;
	}
	// TEST MATCHMAKING: first listed server that is not the one this player last extracted from.
	FString List = Place->Addresses;
	FParse::Value(FCommandLine::Get(), *FString::Printf(TEXT("LOTravel%s="), *Destination.ToString()), List, false);
	// Homes differ per server: -LOTravel<Server>_<Id>= wins when a crime instance sends people back.
	FParse::Value(FCommandLine::Get(), *FString::Printf(TEXT("LOTravel%s_%s="), *PS->HomeWorld, *Destination.ToString()), List, false);
	TArray<FString> Addresses;
	List.ParseIntoArray(Addresses, TEXT(","));
	// From the map screen, going back to this area means a different instance of it.
	const bool bBackHere = PS->bShiftOver && !Place->MapName.IsEmpty() && GetWorld()->GetMapName().EndsWith(Place->MapName);
	if (bBackHere && !FreshInstanceAddress.IsEmpty())
	{
		Addresses.AddUnique(FreshInstanceAddress);
	}
	for (const FString& Address : Addresses)
	{
		if (Address != SelfAddress && Address != PS->GetProfile().LastExtractionAddress)
		{
			Handoff(PC, Address, false);
			return;
		}
	}
	if (bBackHere)
	{
		// TEST MATCHMAKING: no other instance is running, so never leave the player stuck on the map screen.
		PS->bShiftOver = false;
		PS->ForceNetUpdate();
		RestartPlayer(PC);
		PC->ClientOpenPage(uint8(ELOMenuPage::None));
		return;
	}
	PC->ClientNotify(FText::Format(LOCTEXT("NotOpen", "{0} is not open right now."), Place->DisplayName));
}

void ALOGameMode::Sell(ALOPlayerController* PC, const FGuid& SaleId, const TArray<FGuid>& ItemIds)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	FString Error;
	int64 Payout = 0;
	bool bOk = false;

	FText Reason;
	if (!PS || !IsAt(PC, ALOMarketTerminal::StaticClass()))
	{
		Error = TEXT("You must be at the market.");
	}
	else if (!PS->CanTrade(Reason))
	{
		Error = Reason.ToString();
	}
	else
	{
		bool bRepeat = false;
		bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv)
		{
			return LOSettlement::Sell(P, Inv, SaleId, ItemIds, ULOGameSettings::Get().MarketRate, Payout, Error, false, &bRepeat);
		}, Error);
		ALOCharacter* Seller = PC->GetPawn<ALOCharacter>();
		if (bOk && !bRepeat && Seller)
		{
			ALOCashPile::Drop(Seller, Payout);
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("SELL %s ok=%d payout=%lld currency=%lld %s"), *PC->GetName(), bOk, Payout, PS ? PS->Currency : 0, *Error);
	PC->ClientSaleResult(SaleId, bOk, bOk ? Payout : 0, FText::FromString(Error));
}

#undef LOCTEXT_NAMESPACE
