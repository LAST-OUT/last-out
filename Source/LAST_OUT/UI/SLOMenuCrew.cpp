// LAST OUT - crew page: party and clan.
#include "EngineUtils.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOSocial.h"
#include "Styling/CoreStyle.h"
#include "UI/SLOMenu.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "LastOut"

void SLOMenu::BuildCrew(TSharedRef<SVerticalBox> Root)
{
	BuildTabs(Root);
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const FLinearColor Dim(0.7f, 0.7f, 0.7f);
	auto Send = [this](ELOSocialAction Action, const FString& Target = FString(), const FString& Extra = FString())
	{
		Controller->ServerSocial(uint8(Action), Target, Extra);
	};
	auto AddRow = [this](TSharedRef<SVerticalBox> To, const FString& Name, TArray<TPair<FText, TFunction<void()>>> Actions)
	{
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		To->AddSlot().AutoHeight().Padding(0, 2)[Line];
		Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[MakeMenuText(FText::FromString(Name), 12)];
		for (TPair<FText, TFunction<void()>>& Action : Actions)
		{
			Line->AddSlot().AutoWidth().Padding(6, 0, 0, 0)[MakeButton(Action.Key, MoveTemp(Action.Value))];
		}
	};

	Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("CrewTitle", "CREW"), 20)];
	Root->AddSlot().AutoHeight().Padding(0, 4, 0, 12)[MakeMenuText(LOCTEXT("CrewHelp", "Party and clan members cannot hurt each other and share bases, storage, workshops and vehicles that are set to shared."), 10, Dim)];

	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox);
	TSharedRef<SVerticalBox> Right = SNew(SVerticalBox);
	Root->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(430.f)[Left]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(28, 0, 0, 0)[SNew(SBox).WidthOverride(430.f)[Right]]
	];

	for (const FString& Invite : PS->SocialInvites)
	{
		FString Kind, From;
		Invite.Split(TEXT(":"), &Kind, &From);
		AddRow(Left, FString::Printf(TEXT("%s invites you to their %s"), *From, *Kind.ToLower()), {
			{ LOCTEXT("Join", "Join"), [Send, From, Kind]() { Send(ELOSocialAction::Accept, From, Kind); } },
			{ LOCTEXT("No", "No"), [Send, From, Kind]() { Send(ELOSocialAction::Decline, From, Kind); } } });
	}

	// Party
	Left->AddSlot().AutoHeight().Padding(0, 8, 0, 4)[MakeMenuText(FText::Format(LOCTEXT("PartyHead", "PARTY {0}/{1}"), PS->PartyMembers.Num(), LOSocial::MaxParty), 14, FLinearColor(0.5f, 0.9f, 1.f))];
	const bool bLead = PS->PartyMembers.Num() > 0 && PS->PartyMembers[0] == PS->GetPlayerName();
	for (const FString& Name : PS->PartyMembers)
	{
		TArray<TPair<FText, TFunction<void()>>> Actions;
		if (bLead && Name != PS->GetPlayerName())
		{
			Actions.Emplace(LOCTEXT("Remove", "Remove"), [Send, Name]() { Send(ELOSocialAction::PartyKick, Name); });
		}
		AddRow(Left, Name == PS->PartyMembers[0] ? Name + TEXT("  (leader)") : Name, MoveTemp(Actions));
	}
	if (PS->PartyMembers.Num() > 0)
	{
		Left->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(LOCTEXT("LeaveParty", "Leave party"), [Send]() { Send(ELOSocialAction::PartyLeave); })];
	}

	Left->AddSlot().AutoHeight().Padding(0, 14, 0, 4)[MakeMenuText(LOCTEXT("Nearby", "PLAYERS HERE"), 14)];
	int32 Shown = 0;
	for (TActorIterator<ALOPlayerState> It(Controller->GetWorld()); It && Shown < 12; ++It)
	{
		const FString Name = It->GetPlayerName();
		if (*It == PS || Name.IsEmpty())
		{
			continue;
		}
		++Shown;
		TArray<TPair<FText, TFunction<void()>>> Actions;
		if (!It->PartyId.IsValid())
		{
			Actions.Emplace(LOCTEXT("ToParty", "Party"), [Send, Name]() { Send(ELOSocialAction::PartyInvite, Name); });
		}
		if (PS->bClanAdmin && It->ClanTag.IsEmpty())
		{
			Actions.Emplace(LOCTEXT("ToClan", "Clan"), [Send, Name]() { Send(ELOSocialAction::ClanInvite, Name); });
		}
		AddRow(Left, It->ClanTag.IsEmpty() ? Name : FString::Printf(TEXT("[%s] %s"), *It->ClanTag, *Name), MoveTemp(Actions));
	}
	if (Shown == 0)
	{
		Left->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("Alone", "Nobody else is here."), 11, Dim)];
	}

	// Clan
	if (PS->ClanTag.IsEmpty())
	{
		Right->AddSlot().AutoHeight().Padding(0, 8, 0, 4)[MakeMenuText(LOCTEXT("ClanNone", "CLAN"), 14, FLinearColor(1.f, 0.8f, 0.4f))];
		Right->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[MakeMenuText(FText::Format(LOCTEXT("ClanCost", "Found one for {0} scrip."), FText::AsNumber(ULOGameSettings::Get().ClanPrice)), 11, Dim)];
		TSharedRef<SEditableTextBox> Name = SNew(SEditableTextBox).HintText(LOCTEXT("ClanName", "Clan name")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13));
		TSharedRef<SEditableTextBox> TagBox = SNew(SEditableTextBox).HintText(LOCTEXT("ClanTag", "Tag, 2 to 4 letters")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13));
		Right->AddSlot().AutoHeight().Padding(0, 2)[Name];
		Right->AddSlot().AutoHeight().Padding(0, 2)[TagBox];
		Right->AddSlot().AutoHeight().Padding(0, 6)[MakeButton(LOCTEXT("ClanMake", "Found clan"), [Send, Name, TagBox]() { Send(ELOSocialAction::ClanCreate, Name->GetText().ToString(), TagBox->GetText().ToString()); })];
	}
	else
	{
		Right->AddSlot().AutoHeight().Padding(0, 8, 0, 4)[MakeMenuText(FText::FromString(FString::Printf(TEXT("[%s] %s"), *PS->ClanTag, *PS->ClanName)), 14, FLinearColor(1.f, 0.8f, 0.4f))];
		for (const FString& Entry : PS->ClanMembers)
		{
			FString Rank, Name;
			Entry.Split(TEXT(":"), &Rank, &Name);
			TArray<TPair<FText, TFunction<void()>>> Actions;
			if (PS->bClanOwner && Name != PS->GetPlayerName())
			{
				Actions.Emplace(Rank == TEXT("Admin") ? LOCTEXT("Demote", "Demote") : LOCTEXT("Promote", "Make admin"), [Send, Name]() { Send(ELOSocialAction::ClanPromote, Name); });
			}
			if (PS->bClanAdmin && Name != PS->GetPlayerName() && Rank != TEXT("Owner"))
			{
				Actions.Emplace(LOCTEXT("Remove", "Remove"), [Send, Name]() { Send(ELOSocialAction::ClanKick, Name); });
			}
			AddRow(Right, Rank == TEXT("Member") ? Name : FString::Printf(TEXT("%s  (%s)"), *Name, *Rank.ToLower()), MoveTemp(Actions));
		}
		Right->AddSlot().AutoHeight().Padding(0, 6)[MakeButton(LOCTEXT("LeaveClan", "Leave clan"), [Send]() { Send(ELOSocialAction::ClanLeave); })];
	}
	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeButton(LOCTEXT("Close", "Close"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

#undef LOCTEXT_NAMESPACE
