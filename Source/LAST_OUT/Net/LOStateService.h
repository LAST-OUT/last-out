// LAST OUT - the State service: saved data, instance registry, matchmaking. See LAST_OUT_SERVER_DESIGN.md.
// Runs in its own process: UnrealEditor-Cmd LAST_OUT.uproject /Game/LastOut/Maps/L_State -server -LOStateService ...
#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "HAL/PlatformProcess.h"
#include "HttpRouteHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LOStateService.generated.h"

class FJsonObject;
class IHttpRouter;

namespace LOMatch
{
	struct FLocation
	{
		FString Id;
		FString Map;
		/** Soft cap: solo players and new parties stop joining at this many. */
		int32 Cap = 20;
		/** Copies kept running even when empty. */
		int32 Min = 1;
		int32 Max = 20;
	};

	struct FInstance
	{
		FString Id;
		FString Location;
		FString Address;
		TArray<FString> Players;
		bool bReady = false;
		bool bStopping = false;
	};

	/** A held seat: the player was sent here and has not arrived yet. */
	struct FSeat
	{
		FString Key;
		FString Instance;
		double Expires = 0.0;
	};

	/** Party members may push a copy past the soft cap by up to this many. */
	static constexpr int32 PartySlack = 4;

	/** Players plus seats still held for people on their way. */
	LAST_OUT_API int32 Count(const FInstance& Instance, const TArray<FSeat>& Seats, double Now);

	/**
	 * Where does Key go? Party: the whole party including Key (may be just Key). Avoid: instance ids or addresses to skip.
	 * Returns the instance id; empty means nothing fits and bStart says a new copy is allowed.
	 * Rules, in order: join your party's copy; else the fullest copy with room for the whole party; else start one.
	 */
	LAST_OUT_API FString Choose(const FLocation& Where, const TArray<FInstance>& Instances, const TArray<FSeat>& Seats, const TArray<FString>& Party, const FString& Key, const TArray<FString>& Avoid, double Now, bool& bStart);
}

UCLASS()
class LAST_OUT_API ULOStateService : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	struct FRunning : LOMatch::FInstance
	{
		int32 Port = 0;
		double LastBeat = 0.0;
		double StartedAt = 0.0;
		double EmptySince = 0.0;
		FProcHandle Process;
	};

	struct FDoc
	{
		int64 Rev = 0;
		FString Body;
	};

	bool Tick(float DeltaSeconds);
	/** bServers: only callers holding the State key (game servers), when the State has one. */
	void Bind(const TCHAR* Path, bool bServers, TFunction<TSharedRef<FJsonObject>(const TSharedPtr<FJsonObject>&)> Handler);

	TSharedRef<FJsonObject> Register(const TSharedPtr<FJsonObject>& In);
	TSharedRef<FJsonObject> Beat(const TSharedPtr<FJsonObject>& In);
	TSharedRef<FJsonObject> Travel(const TSharedPtr<FJsonObject>& In);
	TSharedRef<FJsonObject> Status(const TSharedPtr<FJsonObject>& In);
	TSharedRef<FJsonObject> GetDoc(const TSharedPtr<FJsonObject>& In);
	TSharedRef<FJsonObject> PutDoc(const TSharedPtr<FJsonObject>& In);

	const LOMatch::FLocation* FindLocation(const FString& Id) const;
	FRunning* FindInstance(const FString& Id);
	/** Starts a new copy of a location. False when the location is at its maximum. */
	bool Start(const LOMatch::FLocation& Where);
	bool IsStarting(const FString& Location) const;
	TArray<FString> PartyOf(const FString& Key);

	static bool IsValidDocId(const FString& Id);
	FString DocPath(const FString& Id) const;
	FDoc& LoadDoc(const FString& Id);
	bool SaveDoc(const FString& Id, const FDoc& Doc);

	FString StateName = TEXT("Local");
	FString PublicHost = TEXT("127.0.0.1");
	int32 Port = 7700;
	int32 NextPort = 7800;
	float EmptySeconds = 90.f;
	FString SpawnArgs;

	TArray<LOMatch::FLocation> Locations;
	TArray<FRunning> Running;
	TArray<LOMatch::FSeat> Seats;
	TMap<FString, FDoc> Docs;

	TSharedPtr<IHttpRouter> Router;
	TArray<FHttpRouteHandle> Routes;
	FTSTicker::FDelegateHandle TickHandle;
};
