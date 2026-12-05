// LAST OUT - talking to the State service (see LAST_OUT_SERVER_DESIGN.md).
// Instances get the State's address with -LOState=host:port. Without it the game runs the old local setup
// (files in Saved/LastOut, fixed travel addresses), which the existing tests use.
#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"

namespace LOState
{
	/** host:port from -LOState=, or empty. */
	LAST_OUT_API const FString& Address();
	/** True when this process saves and travels through a State service. */
	LAST_OUT_API bool IsRemote();
	/** This instance's location id (-LOLocation=), e.g. BlackPerch, RavensGate, Outskirts. */
	LAST_OUT_API FString Location();
	/**
	 * Shared secret between a State and its game servers (-LOStateKey=, or the LO_STATE_KEY environment variable).
	 * Sent as X-LO-Key on every call. Players' clients have none: they may only use /travel and /status.
	 */
	LAST_OUT_API const FString& Key();
	/** Header carrying the key. */
	inline const TCHAR* KeyHeader() { return TEXT("X-LO-Key"); }

	/**
	 * Blocking JSON call. Only used for short calls to a State on the same machine or network (profile commits,
	 * group changes). False on a transport error or a non-200 answer; OutReply holds the State's reply when there is one.
	 */
	LAST_OUT_API bool Call(const FString& To, const FString& Path, const TSharedRef<FJsonObject>& Body, TSharedPtr<FJsonObject>& OutReply, float TimeoutSeconds = 5.f);
	/** Same, without blocking. Done runs on the game thread with null on failure. */
	LAST_OUT_API void CallAsync(const FString& To, const FString& Path, const TSharedRef<FJsonObject>& Body, TFunction<void(TSharedPtr<FJsonObject>)> Done, float TimeoutSeconds = 5.f);

	/** Versioned documents. Rev 0 means the document does not exist yet. With KnownRev, Changed is false when nothing moved. */
	LAST_OUT_API bool GetDoc(const FString& Id, FString& OutBody, int64& OutRev, FString& OutError, int64 KnownRev = -1, bool* OutChanged = nullptr);
	/** Compare-and-swap: written only if the stored revision is still ExpectRev. bConflict says someone else wrote first. */
	LAST_OUT_API bool PutDoc(const FString& Id, const FString& Body, int64 ExpectRev, int64& OutNewRev, bool& bConflict, FString& OutError);
}
