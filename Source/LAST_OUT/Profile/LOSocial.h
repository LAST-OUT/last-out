// LAST OUT - parties and clans. Keyed by player key, so membership follows players between servers.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LOSocial.generated.h"

USTRUCT()
struct FLOParty
{
	GENERATED_BODY()

	UPROPERTY() FGuid Id;
	/** The first member leads. */
	UPROPERTY() TArray<FString> Members;
};

USTRUCT()
struct FLOClan
{
	GENERATED_BODY()

	UPROPERTY() FGuid Id;
	UPROPERTY() FString Name;
	UPROPERTY() FString Tag;
	UPROPERTY() FString Owner;
	UPROPERTY() TArray<FString> Admins;
	/** Includes the owner and the admins. */
	UPROPERTY() TArray<FString> Members;

	bool IsAdmin(const FString& Key) const { return Key == Owner || Admins.Contains(Key); }
};

USTRUCT()
struct FLOInvite
{
	GENERATED_BODY()

	UPROPERTY() FString From;
	UPROPERTY() FString To;
	UPROPERTY() FGuid GroupId;
	UPROPERTY() bool bClan = false;
	UPROPERTY() FDateTime Expires = FDateTime(0);
};

USTRUCT()
struct FLOSocialData
{
	GENERATED_BODY()

	UPROPERTY() TArray<FLOParty> Parties;
	UPROPERTY() TArray<FLOClan> Clans;
	UPROPERTY() TArray<FLOInvite> Invites;

	FLOParty* FindParty(const FString& Key) { return Parties.FindByPredicate([&Key](const FLOParty& P) { return P.Members.Contains(Key); }); }
	const FLOParty* FindParty(const FString& Key) const { return const_cast<FLOSocialData*>(this)->FindParty(Key); }
	FLOClan* FindClan(const FString& Key) { return Clans.FindByPredicate([&Key](const FLOClan& C) { return C.Members.Contains(Key); }); }
	const FLOClan* FindClan(const FString& Key) const { return const_cast<FLOSocialData*>(this)->FindClan(Key); }
};

UENUM()
enum class ELOSocialAction : uint8
{
	PartyInvite,
	PartyLeave,
	PartyKick,
	ClanCreate,
	ClanInvite,
	ClanLeave,
	ClanKick,
	ClanPromote,
	Accept,
	Decline
};

/** Pure rules, unit tested. Nothing changes on failure. */
namespace LOSocial
{
	static constexpr int32 MaxParty = 4;
	static constexpr int32 MaxClan = 50;

	LAST_OUT_API bool Apply(FLOSocialData& Data, ELOSocialAction Action, const FString& Actor, const FString& Target, const FString& Extra, const FDateTime& Now, FString& OutError);
	/** Same party or same clan. */
	LAST_OUT_API bool AreAllied(const FLOSocialData& Data, const FString& A, const FString& B);
}

/**
 * TEST STORE: one JSON file shared by every local server process, guarded by a named system lock.
 * Production replaces Change and Refresh with a real group service.
 */
UCLASS()
class LAST_OUT_API ULOSocialSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	const FLOSocialData& Get() const { return Data; }
	/** Re-reads the file when another process changed it. */
	void Refresh();
	bool Change(TFunctionRef<bool(FLOSocialData&, FString&)> Mutate, FString& OutError);

private:
	static FString GetPath();
	bool Load(FLOSocialData& Out) const;

	FLOSocialData Data;
	FDateTime LoadedStamp = FDateTime(0);
	/** Revision of Data at the State service (-LOState=). */
	int64 RemoteRev = -1;
};
