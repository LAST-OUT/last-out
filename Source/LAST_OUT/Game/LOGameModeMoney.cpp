// LAST OUT - server rules for money: the house laundering desk, the bank counter and ATMs.
//
// Cash in hand (Currency) is at risk: arrest seizes LOMoney::SeizeRate of a criminal's cash. Laundered money in the
// bank is safe, and comes back out as cash at any ATM. The rules themselves are pure (LOMoney in LOProfile.cpp).
#include "Game/LOGameMode.h"

#include "EngineUtils.h"
#include "Interaction/LOInteraction.h"
#include "Player/LOBody.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "World/LOBase.h"
#include "World/LOSafeArea.h"
#include "World/LOWorldActors.h"

#define LOCTEXT_NAMESPACE "LastOut"

/** The desk or terminal the player is standing at, or null. Desks must belong to a plot the player may use. */
static AActor* FindMoneyPlace(UWorld* World, const ALOPlayerController* PC, ELOMoneyPlace Place)
{
	ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	if (!Character || Character->IsDead())
	{
		return nullptr;
	}
	if (Place == ELOMoneyPlace::Desk)
	{
		for (TActorIterator<ALOPlotStation> It(World); It; ++It)
		{
			FText Ignored;
			if (It->Kind == ELOStationKind::Desk && ULOInteractionComponent::IsInRange(Character, *It, 250.f) && It->CanInteract(Character, Ignored))
			{
				return *It;
			}
		}
		return nullptr;
	}
	if (Place == ELOMoneyPlace::Casino)
	{
		for (TActorIterator<ALORouletteTable> It(World); It; ++It)
		{
			if (ULOInteractionComponent::IsInRange(Character, *It, 300.f))
			{
				return *It;
			}
		}
		return nullptr;
	}
	for (TActorIterator<ALOMoneyTerminal> It(World); It; ++It)
	{
		// The bank counter also works as a cash machine.
		if ((Place == ELOMoneyPlace::Atm || It->bBank) && ULOInteractionComponent::IsInRange(Character, *It, 250.f))
		{
			return *It;
		}
	}
	return nullptr;
}

void ALOGameMode::OpenMoney(ALOPlayerController* PC, ELOMoneyPlace Place)
{
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || !PS->HasSession())
	{
		return;
	}
	// Count the desk now so the page shows today's numbers.
	FString Error;
	PS->Commit([](FLOProfile& P, FLOInventoryData&) { LOMoney::Advance(P, FDateTime::UtcNow()); return true; }, Error);
	PC->ClientOpenMoney(uint8(Place));
}

void ALOGameMode::Money(ALOPlayerController* PC, uint8 Action, int64 Amount)
{
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || !PS->HasSession() || Action > uint8(ELOMoneyAction::CashChips))
	{
		return;
	}
	const ELOMoneyAction What = ELOMoneyAction(Action);
	const ELOMoneyPlace Needed = What == ELOMoneyAction::Load || What == ELOMoneyAction::Transfer ? ELOMoneyPlace::Desk
		: What == ELOMoneyAction::OpenAccount ? ELOMoneyPlace::Bank
		: What == ELOMoneyAction::BuyChips || What == ELOMoneyAction::CashChips ? ELOMoneyPlace::Casino : ELOMoneyPlace::Atm;
	AActor* Where = FindMoneyPlace(GetWorld(), PC, Needed);
	if (!Where)
	{
		PC->ClientNotify(Needed == ELOMoneyPlace::Desk ? LOCTEXT("MoneyDesk", "Use the laundering desk in your house.")
			: Needed == ELOMoneyPlace::Bank ? LOCTEXT("MoneyBank", "Accounts are opened at the bank counter in Ashford Reach.")
			: Needed == ELOMoneyPlace::Casino ? LOCTEXT("MoneyCasino", "Chips are sold at the roulette table in the safe area's casino.") : LOCTEXT("MoneyAtm", "Find an ATM."));
		return;
	}
	const ALOPlotStation* Desk = Cast<ALOPlotStation>(Where);
	const int32 Machines = Desk && Desk->Plot ? Desk->Plot->LaunderLevel : 0;
	const bool bWanted = !PS->IsProtectedSettler();
	const FDateTime Now = FDateTime::UtcNow();
	int64 Moved = 0;
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData&)
	{
		switch (What)
		{
		case ELOMoneyAction::Load:
			Moved = Amount <= 0 ? P.Currency : Amount;
			return LOMoney::Load(P, Amount, Machines, Now, Error);
		case ELOMoneyAction::Transfer:
			if (!LOMoney::Transfer(P, Now, Moved, Error))
			{
				return false;
			}
			LOBoard::AddFeat(P, LOBoard::Laundered, Moved);
			return true;
		case ELOMoneyAction::OpenAccount:
			Moved = LOMoney::AccountPrice;
			return LOMoney::OpenAccount(P, bWanted, Error);
		case ELOMoneyAction::BuyChips:
			return LOCasino::Buy(P, Amount, Moved, Error);
		case ELOMoneyAction::CashChips:
			return LOCasino::CashOut(P, Amount, Moved, Error);
		default:
			return LOMoney::Withdraw(P, Amount, Moved, Error);
		}
	}, Error);
	UE_LOG(LogLastOut, Log, TEXT("MONEY %s action=%d amount=%lld ok=%d moved=%lld %s"), *PS->GetPlayerName(), Action, Amount, bOk, Moved, *Error);
	if (!bOk)
	{
		PC->ClientNotify(FText::FromString(Error));
		return;
	}
	const FText Sum = FText::AsNumber(Moved);
	PC->ClientNotify(What == ELOMoneyAction::Load ? FText::Format(LOCTEXT("Loaded", "${0} in the counting machines."), Sum)
		: What == ELOMoneyAction::Transfer ? FText::Format(LOCTEXT("Transferred", "${0} clean, sent to your bank account."), Sum)
		: What == ELOMoneyAction::OpenAccount ? LOCTEXT("Opened", "Bank account open. Launder at home, then Transfer.")
		: What == ELOMoneyAction::BuyChips ? FText::Format(LOCTEXT("ChipsBought", "${0} in chips."), Sum)
		: What == ELOMoneyAction::CashChips ? FText::Format(LOCTEXT("ChipsCashed", "${0} in chips cashed out."), Sum)
		: FText::Format(LOCTEXT("Withdrawn", "${0} withdrawn."), Sum));
}

void ALOGameMode::CashStash(ALOPlayerController* PC, uint8 Action, int64 Amount)
{
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || !PS->HasSession() || Action > uint8(ELOStashAction::AddRow))
	{
		return;
	}
	if (!IsAt(PC, ALOSafeDesk::StaticClass()))
	{
		PC->ClientNotify(LOCTEXT("StashWhere", "The Cash Stash terminal is in the safe area."));
		return;
	}
	const ELOStashAction What = ELOStashAction(Action);
	int64 Moved = 0;
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData&)
	{
		switch (What)
		{
		case ELOStashAction::Deposit: return LOStash::Deposit(P, Amount, Moved, Error);
		case ELOStashAction::Take: return LOStash::Take(P, Amount, Moved, Error);
		default: return LOStash::AddRow(P, Moved, Error);
		}
	}, Error);
	UE_LOG(LogLastOut, Log, TEXT("STASH %s action=%d amount=%lld ok=%d moved=%lld stash=%lld rows=%d %s"), *PS->GetPlayerName(), Action, Amount, bOk, Moved, PS->GetProfile().Stash, LOStash::Rows(PS->GetProfile()), *Error);
	if (!bOk)
	{
		PC->ClientNotify(FText::FromString(Error));
		return;
	}
	const FText Sum = FText::AsNumber(Moved);
	PC->ClientNotify(What == ELOStashAction::Deposit ? FText::Format(LOCTEXT("Stashed", "${0} in the stash. Safe from any arrest."), Sum)
		: What == ELOStashAction::Take ? FText::Format(LOCTEXT("Unstashed", "${0} out of the stash. It is at risk again."), Sum)
		: FText::Format(LOCTEXT("StashRow", "Another row opened for ${0}."), Sum));
}

void ALOGameMode::Wardrobe(ALOPlayerController* PC, int32 Style)
{
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	ALOCharacter* Character = PC ? PC->GetPawn<ALOCharacter>() : nullptr;
	if (!PS || !PS->HasSession() || !Character || Character->IsDead())
	{
		return;
	}
	bool bNear = false;
	for (TActorIterator<ALOPlotStation> It(GetWorld()); It && !bNear; ++It)
	{
		FText Ignored;
		bNear = It->Kind == ELOStationKind::Wardrobe && ULOInteractionComponent::IsInRange(Character, *It, 300.f) && It->CanInteract(Character, Ignored);
	}
	if (!bNear)
	{
		PC->ClientNotify(LOCTEXT("WardrobeAway", "Change clothes at the wardrobe in your house."));
		return;
	}
	// Only hair and clothes change here; the face and eyes stay as made in the main menu.
	const FLOStyle Wanted = FLOStyle::Unpack(Style);
	FString Error;
	const bool bOk = PS->Commit([&Wanted](FLOProfile& P, FLOInventoryData&)
	{
		FLOStyle Now = FLOStyle::Unpack(P.Style);
		Now.Hair = Wanted.Hair;
		Now.HairColor = Wanted.HairColor;
		Now.Beard = Wanted.Beard;
		Now.Top = Wanted.Top;
		Now.Bottom = Wanted.Bottom;
		const int32 Packed = Now.Pack();
		const bool bChanged = Packed != P.Style;
		P.Style = Packed;
		return bChanged;
	}, Error);
	UE_LOG(LogLastOut, Log, TEXT("WARDROBE %s ok=%d style=%d"), *PS->GetPlayerName(), bOk, PS->Style);
}

void ALOGameMode::AddFeat(ALOPlayerState* PS, FName Feat, int64 By)
{
	if (!PS || !PS->HasSession() || Feat.IsNone() || By <= 0)
	{
		return;
	}
	// Lifetime counters only add; if storage is down the change is kept live and saved with the next commit.
	FString Error;
	PS->Commit([Feat, By](FLOProfile& P, FLOInventoryData&) { LOBoard::AddFeat(P, Feat, By); return true; }, Error, true);
	UE_LOG(LogLastOut, Log, TEXT("FEAT %s %s +%lld = %lld"), *PS->GetPlayerName(), *Feat.ToString(), By, LOBoard::Feat(PS->Feats, Feat));
}

void ALOGameMode::ClaimBoard(ALOPlayerController* PC, int32 Step)
{
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	ALOCharacter* Character = PC ? PC->GetPawn<ALOCharacter>() : nullptr;
	if (!PS || !PS->HasSession() || !Character || Character->IsDead())
	{
		return;
	}
	bool bNear = false;
	for (TActorIterator<ALOPlotStation> It(GetWorld()); It && !bNear; ++It)
	{
		FText Ignored;
		bNear = It->Kind == ELOStationKind::Board && ULOInteractionComponent::IsInRange(Character, *It, 300.f) && It->CanInteract(Character, Ignored);
	}
	if (!bNear)
	{
		PC->ClientNotify(LOCTEXT("BoardAway", "Rewards are claimed at the Operation Board in your house."));
		return;
	}
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData&) { return LOBoard::Claim(P, Step, Error); }, Error);
	UE_LOG(LogLastOut, Log, TEXT("BOARD %s step=%d ok=%d %s"), *PS->GetPlayerName(), Step, bOk, *Error);
	PC->ClientNotify(bOk ? LOCTEXT("BoardClaimed", "Reward claimed. It stays with you through every wipe.") : FText::FromString(Error));
}

void ALOGameMode::Barter(ALOPlayerController* PC, int32 Deal)
{
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	ALOCharacter* Character = PC ? PC->GetPawn<ALOCharacter>() : nullptr;
	if (!PS || !PS->HasSession() || !Character || Character->IsDead())
	{
		return;
	}
	bool bNear = false;
	for (TActorIterator<ALOBarterDoor> It(GetWorld()); It && !bNear; ++It)
	{
		FText Ignored;
		bNear = ULOInteractionComponent::IsInRange(Character, *It, 300.f) && It->CanInteract(Character, Ignored);
	}
	if (!bNear)
	{
		PC->ClientNotify(LOCTEXT("BarterAway", "Deals are made at the barter door in the safe area."));
		return;
	}
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv) { return LOBarter::Make(P, Inv, Deal, Error); }, Error);
	UE_LOG(LogLastOut, Log, TEXT("BARTER %s deal=%d ok=%d %s"), *PS->GetPlayerName(), Deal, bOk, *Error);
	const FLOItemRow* Row = bOk ? ULOGameSettings::FindItem(LOBarter::Deals()[Deal].Result) : nullptr;
	PC->ClientNotify(bOk ? FText::Format(LOCTEXT("BarterDone", "Deal made: {0}."), Row ? Row->DisplayName : FText::FromName(LOBarter::Deals()[Deal].Result)) : FText::FromString(Error));
}

void ALOGameMode::Blackjack(ALOPlayerController* PC, uint8 Action, int64 Stake)
{
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	ALOCharacter* Character = PC ? PC->GetPawn<ALOCharacter>() : nullptr;
	if (!PS || !PS->HasSession() || !Character || Action > uint8(ELOBlackjackAction::Double))
	{
		return;
	}
	bool bNear = false;
	for (TActorIterator<ALOBlackjackTable> It(GetWorld()); It && !bNear; ++It)
	{
		FText Ignored;
		bNear = ULOInteractionComponent::IsInRange(Character, *It, 300.f) && It->CanInteract(Character, Ignored);
	}
	if (!bNear)
	{
		PC->ClientNotify(LOCTEXT("BlackjackAway", "Step up to the blackjack table."));
		return;
	}
	// The server shuffles. A test can fix the deck with -LOBlackjackSeed=N (test hooks only).
	static FRandomStream Rng(FPlatformTime::Cycles());
	int32 Seed = 0;
	if (Action == uint8(ELOBlackjackAction::Deal) && FParse::Param(FCommandLine::Get(), TEXT("LOTestHooks")) && FParse::Value(FCommandLine::Get(), TEXT("-LOBlackjackSeed="), Seed))
	{
		Rng.Initialize(Seed);
	}
	FLOBlackjackHand Hand = PS->BlackjackHand;
	TArray<uint8> Shoe = PS->BlackjackShoe;
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData&)
	{
		if (!LOBlackjack::Act(P, Hand, Shoe, ELOBlackjackAction(Action), Stake, Rng, Error))
		{
			return false;
		}
		LOBoard::AddFeat(P, LOBoard::CasinoWins, Hand.bDone && Hand.Returned > Hand.Stake ? 1 : 0);
		return true;
	}, Error);
	UE_LOG(LogLastOut, Log, TEXT("BLACKJACK %s action=%d ok=%d player=%d dealer=%d done=%d stake=%lld returned=%lld %s"), *PS->GetPlayerName(), Action, bOk,
		LOBlackjack::Value(Hand.Player), LOBlackjack::Value(Hand.Dealer), Hand.bDone, Hand.Stake, Hand.Returned, *Error);
	if (!bOk)
	{
		PC->ClientNotify(FText::FromString(Error));
		return;
	}
	PS->BlackjackHand = Hand;
	PS->BlackjackShoe = Shoe;
	PS->Blackjack = LOBlackjack::Shown(Hand);
	PS->ForceNetUpdate();
	if (Hand.bDone)
	{
		const int32 Mine = LOBlackjack::Value(Hand.Player), Theirs = LOBlackjack::Value(Hand.Dealer);
		PC->ClientNotify(Hand.Returned > Hand.Stake ? FText::Format(LOCTEXT("BjWin", "{0} against {1}. You win ${2}."), Mine, Theirs, FText::AsNumber(Hand.Returned - Hand.Stake))
			: Hand.Returned == Hand.Stake ? FText::Format(LOCTEXT("BjPush", "{0} against {1}. A push: your stake back."), Mine, Theirs)
			: FText::Format(LOCTEXT("BjLose", "{0} against {1}. The house takes ${2}."), Mine, Theirs, FText::AsNumber(Hand.Stake)));
	}
}

void ALOGameMode::Roulette(ALOPlayerController* PC, uint8 Bet, int32 Pick, int64 Stake)
{
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || !PS->HasSession() || Bet > uint8(ELORouletteBet::Dozen))
	{
		return;
	}
	if (!FindMoneyPlace(GetWorld(), PC, ELOMoneyPlace::Casino))
	{
		PC->ClientNotify(LOCTEXT("RouletteAway", "Step up to the roulette table."));
		return;
	}
	// The server spins. A test can fix the pocket with -LORoulettePocket=N (test hooks only).
	int32 Pocket = FMath::RandRange(0, 36);
	int32 Forced = -1;
	if (FParse::Param(FCommandLine::Get(), TEXT("LOTestHooks")) && FParse::Value(FCommandLine::Get(), TEXT("-LORoulettePocket="), Forced) && Forced >= 0 && Forced <= 36)
	{
		Pocket = Forced;
	}
	int64 Returned = 0;
	FString Error;
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData&)
	{
		if (!LOCasino::Spin(P, ELORouletteBet(Bet), Pick, Stake, Pocket, Returned, Error))
		{
			return false;
		}
		LOBoard::AddFeat(P, LOBoard::CasinoWins, Returned > 0 ? 1 : 0);
		return true;
	}, Error);
	UE_LOG(LogLastOut, Log, TEXT("ROULETTE %s bet=%d pick=%d stake=%lld ok=%d pocket=%d returned=%lld %s"), *PS->GetPlayerName(), Bet, Pick, Stake, bOk, Pocket, Returned, *Error);
	if (!bOk)
	{
		PC->ClientNotify(FText::FromString(Error));
		return;
	}
	PS->LastPocket = Pocket;
	PS->LastReturned = Returned;
	++PS->Spins;
	const FText Colour = Pocket == 0 ? LOCTEXT("Green", "green") : LOCasino::IsRed(Pocket) ? LOCTEXT("Red", "red") : LOCTEXT("Black", "black");
	PC->ClientNotify(Returned > 0 ? FText::Format(LOCTEXT("RouletteWin", "{0} {1}. You win ${2}."), Pocket, Colour, FText::AsNumber(Returned - Stake))
		: FText::Format(LOCTEXT("RouletteLose", "{0} {1}. The house takes ${2}."), Pocket, Colour, FText::AsNumber(Stake)));
}

#undef LOCTEXT_NAMESPACE
