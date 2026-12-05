#include "Net/LOStateClient.h"

#include "Core/LOTypes.h"
#include "HttpManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/CommandLine.h"
#include "Containers/Ticker.h"
#include "Misc/Parse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace LOState
{
	/** Above zero while Call is waiting on the game thread. */
	static int32 BlockingDepth = 0;

	const FString& Address()
	{
		static const FString Value = []()
		{
			FString Found;
			FParse::Value(FCommandLine::Get(), TEXT("LOState="), Found);
			return Found;
		}();
		return Value;
	}

	bool IsRemote()
	{
		return !Address().IsEmpty();
	}

	FString Location()
	{
		FString Found;
		FParse::Value(FCommandLine::Get(), TEXT("LOLocation="), Found);
		return Found;
	}

	const FString& Key()
	{
		static const FString Value = []()
		{
			FString Found;
			if (!FParse::Value(FCommandLine::Get(), TEXT("LOStateKey="), Found))
			{
				Found = FPlatformMisc::GetEnvironmentVariable(TEXT("LO_STATE_KEY"));
			}
			return Found;
		}();
		return Value;
	}

	static TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Make(const FString& To, const FString& Path, const TSharedRef<FJsonObject>& Body, float TimeoutSeconds)
	{
		FString Text;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
		FJsonSerializer::Serialize(Body, Writer);
		TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
		Request->SetURL(FString::Printf(TEXT("http://%s%s"), *To, *Path));
		Request->SetVerb(TEXT("POST"));
		Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
		if (!Key().IsEmpty())
		{
			Request->SetHeader(KeyHeader(), Key());
		}
		Request->SetContentAsString(Text);
		Request->SetTimeout(TimeoutSeconds);
		return Request;
	}

	static TSharedPtr<FJsonObject> Parse(const FHttpResponsePtr& Response)
	{
		TSharedPtr<FJsonObject> Reply;
		if (Response.IsValid())
		{
			FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Response->GetContentAsString()), Reply);
		}
		return Reply;
	}

	bool Call(const FString& To, const FString& Path, const TSharedRef<FJsonObject>& Body, TSharedPtr<FJsonObject>& OutReply, float TimeoutSeconds)
	{
		OutReply.Reset();
		if (To.IsEmpty())
		{
			return false;
		}
		const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = Make(To, Path, Body, TimeoutSeconds);
		Request->ProcessRequest();
		TGuardValue<int32> Guard(BlockingDepth, BlockingDepth + 1);
		// The request runs on the HTTP thread; ticking the manager here finishes it without waiting for the next frame.
		const double Until = FPlatformTime::Seconds() + TimeoutSeconds + 1.0;
		while ((Request->GetStatus() == EHttpRequestStatus::NotStarted || Request->GetStatus() == EHttpRequestStatus::Processing) && FPlatformTime::Seconds() < Until)
		{
			FHttpModule::Get().GetHttpManager().Tick(0.f);
			FPlatformProcess::SleepNoStats(0.0005f);
		}
		const FHttpResponsePtr Response = Request->GetResponse();
		if (Request->GetStatus() != EHttpRequestStatus::Succeeded || !Response.IsValid())
		{
			Request->CancelRequest();
			UE_LOG(LogLastOut, Warning, TEXT("STATE call %s%s failed (no answer)"), *To, *Path);
			return false;
		}
		OutReply = Parse(Response);
		return Response->GetResponseCode() == 200 && OutReply.IsValid();
	}

	void CallAsync(const FString& To, const FString& Path, const TSharedRef<FJsonObject>& Body, TFunction<void(TSharedPtr<FJsonObject>)> Done, float TimeoutSeconds)
	{
		if (To.IsEmpty())
		{
			Done(nullptr);
			return;
		}
		const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = Make(To, Path, Body, TimeoutSeconds);
		Request->OnProcessRequestComplete().BindLambda([Done = MoveTemp(Done)](FHttpRequestPtr, FHttpResponsePtr Response, bool bOk)
		{
			TSharedPtr<FJsonObject> Reply = bOk && Response.IsValid() && Response->GetResponseCode() == 200 ? Parse(Response) : nullptr;
			if (BlockingDepth == 0)
			{
				Done(Reply);
				return;
			}
			// Finished while a blocking call was ticking the HTTP manager: run it next frame, not in the middle of that call.
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Done, Reply](float)
			{
				Done(Reply);
				return false;
			}));
		});
		Request->ProcessRequest();
	}

	bool GetDoc(const FString& Id, FString& OutBody, int64& OutRev, FString& OutError, int64 KnownRev, bool* OutChanged)
	{
		const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetStringField(TEXT("id"), Id);
		Body->SetNumberField(TEXT("known"), double(KnownRev));
		TSharedPtr<FJsonObject> Reply;
		if (!Call(Address(), TEXT("/doc/get"), Body, Reply))
		{
			OutError = TEXT("The server's records are unavailable. Try again.");
			return false;
		}
		OutRev = int64(Reply->GetNumberField(TEXT("rev")));
		const bool bChanged = !Reply->HasField(TEXT("same"));
		if (OutChanged)
		{
			*OutChanged = bChanged;
		}
		if (bChanged)
		{
			OutBody = Reply->GetStringField(TEXT("body"));
		}
		return true;
	}

	bool PutDoc(const FString& Id, const FString& BodyText, int64 ExpectRev, int64& OutNewRev, bool& bConflict, FString& OutError)
	{
		bConflict = false;
		const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetStringField(TEXT("id"), Id);
		Body->SetNumberField(TEXT("rev"), double(ExpectRev));
		Body->SetStringField(TEXT("body"), BodyText);
		TSharedPtr<FJsonObject> Reply;
		if (!Call(Address(), TEXT("/doc/put"), Body, Reply))
		{
			OutError = TEXT("The server's records are unavailable. Try again.");
			return false;
		}
		OutNewRev = int64(Reply->GetNumberField(TEXT("rev")));
		if (!Reply->GetBoolField(TEXT("ok")))
		{
			bConflict = !Reply->HasField(TEXT("error"));
			OutError = bConflict ? TEXT("Someone else changed this first. Try again.") : TEXT("The server's records are unavailable. Try again.");
			return false;
		}
		return true;
	}
}
