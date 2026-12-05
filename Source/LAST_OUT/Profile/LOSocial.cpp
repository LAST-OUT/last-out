#include "Profile/LOSocial.h"

#include "Core/LOTypes.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/LOStateClient.h"

static void RemoveFromClan(FLOSocialData& Data, const FGuid& ClanId, const FString& Key)
{
	FLOClan* Clan = Data.Clans.FindByPredicate([&ClanId](const FLOClan& C) { return C.Id == ClanId; });
	if (!Clan)
	{
		return;
	}
	Clan->Members.Remove(Key);
	Clan->Admins.Remove(Key);
	if (Clan->Members.IsEmpty())
	{
		Data.Clans.RemoveAll([&ClanId](const FLOClan& C) { return C.Id == ClanId; });
	}
	else if (Clan->Owner == Key)
	{
		Clan->Owner = Clan->Admins.IsEmpty() ? Clan->Members[0] : Clan->Admins[0];
		Clan->Admins.Remove(Clan->Owner);
	}
}

static void RemoveFromParty(FLOSocialData& Data, const FGuid& PartyId, const FString& Key)
{
	if (FLOParty* Party = Data.Parties.FindByPredicate([&PartyId](const FLOParty& P) { return P.Id == PartyId; }))
	{
		Party->Members.Remove(Key);
		if (Party->Members.Num() < 2)
		{
			Data.Parties.RemoveAll([&PartyId](const FLOParty& P) { return P.Id == PartyId; });
		}
	}
}

bool LOSocial::AreAllied(const FLOSocialData& Data, const FString& A, const FString& B)
{
	const FLOParty* Party = Data.FindParty(A);
	const FLOClan* Clan = Data.FindClan(A);
	return A == B || (Party && Party->Members.Contains(B)) || (Clan && Clan->Members.Contains(B));
}

bool LOSocial::Apply(FLOSocialData& Data, ELOSocialAction Action, const FString& Actor, const FString& Target, const FString& Extra, const FDateTime& Now, FString& OutError)
{
	Data.Invites.RemoveAll([&Now](const FLOInvite& I) { return I.Expires < Now; });
	FLOParty* Party = Data.FindParty(Actor);
	FLOClan* Clan = Data.FindClan(Actor);
	auto Invite = [&](const FGuid& GroupId, bool bClan)
	{
		Data.Invites.RemoveAll([&](const FLOInvite& I) { return I.To == Target && I.GroupId == GroupId; });
		FLOInvite& New = Data.Invites.AddDefaulted_GetRef();
		New.From = Actor;
		New.To = Target;
		New.GroupId = GroupId;
		New.bClan = bClan;
		New.Expires = Now + FTimespan::FromMinutes(5);
	};

	switch (Action)
	{
	case ELOSocialAction::PartyInvite:
		if (Target.IsEmpty() || Target == Actor || Data.FindParty(Target))
		{
			OutError = TEXT("They are already in a party.");
			return false;
		}
		if (Party && Party->Members.Num() >= MaxParty)
		{
			OutError = TEXT("Your party is full.");
			return false;
		}
		// The party itself is made when someone accepts, so declined invites leave nothing behind.
		Invite(Party ? Party->Id : FGuid(), false);
		return true;

	case ELOSocialAction::PartyLeave:
		if (!Party)
		{
			OutError = TEXT("You are not in a party.");
			return false;
		}
		RemoveFromParty(Data, Party->Id, Actor);
		return true;

	case ELOSocialAction::PartyKick:
		if (!Party || Party->Members[0] != Actor || Target == Actor || !Party->Members.Contains(Target))
		{
			OutError = TEXT("Only the party leader can do that.");
			return false;
		}
		RemoveFromParty(Data, Party->Id, Target);
		return true;

	case ELOSocialAction::ClanCreate:
	{
		const FString Name = Target.TrimStartAndEnd();
		const FString Tag = Extra.TrimStartAndEnd().ToUpper();
		auto IsPlain = [](const FString& Text)
		{
			for (const TCHAR C : Text)
			{
				if (!FChar::IsAlnum(C) && C != ' ')
				{
					return false;
				}
			}
			return true;
		};
		if (Clan)
		{
			OutError = TEXT("Leave your clan first.");
			return false;
		}
		if (Name.Len() < 3 || Name.Len() > 24 || Tag.Len() < 2 || Tag.Len() > 4 || !IsPlain(Name) || !IsPlain(Tag) || Tag.Contains(TEXT(" ")))
		{
			OutError = TEXT("Name 3 to 24 letters, tag 2 to 4 letters.");
			return false;
		}
		if (Data.Clans.ContainsByPredicate([&](const FLOClan& C) { return C.Name.Equals(Name, ESearchCase::IgnoreCase) || C.Tag == Tag; }))
		{
			OutError = TEXT("That name or tag is taken.");
			return false;
		}
		FLOClan& New = Data.Clans.AddDefaulted_GetRef();
		New.Id = FGuid::NewGuid();
		New.Name = Name;
		New.Tag = Tag;
		New.Owner = Actor;
		New.Members.Add(Actor);
		return true;
	}

	case ELOSocialAction::ClanInvite:
		if (!Clan || !Clan->IsAdmin(Actor))
		{
			OutError = TEXT("Only clan admins can invite.");
			return false;
		}
		if (Target.IsEmpty() || Data.FindClan(Target) || Clan->Members.Num() >= MaxClan)
		{
			OutError = TEXT("They are in a clan already, or yours is full.");
			return false;
		}
		Invite(Clan->Id, true);
		return true;

	case ELOSocialAction::ClanLeave:
		if (!Clan)
		{
			OutError = TEXT("You are not in a clan.");
			return false;
		}
		RemoveFromClan(Data, Clan->Id, Actor);
		return true;

	case ELOSocialAction::ClanKick:
		if (!Clan || !Clan->IsAdmin(Actor) || Target == Actor || Target == Clan->Owner || !Clan->Members.Contains(Target) || (Clan->IsAdmin(Target) && Actor != Clan->Owner))
		{
			OutError = TEXT("You cannot remove them.");
			return false;
		}
		RemoveFromClan(Data, Clan->Id, Target);
		return true;

	case ELOSocialAction::ClanPromote:
		if (!Clan || Clan->Owner != Actor || Target == Actor || !Clan->Members.Contains(Target))
		{
			OutError = TEXT("Only the clan owner can change ranks.");
			return false;
		}
		if (Clan->Admins.Remove(Target) == 0)
		{
			Clan->Admins.Add(Target);
		}
		return true;

	case ELOSocialAction::Accept:
	case ELOSocialAction::Decline:
	{
		// Target is who sent it, Extra says which kind.
		const bool bClan = Extra == TEXT("Clan");
		const int32 Index = Data.Invites.IndexOfByPredicate([&](const FLOInvite& I) { return I.To == Actor && I.From == Target && I.bClan == bClan; });
		if (Index == INDEX_NONE)
		{
			OutError = TEXT("That invite has run out.");
			return false;
		}
		const FLOInvite Found = Data.Invites[Index];
		Data.Invites.RemoveAt(Index);
		if (Action == ELOSocialAction::Decline)
		{
			return true;
		}
		if (bClan)
		{
			FLOClan* Into = Data.Clans.FindByPredicate([&](const FLOClan& C) { return C.Id == Found.GroupId; });
			if (Clan || !Into || Into->Members.Num() >= MaxClan)
			{
				OutError = TEXT("You cannot join that clan.");
				return false;
			}
			Into->Members.Add(Actor);
			return true;
		}
		FLOParty* Into = Data.FindParty(Found.From);
		if (Party || (Into && Into->Members.Num() >= MaxParty) || (Found.GroupId.IsValid() && (!Into || Into->Id != Found.GroupId)))
		{
			OutError = TEXT("You cannot join that party.");
			return false;
		}
		if (!Into)
		{
			Into = &Data.Parties.AddDefaulted_GetRef();
			Into->Id = FGuid::NewGuid();
			Into->Members.Add(Found.From);
		}
		Into->Members.Add(Actor);
		return true;
	}
	}
	return false;
}

// ---------------------------------------------------------------- Store

FString ULOSocialSubsystem::GetPath()
{
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("LastOut"), TEXT("Social.json")));
}

bool ULOSocialSubsystem::Load(FLOSocialData& Out) const
{
	FString Text;
	if (!IFileManager::Get().FileExists(*GetPath()))
	{
		Out = FLOSocialData();
		return true;
	}
	Out = FLOSocialData();
	return FFileHelper::LoadFileToString(Text, *GetPath()) && FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Out);
}

void ULOSocialSubsystem::Refresh()
{
	if (LOState::IsRemote())
	{
		// Only the revision travels when nothing changed.
		FString Text, Error;
		int64 Rev = 0;
		bool bChanged = false;
		FLOSocialData Next;
		if (LOState::GetDoc(TEXT("social"), Text, Rev, Error, RemoteRev, &bChanged) && bChanged && (Text.IsEmpty() || FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Next)))
		{
			Data = MoveTemp(Next);
			RemoteRev = Rev;
		}
		return;
	}
	const FDateTime Stamp = IFileManager::Get().GetTimeStamp(*GetPath());
	if (Stamp != LoadedStamp)
	{
		FLOSocialData Next;
		if (Load(Next))
		{
			Data = MoveTemp(Next);
			LoadedStamp = Stamp;
		}
	}
}

bool ULOSocialSubsystem::Change(TFunctionRef<bool(FLOSocialData&, FString&)> Mutate, FString& OutError)
{
	if (LOState::IsRemote())
	{
		// Read, change, write back only if nobody else wrote in between; otherwise start again from their version.
		for (int32 Attempt = 0; Attempt < 4; ++Attempt)
		{
			FString Text;
			int64 Rev = 0;
			FLOSocialData Next;
			if (!LOState::GetDoc(TEXT("social"), Text, Rev, OutError) || (!Text.IsEmpty() && !FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Next)))
			{
				OutError = TEXT("Groups are unavailable. Try again.");
				return false;
			}
			if (!Mutate(Next, OutError))
			{
				return false;
			}
			int64 NewRev = 0;
			bool bConflict = false;
			if (!FJsonObjectConverter::UStructToJsonObjectString(Next, Text))
			{
				OutError = TEXT("Groups are unavailable. Try again.");
				return false;
			}
			if (LOState::PutDoc(TEXT("social"), Text, Rev, NewRev, bConflict, OutError))
			{
				Data = MoveTemp(Next);
				RemoteRev = NewRev;
				return true;
			}
			if (!bConflict)
			{
				return false;
			}
			OutError.Reset();
		}
		OutError = TEXT("Groups are busy. Try again.");
		return false;
	}
	FSystemWideCriticalSection Lock(TEXT("LastOutSocialStore"), FTimespan::FromSeconds(2));
	FLOSocialData Next;
	if (!Lock.IsValid() || !Load(Next))
	{
		OutError = TEXT("Groups are unavailable. Try again.");
		return false;
	}
	if (!Mutate(Next, OutError))
	{
		return false;
	}
	FString Text;
	const FString Temp = GetPath() + TEXT(".") + FGuid::NewGuid().ToString() + TEXT(".tmp");
	if (!FJsonObjectConverter::UStructToJsonObjectString(Next, Text) ||
		!FFileHelper::SaveStringToFile(Text, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
		!IFileManager::Get().Move(*GetPath(), *Temp, true, true))
	{
		IFileManager::Get().Delete(*Temp, false, true, true);
		OutError = TEXT("Groups are unavailable. Try again.");
		return false;
	}
	Data = MoveTemp(Next);
	LoadedStamp = FDateTime(0); // Re-read next second, in case another process wrote within the same timestamp.
	return true;
}
