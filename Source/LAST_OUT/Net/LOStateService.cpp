#include "Net/LOStateService.h"

#include "Core/LOTypes.h"
#include "HAL/FileManager.h"
#include "HttpPath.h"
#include "HttpServerModule.h"
#include "HttpServerRequest.h"
#include "HttpServerResponse.h"
#include "IHttpRouter.h"
#include "JsonObjectConverter.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Net/LOStateClient.h"
#include "Profile/LOSocial.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

// ---------------------------------------------------------------- Matchmaking (pure, unit tested)

namespace LOMatch
{
	int32 Count(const FInstance& Instance, const TArray<FSeat>& Seats, double Now)
	{
		int32 Total = Instance.Players.Num();
		for (const FSeat& Seat : Seats)
		{
			if (Seat.Instance == Instance.Id && Seat.Expires > Now && !Instance.Players.Contains(Seat.Key))
			{
				++Total;
			}
		}
		return Total;
	}

	FString Choose(const FLocation& Where, const TArray<FInstance>& Instances, const TArray<FSeat>& Seats, const TArray<FString>& Party, const FString& Key, const TArray<FString>& Avoid, double Now, bool& bStart)
	{
		bStart = false;
		auto Usable = [&](const FInstance& I)
		{
			return I.Location == Where.Id && I.bReady && !I.bStopping && !Avoid.Contains(I.Id) && !Avoid.Contains(I.Address);
		};
		// 1. Your party is already in (or on its way to) a copy: go there.
		for (const FInstance& I : Instances)
		{
			if (!Usable(I))
			{
				continue;
			}
			for (const FString& Mate : Party)
			{
				const bool bThere = Mate != Key && (I.Players.Contains(Mate) || Seats.ContainsByPredicate([&](const FSeat& S) { return S.Key == Mate && S.Instance == I.Id && S.Expires > Now; }));
				if (bThere && Count(I, Seats, Now) < Where.Cap + PartySlack)
				{
					return I.Id;
				}
			}
		}
		// 2. The fullest copy that still has room for the whole party.
		const int32 Size = FMath::Max(1, Party.Num());
		const FInstance* Best = nullptr;
		int32 BestCount = -1;
		for (const FInstance& I : Instances)
		{
			const int32 Here = Count(I, Seats, Now) - (I.Players.Contains(Key) ? 1 : 0);
			if (Usable(I) && Here + Size <= Where.Cap && Here > BestCount)
			{
				Best = &I;
				BestCount = Here;
			}
		}
		if (Best)
		{
			return Best->Id;
		}
		// 3. Nothing fits: a new copy, if the location allows another.
		int32 Copies = 0;
		for (const FInstance& I : Instances)
		{
			Copies += I.Location == Where.Id && !I.bStopping ? 1 : 0;
		}
		bStart = Copies < Where.Max;
		return FString();
	}
}

// ---------------------------------------------------------------- Service

static FString ToText(const TSharedRef<FJsonObject>& Object)
{
	FString Text;
	FJsonSerializer::Serialize(Object, TJsonWriterFactory<>::Create(&Text));
	return Text;
}

static TArray<FString> Strings(const TSharedPtr<FJsonObject>& In, const TCHAR* Field)
{
	TArray<FString> Out;
	const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
	if (In.IsValid() && In->TryGetArrayField(Field, Values))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			Out.Add(Value->AsString());
		}
	}
	return Out;
}

bool ULOStateService::ShouldCreateSubsystem(UObject* Outer) const
{
	return FParse::Param(FCommandLine::Get(), TEXT("LOStateService")) && Super::ShouldCreateSubsystem(Outer);
}

void ULOStateService::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const TCHAR* Cmd = FCommandLine::Get();
	FParse::Value(Cmd, TEXT("LOStateName="), StateName);
	FParse::Value(Cmd, TEXT("LOStatePort="), Port);
	FParse::Value(Cmd, TEXT("LOPublicHost="), PublicHost);
	FParse::Value(Cmd, TEXT("LOFirstPort="), NextPort);
	FParse::Value(Cmd, TEXT("LOEmptySeconds="), EmptySeconds);
	FParse::Value(Cmd, TEXT("LOSpawnArgs="), SpawnArgs, false);
	SpawnArgs.TrimQuotesInline();
	// Copies started below inherit the environment, so they hold the key without it showing on their command line.
	if (!LOState::Key().IsEmpty())
	{
		FPlatformMisc::SetEnvironmentVar(TEXT("LO_STATE_KEY"), *LOState::Key());
	}

	// Hub and city are copied as they fill; the Outskirts is one persistent copy per State for now.
	Locations = {
		{ TEXT("BlackPerch"), TEXT("L_BlackPerch"), 24, 1, 20 },
		{ TEXT("RavensGate"), TEXT("L_RavensGate_Slice"), 20, 1, 20 },
		{ TEXT("Outskirts"), TEXT("L_Outskirts"), 64, 1, 1 },
	};
	for (LOMatch::FLocation& Where : Locations)
	{
		FParse::Value(Cmd, *FString::Printf(TEXT("LOCap_%s="), *Where.Id), Where.Cap);
		FParse::Value(Cmd, *FString::Printf(TEXT("LOMin_%s="), *Where.Id), Where.Min);
		FParse::Value(Cmd, *FString::Printf(TEXT("LOMax_%s="), *Where.Id), Where.Max);
		Where.Cap = FMath::Max(1, Where.Cap);
		Where.Max = FMath::Max(1, Where.Max);
		Where.Min = FMath::Clamp(Where.Min, 0, Where.Max);
	}

	Router = FHttpServerModule::Get().GetHttpRouter(Port, true);
	if (!Router.IsValid())
	{
		UE_LOG(LogLastOut, Error, TEXT("STATE could not listen on port %d"), Port);
		return;
	}
	// Players' clients join through /travel and read /status; everything that touches saves or servers needs the key.
	Bind(TEXT("/instance/register"), true, [this](const TSharedPtr<FJsonObject>& In) { return Register(In); });
	Bind(TEXT("/instance/beat"), true, [this](const TSharedPtr<FJsonObject>& In) { return Beat(In); });
	Bind(TEXT("/travel"), false, [this](const TSharedPtr<FJsonObject>& In) { return Travel(In); });
	Bind(TEXT("/status"), false, [this](const TSharedPtr<FJsonObject>& In) { return Status(In); });
	Bind(TEXT("/doc/get"), true, [this](const TSharedPtr<FJsonObject>& In) { return GetDoc(In); });
	Bind(TEXT("/doc/put"), true, [this](const TSharedPtr<FJsonObject>& In) { return PutDoc(In); });
	if (LOState::Key().IsEmpty())
	{
		UE_LOG(LogLastOut, Warning, TEXT("STATE has no key (-LOStateKey=): anyone who can reach port %d can read and write saves. Fine for local play only."), Port);
	}
	FHttpServerModule::Get().StartAllListeners();
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULOStateService::Tick), 1.f);
	UE_LOG(LogLastOut, Display, TEXT("STATE %s listening on %d"), *StateName, Port);
}

void ULOStateService::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	for (const FHttpRouteHandle& Route : Routes)
	{
		if (Router.IsValid())
		{
			Router->UnbindRoute(Route);
		}
	}
	Routes.Reset();
	// Copies this State started go with it.
	for (FRunning& One : Running)
	{
		if (One.Process.IsValid())
		{
			FPlatformProcess::TerminateProc(One.Process, true);
			FPlatformProcess::CloseProc(One.Process);
		}
	}
	Running.Reset();
	Super::Deinitialize();
}

void ULOStateService::Bind(const TCHAR* Path, bool bServers, TFunction<TSharedRef<FJsonObject>(const TSharedPtr<FJsonObject>&)> Handler)
{
	Routes.Add(Router->BindRoute(FHttpPath(Path), EHttpServerRequestVerbs::VERB_POST | EHttpServerRequestVerbs::VERB_GET,
		FHttpRequestHandler::CreateLambda([bServers, Handler = MoveTemp(Handler)](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete)
		{
			if (bServers && !LOState::Key().IsEmpty())
			{
				const TArray<FString>* Sent = Request.Headers.Find(LOState::KeyHeader());
				if (!Sent || Sent->Num() == 0 || !(*Sent)[0].Equals(LOState::Key(), ESearchCase::CaseSensitive))
				{
					TUniquePtr<FHttpServerResponse> Refused = FHttpServerResponse::Create(TEXT("{\"error\":\"key\"}"), TEXT("application/json"));
					Refused->Code = EHttpServerResponseCodes::Forbidden;
					OnComplete(MoveTemp(Refused));
					return true;
				}
			}
			TSharedPtr<FJsonObject> In;
			if (Request.Body.Num() > 0)
			{
				const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()), Request.Body.Num());
				FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(FString(Text.Length(), Text.Get())), In);
			}
			OnComplete(FHttpServerResponse::Create(ToText(Handler(In)), TEXT("application/json")));
			return true;
		})));
}

const LOMatch::FLocation* ULOStateService::FindLocation(const FString& Id) const
{
	return Locations.FindByPredicate([&Id](const LOMatch::FLocation& L) { return L.Id == Id; });
}

ULOStateService::FRunning* ULOStateService::FindInstance(const FString& Id)
{
	return Running.FindByPredicate([&Id](const FRunning& R) { return R.Id == Id; });
}

bool ULOStateService::IsStarting(const FString& Location) const
{
	return Running.ContainsByPredicate([&Location](const FRunning& R) { return R.Location == Location && !R.bReady && !R.bStopping; });
}

bool ULOStateService::Start(const LOMatch::FLocation& Where)
{
	const int32 Copies = Running.FilterByPredicate([&Where](const FRunning& R) { return R.Location == Where.Id && !R.bStopping; }).Num();
	if (Copies >= Where.Max)
	{
		return false;
	}
	FRunning One;
	One.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12);
	One.Location = Where.Id;
	One.Port = NextPort++;
	One.Address = FString::Printf(TEXT("%s:%d"), *PublicHost, One.Port);
	One.StartedAt = FPlatformTime::Seconds();
	FString Args;
#if WITH_EDITOR
	Args = FString::Printf(TEXT("\"%s\" "), *FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()));
#endif
	const FString Log = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Logs"), FString::Printf(TEXT("State_%s_%s_%d.log"), *StateName, *Where.Id, One.Port)));
	Args += FString::Printf(TEXT("/Game/LastOut/Maps/%s -server -port=%d -LOState=127.0.0.1:%d -LOLocation=%s -LOInstanceId=%s -LOWorld=%s -LOSelf=%s -nullrhi -nosound -unattended -abslog=\"%s\" %s"),
		*Where.Map, One.Port, Port, *Where.Id, *One.Id, *StateName, *One.Address, *Log, *SpawnArgs);
	One.Process = FPlatformProcess::CreateProc(FPlatformProcess::ExecutablePath(), *Args, true, true, true, nullptr, 0, nullptr, nullptr);
	if (!One.Process.IsValid())
	{
		UE_LOG(LogLastOut, Error, TEXT("STATE could not start %s"), *Where.Id);
		return false;
	}
	UE_LOG(LogLastOut, Display, TEXT("STATE start %s %s at %s"), *Where.Id, *One.Id, *One.Address);
	Running.Add(MoveTemp(One));
	return true;
}

bool ULOStateService::Tick(float)
{
	const double Now = FPlatformTime::Seconds();
	Seats.RemoveAll([Now](const LOMatch::FSeat& Seat) { return Seat.Expires <= Now; });
	for (int32 Index = Running.Num() - 1; Index >= 0; --Index)
	{
		FRunning& One = Running[Index];
		const bool bSilent = One.bReady ? Now - One.LastBeat > 20.0 : Now - One.StartedAt > 240.0;
		const bool bExited = One.Process.IsValid() && !FPlatformProcess::IsProcRunning(One.Process);
		if (bSilent || bExited)
		{
			UE_LOG(LogLastOut, Display, TEXT("STATE drop %s %s (%s)"), *One.Location, *One.Id, bExited ? TEXT("exited") : TEXT("silent"));
			if (One.Process.IsValid())
			{
				FPlatformProcess::TerminateProc(One.Process, true);
				FPlatformProcess::CloseProc(One.Process);
			}
			const FString Gone = One.Id;
			Seats.RemoveAll([&Gone](const LOMatch::FSeat& Seat) { return Seat.Instance == Gone; });
			Running.RemoveAt(Index);
		}
	}
	// Keep the minimum running.
	for (const LOMatch::FLocation& Where : Locations)
	{
		const int32 Live = Running.FilterByPredicate([&Where](const FRunning& R) { return R.Location == Where.Id && !R.bStopping; }).Num();
		for (int32 Missing = Where.Min - Live; Missing > 0; --Missing)
		{
			Start(Where);
		}
	}
	return true;
}

// ---------------------------------------------------------------- Routes

TSharedRef<FJsonObject> ULOStateService::Register(const TSharedPtr<FJsonObject>& In)
{
	const TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();
	const FString Location = In.IsValid() ? In->GetStringField(TEXT("location")) : FString();
	const LOMatch::FLocation* Where = FindLocation(Location);
	if (!Where)
	{
		Out->SetBoolField(TEXT("ok"), false);
		Out->SetStringField(TEXT("error"), TEXT("Unknown location."));
		return Out;
	}
	FRunning* One = FindInstance(In->GetStringField(TEXT("id")));
	if (!One)
	{
		// Started by hand rather than by this State: still welcome.
		FRunning Added;
		Added.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12);
		Added.Location = Location;
		Added.StartedAt = FPlatformTime::Seconds();
		One = &Running.Add_GetRef(MoveTemp(Added));
	}
	One->Address = In->GetStringField(TEXT("address"));
	One->bReady = true;
	One->LastBeat = FPlatformTime::Seconds();
	UE_LOG(LogLastOut, Display, TEXT("STATE ready %s %s at %s"), *One->Location, *One->Id, *One->Address);
	Out->SetBoolField(TEXT("ok"), true);
	Out->SetStringField(TEXT("id"), One->Id);
	Out->SetNumberField(TEXT("cap"), Where->Cap);
	Out->SetStringField(TEXT("world"), StateName);
	return Out;
}

TSharedRef<FJsonObject> ULOStateService::Beat(const TSharedPtr<FJsonObject>& In)
{
	const TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();
	FRunning* One = In.IsValid() ? FindInstance(In->GetStringField(TEXT("id"))) : nullptr;
	if (!One)
	{
		// Forgotten (State restarted or the copy went silent): ask it to register again.
		Out->SetBoolField(TEXT("ok"), false);
		Out->SetBoolField(TEXT("register"), true);
		return Out;
	}
	const double Now = FPlatformTime::Seconds();
	One->Players = Strings(In, TEXT("players"));
	One->LastBeat = Now;
	// Arrived players no longer need a held seat anywhere.
	Seats.RemoveAll([One](const LOMatch::FSeat& Seat) { return One->Players.Contains(Seat.Key); });
	const bool bEmpty = LOMatch::Count(*One, Seats, Now) == 0;
	One->EmptySince = bEmpty ? (One->EmptySince > 0.0 ? One->EmptySince : Now) : 0.0;
	const LOMatch::FLocation* Where = FindLocation(One->Location);
	const FString Location = One->Location;
	const int32 Live = Running.FilterByPredicate([&Location](const FRunning& R) { return R.Location == Location && R.bReady && !R.bStopping; }).Num();
	if (!One->bStopping && bEmpty && Where && Now - One->EmptySince > EmptySeconds && Live > Where->Min)
	{
		One->bStopping = true;
		UE_LOG(LogLastOut, Display, TEXT("STATE stop %s %s (empty)"), *One->Location, *One->Id);
	}
	Out->SetBoolField(TEXT("ok"), true);
	Out->SetBoolField(TEXT("stop"), One->bStopping);
	return Out;
}

TArray<FString> ULOStateService::PartyOf(const FString& Key)
{
	FLOSocialData Social;
	const FDoc& Doc = LoadDoc(TEXT("social"));
	if (!Doc.Body.IsEmpty())
	{
		FJsonObjectConverter::JsonObjectStringToUStruct(Doc.Body, &Social);
	}
	const FLOParty* Party = Social.FindParty(Key);
	return Party ? Party->Members : TArray<FString>{ Key };
}

TSharedRef<FJsonObject> ULOStateService::Travel(const TSharedPtr<FJsonObject>& In)
{
	const TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();
	const FString Key = In.IsValid() ? In->GetStringField(TEXT("key")) : FString();
	const LOMatch::FLocation* Where = In.IsValid() ? FindLocation(In->GetStringField(TEXT("location"))) : nullptr;
	if (Key.IsEmpty() || !Where)
	{
		Out->SetBoolField(TEXT("ok"), false);
		Out->SetStringField(TEXT("error"), TEXT("Unknown place."));
		return Out;
	}
	const double Now = FPlatformTime::Seconds();
	TArray<LOMatch::FInstance> View;
	for (const FRunning& One : Running)
	{
		View.Add(One);
	}
	bool bStart = false;
	const TArray<FString> Party = PartyOf(Key);
	const FString Chosen = LOMatch::Choose(*Where, View, Seats, Party, Key, Strings(In, TEXT("avoid")), Now, bStart);
	if (FRunning* One = FindInstance(Chosen))
	{
		Seats.RemoveAll([&Key](const LOMatch::FSeat& Seat) { return Seat.Key == Key; });
		Seats.Add({ Key, One->Id, Now + 60.0 });
		One->EmptySince = 0.0;
		Out->SetBoolField(TEXT("ok"), true);
		Out->SetStringField(TEXT("address"), One->Address);
		Out->SetStringField(TEXT("instance"), One->Id);
		UE_LOG(LogLastOut, Display, TEXT("STATE send %s -> %s %s (party %d)"), *Key, *Where->Id, *One->Id, Party.Num());
		return Out;
	}
	if (bStart && !IsStarting(Where->Id))
	{
		Start(*Where);
	}
	Out->SetBoolField(TEXT("ok"), false);
	Out->SetBoolField(TEXT("starting"), bStart || IsStarting(Where->Id));
	Out->SetStringField(TEXT("error"), bStart || IsStarting(Where->Id) ? TEXT("Opening another copy. One moment.") : TEXT("Every copy is full. Try again shortly."));
	return Out;
}

TSharedRef<FJsonObject> ULOStateService::Status(const TSharedPtr<FJsonObject>&)
{
	const TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();
	const double Now = FPlatformTime::Seconds();
	TArray<TSharedPtr<FJsonValue>> List;
	for (const FRunning& One : Running)
	{
		const TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
		Item->SetStringField(TEXT("id"), One.Id);
		Item->SetStringField(TEXT("location"), One.Location);
		Item->SetStringField(TEXT("address"), One.Address);
		Item->SetBoolField(TEXT("ready"), One.bReady);
		Item->SetBoolField(TEXT("stopping"), One.bStopping);
		Item->SetNumberField(TEXT("count"), LOMatch::Count(One, Seats, Now));
		TArray<TSharedPtr<FJsonValue>> Players;
		for (const FString& Player : One.Players)
		{
			Players.Add(MakeShared<FJsonValueString>(Player));
		}
		Item->SetArrayField(TEXT("players"), Players);
		List.Add(MakeShared<FJsonValueObject>(Item));
	}
	Out->SetStringField(TEXT("state"), StateName);
	Out->SetArrayField(TEXT("instances"), List);
	return Out;
}

// ---------------------------------------------------------------- Documents

bool ULOStateService::IsValidDocId(const FString& Id)
{
	if (Id.IsEmpty() || Id.Len() > 96 || Id.Contains(TEXT("..")))
	{
		return false;
	}
	for (const TCHAR C : Id)
	{
		if (!FChar::IsAlnum(C) && C != '_' && C != '-' && C != '/')
		{
			return false;
		}
	}
	return true;
}

FString ULOStateService::DocPath(const FString& Id) const
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("LastOut"), TEXT("State"), StateName, Id.Replace(TEXT("/"), TEXT("__")) + TEXT(".json"));
}

ULOStateService::FDoc& ULOStateService::LoadDoc(const FString& Id)
{
	if (FDoc* Known = Docs.Find(Id))
	{
		return *Known;
	}
	FDoc Doc;
	FString Text;
	TSharedPtr<FJsonObject> Wrapper;
	if (FFileHelper::LoadFileToString(Text, *DocPath(Id)) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Wrapper) && Wrapper.IsValid())
	{
		Doc.Rev = int64(Wrapper->GetNumberField(TEXT("rev")));
		Doc.Body = Wrapper->GetStringField(TEXT("body"));
	}
	else
	{
		// First time this State sees it: bring over what the old local setup saved, so nobody starts again from nothing.
		FString Legacy;
		if (Id.StartsWith(TEXT("profile/")))
		{
			Legacy = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("LastOut"), TEXT("Profiles"), Id.RightChop(8) + TEXT(".json"));
		}
		else if (Id.StartsWith(TEXT("world/")))
		{
			Legacy = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("LastOut"), TEXT("Worlds"), Id.RightChop(6) + TEXT(".json"));
		}
		else if (Id == TEXT("social"))
		{
			Legacy = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("LastOut"), TEXT("Social.json"));
		}
		if (!Legacy.IsEmpty() && FFileHelper::LoadFileToString(Doc.Body, *Legacy))
		{
			Doc.Rev = 1;
			UE_LOG(LogLastOut, Display, TEXT("STATE imported %s"), *Id);
		}
	}
	return Docs.Add(Id, MoveTemp(Doc));
}

bool ULOStateService::SaveDoc(const FString& Id, const FDoc& Doc)
{
	const TSharedRef<FJsonObject> Wrapper = MakeShared<FJsonObject>();
	Wrapper->SetNumberField(TEXT("rev"), double(Doc.Rev));
	Wrapper->SetStringField(TEXT("body"), Doc.Body);
	const FString Path = DocPath(Id);
	const FString Temp = Path + TEXT(".") + FGuid::NewGuid().ToString() + TEXT(".tmp");
	// Write beside, then replace: a crash never leaves half a record.
	if (!FFileHelper::SaveStringToFile(ToText(Wrapper), *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) || !IFileManager::Get().Move(*Path, *Temp, true, true))
	{
		IFileManager::Get().Delete(*Temp, false, true, true);
		return false;
	}
	return true;
}

TSharedRef<FJsonObject> ULOStateService::GetDoc(const TSharedPtr<FJsonObject>& In)
{
	const TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();
	const FString Id = In.IsValid() ? In->GetStringField(TEXT("id")) : FString();
	if (!IsValidDocId(Id))
	{
		Out->SetBoolField(TEXT("ok"), false);
		return Out;
	}
	const FDoc& Doc = LoadDoc(Id);
	Out->SetBoolField(TEXT("ok"), true);
	Out->SetNumberField(TEXT("rev"), double(Doc.Rev));
	if (In->HasField(TEXT("known")) && int64(In->GetNumberField(TEXT("known"))) == Doc.Rev)
	{
		Out->SetBoolField(TEXT("same"), true);
	}
	else
	{
		Out->SetStringField(TEXT("body"), Doc.Body);
	}
	return Out;
}

TSharedRef<FJsonObject> ULOStateService::PutDoc(const TSharedPtr<FJsonObject>& In)
{
	const TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();
	const FString Id = In.IsValid() ? In->GetStringField(TEXT("id")) : FString();
	if (!IsValidDocId(Id))
	{
		Out->SetBoolField(TEXT("ok"), false);
		Out->SetNumberField(TEXT("rev"), -1);
		return Out;
	}
	FDoc& Doc = LoadDoc(Id);
	// Compare-and-swap. This process is the only writer, so check-then-write cannot race.
	if (int64(In->GetNumberField(TEXT("rev"))) != Doc.Rev)
	{
		Out->SetBoolField(TEXT("ok"), false);
		Out->SetNumberField(TEXT("rev"), double(Doc.Rev));
		return Out;
	}
	FDoc Next{ Doc.Rev + 1, In->GetStringField(TEXT("body")) };
	if (!SaveDoc(Id, Next))
	{
		Out->SetBoolField(TEXT("ok"), false);
		Out->SetNumberField(TEXT("rev"), double(Doc.Rev));
		Out->SetStringField(TEXT("error"), TEXT("Storage unavailable."));
		return Out;
	}
	Doc = MoveTemp(Next);
	Out->SetBoolField(TEXT("ok"), true);
	Out->SetNumberField(TEXT("rev"), double(Doc.Rev));
	return Out;
}
