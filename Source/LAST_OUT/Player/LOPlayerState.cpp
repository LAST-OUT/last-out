#include "Player/LOPlayerState.h"

#include "Engine/GameInstance.h"
#include "GameFramework/GameStateBase.h"
#include "Game/LOGameMode.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOUserSettings.h"
#include "Profile/LOSocial.h"
#include "World/LOBase.h"

ULOUserSettings& ULOUserSettings::Get()
{
	ULOUserSettings* Settings = Cast<ULOUserSettings>(UGameUserSettings::GetGameUserSettings());
	return Settings ? *Settings : *GetMutableDefault<ULOUserSettings>();
}

ALOPlayerState::ALOPlayerState()
{
	SetNetUpdateFrequency(20.f);
}

void ALOPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ALOPlayerState, bSidearm, COND_OwnerOnly);
	DOREPLIFETIME(ALOPlayerState, ShownWeapon);
	DOREPLIFETIME(ALOPlayerState, ShownArmor);
	DOREPLIFETIME(ALOPlayerState, ShownHelmet);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Unlocks, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, HomeTier, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, CellSeconds, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Offences, COND_OwnerOnly);
	DOREPLIFETIME(ALOPlayerState, PlayerRole);
	DOREPLIFETIME(ALOPlayerState, bMaskOn);
	DOREPLIFETIME(ALOPlayerState, bExtracted);
	DOREPLIFETIME(ALOPlayerState, bIncidentActive);
	DOREPLIFETIME_CONDITION(ALOPlayerState, bReturnedAsSettler, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, ZoneId, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Currency, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Bank, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Stash, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, StashRows, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, bBankAccount, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, WashDirty, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, WashClean, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, WashLevel, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, WashCountedAt, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Chips, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, LastPocket, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, LastReturned, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Spins, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Feats, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Cosmetics, COND_OwnerOnly);
	DOREPLIFETIME(ALOPlayerState, WornMask);
	DOREPLIFETIME(ALOPlayerState, WornExtras);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Blackjack, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, CompletedExtractions, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Inventory, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Locker, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, bStarterKitClaimed, COND_OwnerOnly);
	DOREPLIFETIME(ALOPlayerState, Body);
	DOREPLIFETIME(ALOPlayerState, Skin);
	DOREPLIFETIME(ALOPlayerState, Mark);
	DOREPLIFETIME(ALOPlayerState, Style);
	DOREPLIFETIME_CONDITION(ALOPlayerState, HomeWorld, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Vehicles, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, Deliveries, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, ViewedPlot, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, PlotStorage, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, PlotJobs, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, bPlotUsable, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, bPlotManaged, COND_OwnerOnly);
	DOREPLIFETIME(ALOPlayerState, PartyId);
	DOREPLIFETIME(ALOPlayerState, ClanId);
	DOREPLIFETIME(ALOPlayerState, ClanTag);
	DOREPLIFETIME_CONDITION(ALOPlayerState, ClanName, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, PartyMembers, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, ClanMembers, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, SocialInvites, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, bClanAdmin, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, bClanOwner, COND_OwnerOnly);
	DOREPLIFETIME(ALOPlayerState, Heat);
	DOREPLIFETIME(ALOPlayerState, MaskReadyTime);
	DOREPLIFETIME(ALOPlayerState, RankIndex);
	DOREPLIFETIME_CONDITION(ALOPlayerState, RankTickets, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, bShiftOver, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, ShiftEndTime, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, PendingSalary, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOPlayerState, PendingSalaryItems, COND_OwnerOnly);
}

bool ALOPlayerState::IsAllyOf(const FString& Name) const
{
	return !Name.IsEmpty() && (PartyMembers.Contains(Name) || ClanMembers.ContainsByPredicate([&Name](const FString& Entry) { return Entry.EndsWith(TEXT(":") + Name); }));
}

void ALOPlayerState::ApplySocial(const FLOSocialData& Data)
{
	const FString& Key = Profile.PlayerKey;
	const FLOParty* Party = Data.FindParty(Key);
	const FLOClan* Clan = Data.FindClan(Key);
	PartyId = Party ? Party->Id : FGuid();
	PartyMembers = Party ? Party->Members : TArray<FString>();
	ClanId = Clan ? Clan->Id : FGuid();
	ClanTag = Clan ? Clan->Tag : FString();
	ClanName = Clan ? Clan->Name : FString();
	bClanOwner = Clan && Clan->Owner == Key;
	bClanAdmin = Clan && Clan->IsAdmin(Key);
	TArray<FString> Members;
	for (const FString& Member : Clan ? Clan->Members : TArray<FString>())
	{
		Members.Add((Member == Clan->Owner ? TEXT("Owner:") : Clan->IsAdmin(Member) ? TEXT("Admin:") : TEXT("Member:")) + Member);
	}
	ClanMembers = MoveTemp(Members);
	TArray<FString> Invites;
	for (const FLOInvite& Invite : Data.Invites)
	{
		if (Invite.To == Key && Invite.Expires > FDateTime::UtcNow())
		{
			Invites.Add((Invite.bClan ? TEXT("Clan:") : TEXT("Party:")) + Invite.From);
		}
	}
	SocialInvites = MoveTemp(Invites);
}

void ALOPlayerState::MirrorProfile()
{
	Currency = Profile.Currency;
	Chips = Profile.Chips;
	Stash = Profile.Stash;
	StashRows = LOStash::Rows(Profile);
	Feats = Profile.Feats;
	Cosmetics = Profile.Cosmetics;
	if (WornMask != Profile.WornMask)
	{
		WornMask = Profile.WornMask;
		OnRep_Look();
	}
	if (WornExtras != Profile.WornExtras)
	{
		WornExtras = Profile.WornExtras;
		OnRep_Look();
	}
	{
		// The desk keeps counting between saves; show it as of now.
		FLOProfile Counted = Profile;
		LOMoney::Advance(Counted, FDateTime::UtcNow());
		Bank = Counted.Bank;
		bBankAccount = Counted.bBankAccount;
		WashDirty = Counted.WashDirty;
		WashClean = Counted.WashClean;
		WashLevel = Counted.WashLevel;
		const AGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
		WashCountedAt = GameState ? GameState->GetServerWorldTimeSeconds() : 0.0;
	}
	CompletedExtractions = Profile.CompletedExtractions;
	bStarterKitClaimed = Profile.bStarterKitClaimed;
	HomeWorld = Profile.HomeWorld;
	Vehicles = Profile.Vehicles;
	Deliveries = Profile.Deliveries.Num();
	Body = uint8(Profile.Body);
	Skin = uint8(Profile.Skin);
	Mark = uint8(Profile.Mark);
	Style = Profile.Style;
	RankTickets = Profile.RankTickets;
	Unlocks = Profile.Unlocks;
	HomeTier = Profile.HomeTier;
	PendingSalary = Profile.PendingSalary;
	PendingSalaryItems = Profile.PendingSalaryItems.Num();
	Locker.Items = Profile.Locker;
	Locker.Size = ULOGameSettings::Get().LockerGridSize;
}

bool ALOPlayerState::CanTrade(FText& OutReason) const
{
	if (bIncidentActive || Inventory.CountContested() > 0)
	{
		OutReason = NSLOCTEXT("LastOut", "TradeHot", "No deals while you are hot. Extract first.");
		return false;
	}
	if (ULOGameSettings::Get().bMarketRequiresMask)
	{
		OutReason = NSLOCTEXT("LastOut", "TradeMask", "Mask up to sell here.");
		return PlayerRole == ELOPlayerRole::Raider && bMaskOn;
	}
	OutReason = NSLOCTEXT("LastOut", "TradeSettlers", "Trade is for protected Settlers.");
	return IsProtectedSettler();
}

void ALOPlayerState::AdoptProfile(FLOProfile&& InProfile)
{
	Profile = MoveTemp(InProfile);
	bSessionOpen = true;
	Inventory = FLOInventoryData();
	Inventory.Backpack = Profile.Backpack;
	Inventory.RefreshSize(ULOGameSettings::Get().BaseGridSize);
	for (const FLOItemInstance& Item : Profile.Items)
	{
		// Keep the saved layout where it still fits. Never drop an item just because the grid got smaller.
		if (Item.bEquipped || Inventory.CanPlace(Item, Item.Pos, Item.bRotated) || !Inventory.TryAdd(Item))
		{
			Inventory.Items.Add(Item);
		}
	}
	// Left or crashed while on duty: everyone logs in as a Settler, so personal gear comes back now.
	LOSettlement::RestorePersonal(Profile, Inventory, ULOGameSettings::Get().BaseGridSize);
	MirrorProfile();
}

bool ALOPlayerState::Commit(TFunctionRef<bool(FLOProfile&, FLOInventoryData&)> Mutate, FString& OutError, bool bForce)
{
	check(HasAuthority());
	if (!bSessionOpen)
	{
		OutError = TEXT("Session closed.");
		return false;
	}
	FLOProfile NextProfile = Profile;
	FLOInventoryData NextInventory = Inventory;
	if (!Mutate(NextProfile, NextInventory))
	{
		return false;
	}
	LOSettlement::SyncItems(NextProfile, NextInventory);

	const ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
	ULOProfileSubsystem* Profiles = GetGameInstance()->GetSubsystem<ULOProfileSubsystem>();
	const bool bSaved = GameMode && Profiles && Profiles->Commit(NextProfile, GameMode->GetInstanceId(), OutError);
	if (!bSaved)
	{
		UE_LOG(LogLastOut, Error, TEXT("Save failed for %s: %s%s"), *Profile.PlayerKey, *OutError, bForce ? TEXT(" (kept in memory, retried on next save)") : TEXT(""));
		if (!bForce)
		{
			return false;
		}
	}
	Profile = MoveTemp(NextProfile);
	Inventory = MoveTemp(NextInventory);
	MirrorProfile();
	ForceNetUpdate();
	return true;
}

void ALOPlayerState::RenewLease()
{
	FString Error;
	if (bSessionOpen)
	{
		Commit([](FLOProfile&, FLOInventoryData&) { return true; }, Error);
	}
}

bool ALOPlayerState::CloseSession(ULOProfileSubsystem* Profiles)
{
	if (!bSessionOpen)
	{
		return true;
	}
	const ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
	if (!Profiles && GetGameInstance())
	{
		Profiles = GetGameInstance()->GetSubsystem<ULOProfileSubsystem>();
	}
	LOSettlement::SyncItems(Profile, Inventory);
	if (!GameMode || !Profiles || !Profiles->CloseSession(Profile, GameMode->GetInstanceId()))
	{
		return false;
	}
	bSessionOpen = false;
	return true;
}

void ALOPlayerState::SetRole(ELOPlayerRole NewRole, bool bNewMask)
{
	check(HasAuthority());
	if (PlayerRole != NewRole || bMaskOn != bNewMask)
	{
		UE_LOG(LogLastOut, Log, TEXT("ROLE %s -> %s mask=%d"), *GetPlayerName(), *UEnum::GetValueAsString(NewRole), bNewMask);
	}
	PlayerRole = NewRole;
	bMaskOn = bNewMask;
	OnRep_Look();
	ForceNetUpdate();
}

void ALOPlayerState::TrySettleRole()
{
	if (PlayerRole == ELOPlayerRole::Raider && !bMaskOn && !bIncidentActive && Inventory.CountContested() == 0)
	{
		SetRole(ELOPlayerRole::Settler, false);
	}
}

const FLOItemInstance* ALOPlayerState::GetHeldItem() const
{
	if (PlayerRole == ELOPlayerRole::Bluefor)
	{
		return nullptr;
	}
	const FLOItemInstance* First = Inventory.Worn(bSidearm ? ELOGearSlot::Sidearm : ELOGearSlot::Primary);
	return First || bSidearm ? First : Inventory.Worn(ELOGearSlot::Sidearm);
}

FLOWeaponStats ALOPlayerState::GetWeapon() const
{
	FLOWeaponStats Out;
	if (PlayerRole == ELOPlayerRole::Bluefor)
	{
		const FLOBlueforRank& Rank = ULOGameSettings::GetRank(RankIndex);
		Out.Damage = Rank.WeaponDamage;
		Out.Interval = Rank.WeaponInterval;
		Out.bLong = RankIndex >= 1;
		Out.Magazine = Out.bLong ? 30 : 15;
		Out.ReloadSeconds = Out.bLong ? 2.2f : 1.6f;
		Out.Range = ULOGameSettings::Get().WeaponRange;
		return Out;
	}
	const FLOItemInstance* Held = GetHeldItem();
	const FLOItemRow* Row = Held ? ULOGameSettings::FindItem(Held->ItemId) : nullptr;
	if (!Row)
	{
		Out.Damage = ULOGameSettings::Get().WeaponDamage;
		Out.Interval = ULOGameSettings::Get().WeaponInterval;
		Out.Range = ULOGameSettings::Get().WeaponRange;
		return Out;
	}
	Out.Damage = Row->Damage;
	Out.Interval = FMath::Max(0.04f, Row->Interval);
	Out.Pellets = FMath::Clamp(Row->Pellets, 1, 12);
	Out.Spread = Row->Spread;
	Out.Range = Row->Range;
	Out.Magazine = FMath::Max(1, Row->Magazine);
	Out.ReloadSeconds = Row->ReloadSeconds;
	Out.AmmoId = Row->AmmoId;
	Out.Mesh = Row->WornMesh;
	Out.bLong = Row->Slot == ELOGearSlot::Primary;
	return Out;
}

void ALOPlayerState::RefreshShown()
{
	const bool bCop = PlayerRole == ELOPlayerRole::Bluefor;
	const FLOItemInstance* Held = GetHeldItem();
	const FLOItemInstance* Armor = bCop ? nullptr : Inventory.Worn(ELOGearSlot::Armor);
	const FLOItemInstance* Helmet = bCop ? nullptr : Inventory.Worn(ELOGearSlot::Helmet);
	const FName Now[] = { Held ? Held->ItemId : FName(), Armor ? Armor->ItemId : FName(), Helmet ? Helmet->ItemId : FName() };
	if (ShownWeapon != Now[0] || ShownArmor != Now[1] || ShownHelmet != Now[2])
	{
		ShownWeapon = Now[0];
		ShownArmor = Now[1];
		ShownHelmet = Now[2];
		OnRep_Look();
		ForceNetUpdate();
	}
}

void ALOPlayerState::OnRep_Look()
{
	if (ALOCharacter* Character = Cast<ALOCharacter>(GetPawn()))
	{
		Character->RefreshLook();
	}
}
