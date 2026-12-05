// LAST OUT - server-authoritative role, inventory and profile state. Survives pawn death.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Core/LOTypes.h"
#include "Profile/LOProfile.h"
#include "LOPlayerState.generated.h"

class ALOCharacter;

UCLASS()
class LAST_OUT_API ALOPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ALOPlayerState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") ELOPlayerRole PlayerRole = ELOPlayerRole::Settler;
	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") bool bMaskOn = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bIncidentActive = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bExtracted = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bReturnedAsSettler = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FName ZoneId;

	/** 0 to MaxHeat. Only Raiders carry heat. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") float Heat = 0.f;
	/** Server world time when the mask is on. 0 = not putting one on. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") double MaskReadyTime = 0.0;

	/** Party and clan, copied from the group store every second. Keys double as names until real identity exists. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FGuid PartyId;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FGuid ClanId;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FString ClanTag;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FString ClanName;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<FString> PartyMembers;
	/** "Rank:name" */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<FString> ClanMembers;
	/** "Party:name" or "Clan:name" */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<FString> SocialInvites;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bClanAdmin = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bClanOwner = false;
	bool IsAlly(const ALOPlayerState* Other) const
	{
		return Other && ((PartyId.IsValid() && PartyId == Other->PartyId) || (ClanId.IsValid() && ClanId == Other->ClanId));
	}
	/** By name, for people who may be offline. Only the owning client and the server know the lists. */
	bool IsAllyOf(const FString& Name) const;

	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") uint8 Body = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") uint8 Skin = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") uint8 Mark = 0;
	/** FLOStyle::Pack(): face, hair, colours chosen in the main menu. */
	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") int32 Style = 0;

	// Owner only from here: home, vehicles and the plot being looked at.
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FString HomeWorld;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<FName> Vehicles;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 Deliveries = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TObjectPtr<class ALOPlot> ViewedPlot;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FLOInventoryData PlotStorage;
	/** "Recipe:seconds left" */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<FString> PlotJobs;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bPlotUsable = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bPlotManaged = false;

	/** Server. */
	void ApplySocial(const struct FLOSocialData& Data);

	/** Owner only. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int64 Currency = 0;
	/** Bank and laundering desk, as of the last profile change (see LOMoney). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int64 Bank = 0;
	/** Cash Stash with Rook: what is in it and how many rows are open. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int64 Stash = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 StashRows = 1;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bBankAccount = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int64 WashDirty = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int64 WashClean = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 WashLevel = 0;
	/** Server world time the desk values above were counted at. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") double WashCountedAt = 0.0;
	/** Casino chips, and the last roulette spin: the pocket (-1 = none yet), what came back, and a counter. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int64 Chips = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 LastPocket = -1;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int64 LastReturned = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 Spins = 0;
	/** Operation Board: lifetime feats and claimed cosmetics (owner only). */
	UPROPERTY(Replicated) TArray<FLOFeat> Feats;
	UPROPERTY(Replicated) TArray<FName> Cosmetics;
	/** Board mask shown when masked up; none for the plain mask. Everyone sees it. */
	UPROPERTY(ReplicatedUsing = OnRep_Look) FName WornMask;
	/** Board charm, patch, tattoo and livery on show; everyone sees them. */
	UPROPERTY(ReplicatedUsing = OnRep_Look) TArray<FName> WornExtras;
	/** Blackjack hand as the owner may see it (dealer's hole card hidden). The real hand and deck stay on the server. */
	UPROPERTY(Replicated) FLOBlackjackHand Blackjack;
	FLOBlackjackHand BlackjackHand;
	TArray<uint8> BlackjackShoe;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 CompletedExtractions = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FLOInventoryData Inventory;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FLOInventoryData Locker;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bStarterKitClaimed = false;

	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") int32 RankIndex = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<int32> RankTickets;
	float GetMaxHealth() const { return PlayerRole == ELOPlayerRole::Bluefor ? ULOGameSettings::GetRank(RankIndex).MaxHealth : 100.f; }
	/** Server and owner. Others only see what the Shown names say. */
	FLOWeaponStats GetWeapon() const;
	/** The worn weapon in hand, or null for the street pistol and issue weapons. */
	const FLOItemInstance* GetHeldItem() const;

	/** Which weapon is in hand: false primary, true sidearm. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bSidearm = false;
	/** Worn gear everyone can see, as item ids. */
	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") FName ShownWeapon;
	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") FName ShownArmor;
	UPROPERTY(ReplicatedUsing = OnRep_Look, BlueprintReadOnly, Category = "Last Out") FName ShownHelmet;
	/** Server, every frame: keeps the names above in step with the inventory. */
	void RefreshShown();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<FName> Unlocks;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 HomeTier = 0;
	/** Seconds left in the holding cell. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 CellSeconds = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 Offences = 0;
	double NextForgive = 0.0;

	/** Shift over: no pawn, choosing where to go on the map screen. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bShiftOver = false;
	/** Server world time when the shift ends. 0 = not on shift. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") double ShiftEndTime = 0.0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int64 PendingSalary = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 PendingSalaryItems = 0;
	bool HasSalary() const { return PendingSalary > 0 || PendingSalaryItems > 0; }

	/** Market rule, shared by the prompt and the server. Goods must also come from a completed extraction. */
	bool CanTrade(FText& OutReason) const;

	/** Settlers are protected whenever they have no unresolved raid. */
	UFUNCTION(BlueprintPure, Category = "Last Out")
	bool IsProtectedSettler() const { return PlayerRole == ELOPlayerRole::Settler && !bIncidentActive; }

	// ---- Server only ----

	/** Takes ownership of an opened session. */
	void AdoptProfile(FLOProfile&& InProfile);
	bool HasSession() const { return bSessionOpen; }
	const FLOProfile& GetProfile() const { return Profile; }

	/**
	 * The only way to change saved state. Mutate works on copies; they replace the live data only if it returns
	 * true AND the save succeeds. bForce keeps the live change even if storage is down (used for deaths).
	 */
	bool Commit(TFunctionRef<bool(FLOProfile&, FLOInventoryData&)> Mutate, FString& OutError, bool bForce = false);

	void RenewLease();
	bool CloseSession(class ULOProfileSubsystem* Profiles = nullptr);

	void SetRole(ELOPlayerRole NewRole, bool bNewMask);
	/** An unmasked Raider becomes a Settler only once no incident or contested loot remains. */
	void TrySettleRole();

	double HeatHoldUntil = 0.0;
	bool bShiftWarned = false;
	FGuid IncidentId;
	double IncidentExpiry = 0.0;
	/** Created with the first incident of a run, so a retried extraction settles under the same id. */
	FGuid RunId;
	FVector LastPawnLocation = FVector::ZeroVector;
	FRotator LastPawnRotation = FRotator::ZeroRotator;

private:
	UFUNCTION() void OnRep_Look();
	/** Copies owner-visible profile data into the replicated properties. */
	void MirrorProfile();

	FLOProfile Profile;
	bool bSessionOpen = false;
};
