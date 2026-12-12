#include "Test/LOShotTour.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/LOTypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Player/LOBody.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "EngineUtils.h"
#include "World/LORoadblock.h"
#include "World/LOCashPile.h"
#include "World/LOWorldActors.h"
#include "World/LOShopCounter.h"
#include "UI/LOHUD.h"
#include "UI/SLOMenu.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "World/LOBase.h"
#include "World/LOVehicle.h"
#include "UnrealClient.h"
#include "RenderCore.h"
#include "RHI.h"
#include "RHIStats.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "ContentStreaming.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "TextureResource.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

namespace
{
	/** The model an item's picture is taken of: its worn or held mesh, else a stand-in prop. */
	UStaticMesh* ItemArt(FName Id, const FLOItemRow& Row)
	{
		static const TMap<FName, FString> Extra = {
			{ "HaulPack", TEXT("SM_LO_Pack") }, { "LongroadPack", TEXT("SM_LO_Pack") }, { "FieldPack", TEXT("SM_LO_Pack") }, { "ExpeditionPack", TEXT("SM_LO_Pack") },
			{ "PapersHauler", TEXT("SM_LO_Hauler") }, { "PapersKestrel", TEXT("SM_LO_Kestrel") }, { "PapersBulwark", TEXT("SM_LO_Bulwark") },
			{ "Roadblock", TEXT("SM_LO_Roadblock") }, { "SpikeStrip", TEXT("SM_LO_SpikeStrip") }, { "Drill", TEXT("SM_LO_VaultDrill") },
			// House Plan crates show what they build.
			{ "PlanWorkbench", TEXT("SM_LO_Workbench") }, { "PlanWallLocker", TEXT("SM_LO_Locker") }, { "PlanWeaponSafe", TEXT("SM_LO_Safe") },
			{ "PlanCargoRack", TEXT("SM_LO_StorageRack") }, { "PlanToolWall", TEXT("/Game/garage_tools/Meshes/SM_wrench_A") } };
		FString Name = Row.WornMesh.IsNone() ? FString() : Row.WornMesh.ToString();
		if (const FString* Found = Extra.Find(Id)) { Name = *Found; }
		if (Name.IsEmpty() && Id.ToString().StartsWith(TEXT("Plan"))) { Name = TEXT("SM_LO_") + Id.ToString(); }
		// Loot valuables and cargo: a small model made only for the picture (Tools/lo_items.py).
		if (Name.IsEmpty()) { Name = TEXT("SM_LOI_") + Id.ToString(); }
		const FString Path = Name.StartsWith(TEXT("/")) ? FString::Printf(TEXT("%s.%s"), *Name, *FPaths::GetBaseFilename(Name)) : FString::Printf(TEXT("/Game/LastOut/Meshes/%s.%s"), *Name, *Name);
		return LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

void ULOShotTour::ShootItems(UWorld* World)
{
	UDataTable* Table = ULOGameSettings::Get().ItemTable.LoadSynchronous();
	if (!Table) { return; }
	// A studio high above the map: the model, three lights, and a capture that sees only the model.
	const FVector Studio(0.f, 0.f, 60000.f);
	AActor* Rig = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Studio));
	USceneComponent* Base = NewObject<USceneComponent>(Rig);
	Rig->SetRootComponent(Base);
	Base->RegisterComponent();
	UStaticMeshComponent* Model = NewObject<UStaticMeshComponent>(Rig);
	Model->SetupAttachment(Base);
	Model->SetMobility(EComponentMobility::Movable);
	Model->RegisterComponent();
	USceneCaptureComponent2D* Lens = NewObject<USceneCaptureComponent2D>(Rig);
	Lens->SetupAttachment(Base);
	Lens->FOVAngle = 26.f;
	Lens->bCaptureEveryFrame = false;
	Lens->bCaptureOnMovement = false;
	Lens->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
	Lens->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Lens->ShowOnlyComponents.Add(Model);
	Lens->ShowFlags.SetAtmosphere(false);
	Lens->ShowFlags.SetFog(false);
	Lens->ShowFlags.SetVolumetricFog(false);
	Lens->ShowFlags.SetCloud(false);
	Lens->RegisterComponent();
	UTextureRenderTarget2D* Film = NewObject<UTextureRenderTarget2D>(Rig);
	Film->RenderTargetFormat = RTF_RGBA16f;
	Film->ClearColor = FLinearColor::Transparent;
	Film->InitAutoFormat(512, 512);
	Film->UpdateResourceImmediate(true);
	Lens->TextureTarget = Film;
	auto Light = [&](FVector Offset, float Intensity, FLinearColor Color)
	{
		UPointLightComponent* Lamp = NewObject<UPointLightComponent>(Rig);
		Lamp->SetupAttachment(Base);
		Lamp->SetRelativeLocation(Offset);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(Intensity);
		Lamp->SetLightColor(Color);
		Lamp->SetAttenuationRadius(5000.f);
		Lamp->SetCastShadows(false);
		Lamp->RegisterComponent();
	};
	Light(FVector(-400.f, 500.f, 500.f), 1200.f, FLinearColor(1.f, 0.95f, 0.88f));
	Light(FVector(-500.f, -500.f, 150.f), 400.f, FLinearColor(0.75f, 0.85f, 1.f));
	Light(FVector(500.f, 0.f, 300.f), 700.f, FLinearColor(1.f, 0.8f, 0.6f));

	const FString Folder = FPaths::ProjectContentDir() / TEXT("Slate/LastOut/Items");
	IFileManager::Get().MakeDirectory(*Folder, true);
	int32 Made = 0;
	for (const FName& Id : Table->GetRowNames())
	{
		const FLOItemRow* Row = Table->FindRow<FLOItemRow>(Id, TEXT("ItemShots"));
		UStaticMesh* Mesh = Row ? ItemArt(Id, *Row) : nullptr;
		if (!Mesh) { continue; }
#if WITH_EDITOR
		// A mesh loaded for the first time may still be compiling (and its textures); wait for it.
		FAssetCompilingManager::Get().FinishAllCompilation();
#endif
		Model->SetStaticMesh(Mesh);
		Model->SetRelativeLocation(FVector::ZeroVector);
		const FBoxSphereBounds Bounds = Mesh->GetBounds();
		Model->SetRelativeLocation(-Bounds.Origin);
		// Three-quarter view from the side and a little above; long things (guns) show their profile.
		// Models that run along Y (some guns) are looked at from X instead.
		const bool bAlongY = Bounds.BoxExtent.Y > Bounds.BoxExtent.X * 1.3f;
		const FVector Look = (bAlongY ? FVector(-1.f, -0.45f, -0.42f) : FVector(0.45f, -1.f, -0.42f)).GetSafeNormal();
		const float Distance = Bounds.SphereRadius / FMath::Sin(FMath::DegreesToRadians(Lens->FOVAngle * 0.5f)) * 0.9f;
		Lens->SetRelativeLocationAndRotation(-Look * Distance, Look.Rotation());
		// Let streaming catch up so the textures are sharp.
		Mesh->SetForceMipLevelsToBeResident(30.f);
		IStreamingManager::Get().StreamAllResources(2.0f);
		// Push the new mesh and camera to the renderer now, not at the end of the frame.
		Model->RecreateRenderState_Concurrent();
		World->SendAllEndOfFrameUpdates();
		FlushRenderingCommands();
		Lens->CaptureScene();
		FlushRenderingCommands();
		Lens->CaptureScene();
		TArray<FLinearColor> Pixels;
		if (!Film->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels) || Pixels.Num() != 512 * 512) { continue; }
		// Scene colour comes with inverse opacity in alpha. Expose so the bright part of the model sits near 0.85.
		TArray<float> Lights;
		for (const FLinearColor& P : Pixels)
		{
			if (P.A < 0.5f) { Lights.Add(P.GetLuminance()); }
		}
		if (Lights.Num() < 50) { UE_LOG(LogLastOut, Warning, TEXT("ITEMSHOT %s empty"), *Id.ToString()); continue; }
		Lights.Sort();
		const float Exposure = 0.8f /FMath::Max(Lights[int32(Lights.Num() * 0.95f)], 1e-4f);
		TArray<FColor> Out;
		Out.SetNumUninitialized(Pixels.Num());
		for (int32 I = 0; I < Pixels.Num(); ++I)
		{
			const FLinearColor& P = Pixels[I];
			const float Cover = FMath::Clamp(1.f - P.A, 0.f, 1.f);
			FLinearColor C(1.f - FMath::Exp(-P.R * Exposure), 1.f - FMath::Exp(-P.G * Exposure), 1.f - FMath::Exp(-P.B * Exposure), 1.f);
			// Unpremultiply the edges so they don't go dark against the tile.
			if (Cover > 0.01f) { C.R /= Cover; C.G /= Cover; C.B /= Cover; }
			FColor Pixel = C.ToFColor(true);
			Pixel.A = uint8(FMath::RoundToInt(Cover * 255.f));
			Out[I] = Pixel;
		}
		// Trim to the model plus a small margin, so the picture's shape matches the item's.
		int32 X0 = 512, Y0 = 512, X1 = -1, Y1 = -1;
		for (int32 Y = 0; Y < 512; ++Y)
		{
			for (int32 X = 0; X < 512; ++X)
			{
				if (Out[Y * 512 + X].A > 8) { X0 = FMath::Min(X0, X); Y0 = FMath::Min(Y0, Y); X1 = FMath::Max(X1, X); Y1 = FMath::Max(Y1, Y); }
			}
		}
		const int32 Margin = 6;
		X0 = FMath::Max(0, X0 - Margin); Y0 = FMath::Max(0, Y0 - Margin); X1 = FMath::Min(511, X1 + Margin); Y1 = FMath::Min(511, Y1 + Margin);
		const int32 W = X1 - X0 + 1, H = Y1 - Y0 + 1;
		TArray<FColor> Cut;
		Cut.SetNumUninitialized(W * H);
		for (int32 Y = 0; Y < H; ++Y)
		{
			FMemory::Memcpy(&Cut[Y * W], &Out[(Y0 + Y) * 512 + X0], W * sizeof(FColor));
		}
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(W, H, TArrayView64<const FColor>(Cut.GetData(), Cut.Num()), Png);
		FFileHelper::SaveArrayToFile(Png, *(Folder / Id.ToString() + TEXT(".png")));
		++Made;
		UE_LOG(LogLastOut, Display, TEXT("ITEMSHOT %s from %s"), *Id.ToString(), *Mesh->GetName());
	}
	UE_LOG(LogLastOut, Display, TEXT("ITEMSHOTS %d made"), Made);
	Rig->Destroy();
}

bool ULOShotTour::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
	return false;
#else
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && FCString::Strifind(FCommandLine::Get(), TEXT("-LOShots=")) && Super::ShouldCreateSubsystem(Outer);
#endif
}

void ULOShotTour::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	for (TPair<TWeakObjectPtr<ULOBodyComponent>, FLOPose>& One : People)
	{
		if (One.Key.IsValid())
		{
			One.Key->SetPose(One.Value);
			One.Key->UpdateCuffs(One.Value.bCuffed);
		}
	}
	// The second half of each stop, when everything has settled.
	if (Index >= 0 && !bTaken && GetWorld()->GetTimeSeconds() > NextAt - 2.0)
	{
		Frames.Add(DeltaTime * 1000.f);
		GameMs += FPlatformTime::ToMilliseconds(GGameThreadTime);
		RenderMs += FPlatformTime::ToMilliseconds(GRenderThreadTime);
		GpuMs += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
		Draws += GNumDrawCallsRHI[0];
	}
	APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Controller || Now < 6.0 || Now < NextAt)
	{
		return;
	}
	// -LOItemShots: render every item that has a model into Content/Slate/LastOut/Items/<ItemId>.png (transparent),
	// for the inventory tiles. Runs once, then quits.
	if (FParse::Param(FCommandLine::Get(), TEXT("LOItemShots")))
	{
		ShootItems(GetWorld());
		UE_LOG(LogLastOut, Display, TEXT("SHOTS DONE"));
		Controller->ConsoleCommand(TEXT("quit"));
		NextAt = Now + 1000.0;
		return;
	}
	// -LOHud: stay in the player's own view and photograph the HUD and the main menu pages, UI included.
	if (FParse::Param(FCommandLine::Get(), TEXT("LOHud")))
	{
		ALOPlayerController* Player = Cast<ALOPlayerController>(Controller);
		TArray<ELOMenuPage> Pages = { ELOMenuPage::None, ELOMenuPage::Inventory, ELOMenuPage::Unlocks, ELOMenuPage::Outfitter, ELOMenuPage::Codex, ELOMenuPage::Travel, ELOMenuPage::Settings };
		// -LOHudPages=Board,Blackjack: only these pages, filled with sample data (local preview, nothing is saved).
		FString Wanted;
		if (FParse::Value(FCommandLine::Get(), TEXT("-LOHudPages="), Wanted, false))
		{
			Pages.Reset();
			TArray<FString> Names;
			Wanted.ParseIntoArray(Names, TEXT(","));
			const TMap<FString, ELOMenuPage> Known = { { TEXT("None"), ELOMenuPage::None }, { TEXT("Board"), ELOMenuPage::Board }, { TEXT("Blackjack"), ELOMenuPage::Blackjack },
				{ TEXT("Barter"), ELOMenuPage::Barter }, { TEXT("Wardrobe"), ELOMenuPage::Wardrobe }, { TEXT("Inventory"), ELOMenuPage::Inventory }, { TEXT("Codex"), ELOMenuPage::Codex }, { TEXT("Duty"), ELOMenuPage::Duty }, { TEXT("Stash"), ELOMenuPage::Stash }, { TEXT("Map"), ELOMenuPage::Map }, { TEXT("HousePlan"), ELOMenuPage::HousePlan }, { TEXT("Settings"), ELOMenuPage::Settings },
				{ TEXT("MapZoom"), ELOMenuPage::Map }, { TEXT("Loot"), ELOMenuPage::Loot }, { TEXT("Shop"), ELOMenuPage::Shop }, { TEXT("ShopSell"), ELOMenuPage::Shop },
				{ TEXT("ShopBuy"), ELOMenuPage::Shop }, { TEXT("Breath"), ELOMenuPage::None }, { TEXT("Hip"), ELOMenuPage::None }, { TEXT("Aim"), ELOMenuPage::None }, { TEXT("Sights"), ELOMenuPage::None } };
			for (const FString& Name : Names)
			{
				if (const ELOMenuPage* Page = Known.Find(Name))
				{
					Pages.Add(*Page);
				}
			}
		}
		if (!Player || !Player->GetPawn() || Pages.IsEmpty())
		{
			return;
		}
		if (ALOPlayerState* PS = Player->GetPlayerState<ALOPlayerState>(); PS && Index < 0 && !Wanted.IsEmpty())
		{
			PS->Chips = 5000;
			PS->Currency = 12500;
			PS->Stash = 212000;
			PS->StashRows = 2;
			PS->CompletedExtractions = 7;
			PS->Feats.Reset();
			for (const TPair<FName, int64>& Feat : TArray<TPair<FName, int64>>{ { LOBoard::Raids, 10 }, { LOBoard::AlarmCuts, 1 }, { LOBoard::KeyRooms, 2 }, { LOBoard::Drills, 3 }, { LOBoard::Laundered, 42000 }, { LOBoard::CellSeconds, 900 }, { LOBoard::CasinoWins, 10 } })
			{
				FLOFeat& Added = PS->Feats.AddDefaulted_GetRef();
				Added.Id = Feat.Key;
				Added.Value = Feat.Value;
			}
			PS->Cosmetics = { LOBoard::Steps()[0].Reward, LOBoard::Steps()[3].Reward };
			PS->WornMask = LOBoard::Steps()[3].Reward;
			PS->Blackjack.Player = { 0, 22 };
			PS->Blackjack.Dealer = { 38, 255 };
			PS->Blackjack.Stake = 1000;
			PS->Blackjack.bDone = false;
			PS->Blackjack.Round = 1;
			// House Plan: a T2 plot with a few crates in, and two more in the bag.
			if (Wanted.Contains(TEXT("HousePlan")))
			{
				for (TActorIterator<ALOPlot> It(GetWorld()); It; ++It)
				{
					if (It->Tier == 2)
					{
						It->OwnerName = PS->GetPlayerName();
						It->Plan = { TEXT("PlanWorkbench"), TEXT("PlanWallLocker"), TEXT("PlanAmmoCans"), TEXT("PlanCargoRack") };
						PS->ViewedPlot = *It;
						PS->bPlotManaged = PS->bPlotUsable = true;
						break;
					}
				}
				PS->Inventory.TryAdd(FLOItemInstance::Make(TEXT("PlanToolWall"), 1, false));
				PS->Inventory.TryAdd(FLOItemInstance::Make(TEXT("PlanWeaponSafe"), 1, false));
			}
			// The status chips: a ticket, a cell timer and a drill ringing somewhere in the city.
			if (Wanted.Contains(TEXT("None")))
			{
				FLOAlarm Alarm;
				Alarm.Id = FGuid::NewGuid();
				Alarm.Title = FText::FromString(TEXT("Bank vault"));
				Alarm.Place = FText::FromString(TEXT("Downtown"));
				Alarm.Location = Player->GetPawn()->GetActorLocation() + FVector(9000, 4000, 0);
				Alarm.bServerWide = true;
				Player->ClientAlarm_Implementation(Alarm);
				PS->Offences = 1;
				PS->CellSeconds = 95;
				for (TActorIterator<ALOVaultDoor> It(GetWorld()); It; ++It)
				{
					It->PreviewDrill(GetWorld()->GetTimeSeconds() + 83.0);
				}
			}
		}
		// -LOHudPages=MapZoom: the map zoomed in on the player with a waypoint set beside them.
		TArray<FString> PageNames;
		Wanted.ParseIntoArray(PageNames, TEXT(","));
		ALOHUD* Hud = Cast<ALOHUD>(Player->GetHUD());
		if (Index >= 0 && !bTaken && PageNames.IsValidIndex(Index) && PageNames[Index] == TEXT("MapZoom") && Hud && !Hud->HasWaypoint())
		{
			Hud->MapReset(true);
			const FVector2D Size = FVector2D(GEngine->GameViewport ? GEngine->GameViewport->Viewport->GetSizeXY() : FIntPoint(1920, 1080));
			Hud->MapPoint(FVector2D(Size.X * 0.5f + Size.Y * 0.12f, Size.Y * 0.4f));
			NextAt = Now + 1.0;
			return;
		}
		// Hip / Aim / Sights: a Raider (Settlers carry no crosshair) really holding Latch P9 Mk2, one of our own SM_LO guns,
		// so the sights view also checks its Sight socket. Equipped in the sidearm slot, because the shown gun is rebuilt
		// from the held item (RefreshShown); run again just before the shot in case the saved profile loaded since.
		const bool bGunPage = PageNames.IsValidIndex(Index) && (PageNames[Index] == TEXT("Hip") || PageNames[Index] == TEXT("Aim") || PageNames[Index] == TEXT("Sights"));
		auto HoldGun = [&]()
		{
			ALOPlayerState* PS = Player->GetPlayerState<ALOPlayerState>();
			ALOCharacter* Character = Cast<ALOCharacter>(Player->GetPawn());
			if (!PS || !Character)
			{
				return;
			}
			PS->PlayerRole = ELOPlayerRole::Raider;
			const FLOItemInstance* Held = PS->GetHeldItem();
			if (!Held || Held->ItemId != TEXT("Latch2"))
			{
				const FLOItemInstance Gun = FLOItemInstance::Make(TEXT("Latch2"), 1, false);
				if (PS->Inventory.TryAdd(Gun))
				{
					PS->Inventory.TryEquipGear(Gun.InstanceId);
				}
			}
			PS->bSidearm = true;
			PS->RefreshShown();
			Character->RefreshLook();
			Character->bAiming = PageNames[Index] != TEXT("Hip");
			Character->bSights = PageNames[Index] == TEXT("Sights");
			const FLOItemRow* Row = ULOGameSettings::FindItem(PS->ShownWeapon);
			UE_LOG(LogLastOut, Display, TEXT("SHOTGUN %s held %s worn mesh %s"), *PageNames[Index], *PS->ShownWeapon.ToString(), Row ? *Row->WornMesh.ToString() : TEXT("-"));
		};
		if (Index >= 0 && !bTaken)
		{
			if (bGunPage)
			{
				HoldGun();
			}
			// Breath: the air bubbles, nearly out (set just before the shot; out of water it refills again).
			if (PageNames.IsValidIndex(Index) && PageNames[Index] == TEXT("Breath"))
			{
				if (ALOCharacter* Character = Cast<ALOCharacter>(Player->GetPawn()))
				{
					Character->Breath = ALOCharacter::MaxBreath * 0.2f;
				}
			}
			bTaken = true;
			NextAt = Now + 1.0;
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%sLastOut/Preview/HUD_%d.png"), *FPaths::ProjectSavedDir(), Index), true, false);
			return;
		}
		bTaken = false;
		if (++Index >= Pages.Num())
		{
			UE_LOG(LogLastOut, Display, TEXT("SHOTS DONE"));
			Controller->ConsoleCommand(TEXT("quit"));
			NextAt = Now + 1000.0;
			return;
		}
		// Loot: the nearest raidable spot, filled with a few things, with the player beside it.
		if (Pages[Index] == ELOMenuPage::Loot)
		{
			ALOSupplyTarget* Best = nullptr;
			double BestDistance = TNumericLimits<double>::Max();
			for (TActorIterator<ALOSupplyTarget> It(GetWorld()); It; ++It)
			{
				const double Distance = FVector::DistSquared(It->GetActorLocation(), Player->GetPawn()->GetActorLocation());
				if (Distance < BestDistance && !It->LockedBy)
				{
					BestDistance = Distance;
					Best = *It;
				}
			}
			if (Best)
			{
				Best->Contents = FLOInventoryData();
				Best->Contents.Size = FIntPoint(6, 4);
				for (const FName Id : { FName("CashBrick"), FName("GoldChain"), FName("MedKit"), FName("AmmoLight"), FName("Wristwatch"), FName("FieldOptics") })
				{
					Best->Contents.TryAdd(FLOItemInstance::Make(Id, Id == TEXT("AmmoLight") ? 24 : 1, true));
				}
				Player->GetPawn()->SetActorLocation(Best->GetActorLocation() + Best->GetActorForwardVector() * 160.0 + FVector(0, 0, 60));
				Player->LootSource = Best;
			}
		}
		// Shop: a counter beside the player (GunStore, or the pawn shop's Sell tab for ShopSell).
		// ShopBuy: walk up to a real map-placed Gun Store counter (Bravo Town) and buy gun oil through the normal
		// server path (range check, stock, ledger); the log shows "SHOP BUY ... ok=1" and the page shows stock 3 of 4.
		const bool bShopBuy = PageNames.IsValidIndex(Index) && PageNames[Index] == TEXT("ShopBuy");
		if (bShopBuy)
		{
			for (TActorIterator<ALOShopCounter> It(GetWorld()); It; ++It)
			{
				if (It->ShopId == TEXT("GunStore"))
				{
					Player->GetPawn()->SetActorLocation(It->GetActorLocation() + It->GetActorForwardVector() * 150.0 + FVector(0, 0, 60));
					Player->GetPawn()->SetActorRotation((-It->GetActorForwardVector()).Rotation());
					Player->SetControlRotation((-It->GetActorForwardVector()).Rotation());
					const ALOPlayerState* PS = Player->GetPlayerState<ALOPlayerState>();
					const int64 Before = PS ? PS->Currency : 0;
					Player->ServerShop_Implementation(FGuid::NewGuid(), TEXT("GunStore"), TEXT("GunOil"), FGuid());
					UE_LOG(LogLastOut, Display, TEXT("SHOPBUY counter %s at %s cash %lld -> %lld oil left %d"), *It->GetName(), *It->GetActorLocation().ToCompactString(), Before, PS ? PS->Currency : 0, It->GetLeft(TEXT("GunOil")));
					break;
				}
			}
		}
		if (Pages[Index] == ELOMenuPage::Shop && !bShopBuy)
		{
			const bool bSell = PageNames.IsValidIndex(Index) && PageNames[Index] == TEXT("ShopSell");
			ALOShopCounter* Counter = ALOShopCounter::FindNear(GetWorld(), Player->GetPawn()->GetActorLocation(), NAME_None, 450.0);
			if (!Counter)
			{
				Counter = GetWorld()->SpawnActor<ALOShopCounter>(Player->GetPawn()->GetActorLocation() + Player->GetPawn()->GetActorForwardVector() * 150.0, FRotator::ZeroRotator);
			}
			Counter->ShopId = bSell ? FName("Pawn") : FName("GunStore");
			if (ALOPlayerState* PS = Player->GetPlayerState<ALOPlayerState>())
			{
				for (const FName Id : { FName("Wristwatch"), FName("Binoculars"), FName("GoldChain") })
				{
					PS->Inventory.TryAdd(FLOItemInstance::Make(Id, 1, false));
				}
			}
			SLOMenu::bOpenShopOnSell = bSell;
		}
		if (PageNames.IsValidIndex(Index) && (PageNames[Index] == TEXT("Hip") || PageNames[Index] == TEXT("Aim") || PageNames[Index] == TEXT("Sights")))
		{
			HoldGun();
		}
		Player->SetPage(Pages[Index]);
		NextAt = Now + 3.0;
		return;
	}
	if (!Camera)
	{
		FString All;
		FParse::Value(FCommandLine::Get(), TEXT("-LOShots="), All, false);
		All.ParseIntoArray(Spots, TEXT(";"));
		// -LOPlots: build the first plot and look at its door (with the fuse box) and its garage key box.
		if (FParse::Param(FCommandLine::Get(), TEXT("LOPlots")))
		{
			Spots.Reset();
			int32 MinTier = 1;
			FParse::Value(FCommandLine::Get(), TEXT("-LOPlotTier="), MinTier);
			for (TActorIterator<ALOPlot> It(GetWorld()); It; ++It)
			{
				if (It->Tier < MinTier)
				{
					continue;
				}
				It->ShowBuiltForPreview();
				for (TActorIterator<ALOPlotStation> S(GetWorld()); S; ++S)
				{
					const FTransform T(S->GetActorRotation(), S->GetActorLocation());
					const bool bDoor = S->Kind == ELOStationKind::Door;
					if (S->Kind == ELOStationKind::Storage || S->Kind == ELOStationKind::Workshop)
					{
						continue;
					}
					if (S->Kind == ELOStationKind::Plan)
					{
						const FVector Wide = T.TransformPosition(FVector(520, 0, -20));
						const FRotator RW = (S->GetActorLocation() - FVector(0, 0, 60) - Wide).Rotation();
						Spots.Add(FString::Printf(TEXT("%f,%f,%f,%f,%f"), Wide.X, Wide.Y, Wide.Z, RW.Yaw, RW.Pitch));
						continue;
					}
					const FVector Eye = T.TransformPosition(bDoor ? FVector(330, 230, 40) : FVector(170, -90, 60));
					const FVector Look = T.TransformPosition(bDoor ? FVector(0, 90, -20) : FVector(0, 0, 20));
					const FRotator R = (Look - Eye).Rotation();
					Spots.Add(FString::Printf(TEXT("%f,%f,%f,%f,%f"), Eye.X, Eye.Y, Eye.Z, R.Yaw, R.Pitch));
				}
				// The side windows: the shut one from the yard, the open one from the room.
				for (TActorIterator<ALOHouseWindow> W(GetWorld()); W; ++W)
				{
					const FTransform T(W->GetActorRotation(), W->GetActorLocation());
					const FVector Eye = T.TransformPosition(W->bOpen ? FVector(-160, -W->Side * 330, -10) : FVector(220, W->Side * 520, 10));
					const FRotator R = (W->GetActorLocation() - Eye).Rotation();
					Spots.Add(FString::Printf(TEXT("%f,%f,%f,%f,%f"), Eye.X, Eye.Y, Eye.Z, R.Yaw, R.Pitch));
					if (W->bBlinds)
					{
						// Blinds down: the room side, with the cord.
						const FVector In = T.TransformPosition(FVector(-120, -W->Side * 300, -20));
						const FRotator RI = (W->GetActorLocation() - In).Rotation();
						Spots.Add(FString::Printf(TEXT("%f,%f,%f,%f,%f"), In.X, In.Y, In.Z, RI.Yaw, RI.Pitch));
					}
				}
				// The furnished room: both side walls and the door end, from the middle.
				const FTransform Room(It->GetActorRotation(), It->GetActorLocation() - FVector(0, 0, 50));
				// The yard fence from the road corner.
				{
					const FVector Out = Room.TransformPosition(FVector(500, 1250, 420));
					const FRotator RO = (Room.TransformPosition(FVector(-850, 200, 60)) - Out).Rotation();
					Spots.Add(FString::Printf(TEXT("%f,%f,%f,%f,%f"), Out.X, Out.Y, Out.Z, RO.Yaw, RO.Pitch));
				}
				for (const FVector& Look : { FVector(-1000, 480, 60), FVector(-1000, -480, 60), FVector(-330, 0, 60) })
				{
					const FVector Eye = Room.TransformPosition(Look.X > -500 ? FVector(-1350, 0, 175) : FVector(-1000, -Look.Y * 0.4f, 175));
					const FRotator RL = (Room.TransformPosition(Look) - Eye).Rotation();
					Spots.Add(FString::Printf(TEXT("%f,%f,%f,%f,%f"), Eye.X, Eye.Y, Eye.Z, RL.Yaw, RL.Pitch));
				}
				break;
			}
		}
		// -LOLootShots=N: N of the building loot spots (Tools/lo_loot_spots.py), spread over the map, each from the room
		// in front of it, to check the spacing (no two side by side) and what they cost to draw.
		int32 LootShots = 0;
		if (FParse::Value(FCommandLine::Get(), TEXT("-LOLootShots="), LootShots) && LootShots > 0)
		{
			Spots.Reset();
			TArray<ALOSupplyTarget*> Fill;
			for (TActorIterator<ALOSupplyTarget> It(GetWorld()); It; ++It)
			{
				if (It->bNearbyOnly)
				{
					Fill.Add(*It);
				}
			}
			Fill.Sort([](const ALOSupplyTarget& A, const ALOSupplyTarget& B) { return A.GetName() < B.GetName(); });
			UE_LOG(LogLastOut, Display, TEXT("LOOTSHOTS %d building loot spots"), Fill.Num());
			for (int32 K = 0; K < LootShots && Fill.Num() > 0; ++K)
			{
				const ALOSupplyTarget* Spot = Fill[K * Fill.Num() / LootShots];
				const FTransform T(Spot->GetActorRotation(), Spot->GetActorLocation());
				const FVector Eye = T.TransformPosition(FVector(380, 120, 110));
				const FRotator R = (Spot->GetActorLocation() - Eye).Rotation();
				UE_LOG(LogLastOut, Display, TEXT("LOOTSHOT %d %s %s"), K, *Spot->GetActorNameOrLabel(), *Spot->ObjectiveId.ToString());
				Spots.Add(FString::Printf(TEXT("%f,%f,%f,%f,%f"), Eye.X, Eye.Y, Eye.Z, R.Yaw, R.Pitch));
			}
		}
		Camera = GetWorld()->SpawnActor<ACameraActor>();
		Camera->GetCameraComponent()->bConstrainAspectRatio = false;
		Camera->GetCameraComponent()->FieldOfView = 80.f;
	}
	if (Index >= 0 && !bTaken)
	{
		bTaken = true;
		NextAt = Now + 1.0;
		if (Frames.Num() > 0)
		{
			float Total = 0.f;
			for (const float One : Frames) { Total += One; }
			Frames.Sort();
			const int32 N = Frames.Num();
			UE_LOG(LogLastOut, Display, TEXT("FRAMES spot=%d average=%.1f ms slowest5=%.1f ms count=%d game=%.1f render=%.1f gpu=%.1f draws=%.0f"), Index, Total / N, Frames[N * 95 / 100], N, GameMs / N, RenderMs / N, GpuMs / N, Draws / N);
			Frames.Reset();
			GameMs = RenderMs = GpuMs = Draws = 0.0;
		}
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%sLastOut/Preview/%s_%d.png"), *FPaths::ProjectSavedDir(), *GetWorld()->GetMapName(), Index), false, false);
		return;
	}
	bTaken = false;
	++Index;
	TArray<FString> Part;
	if (!Spots.IsValidIndex(Index) || Spots[Index].ParseIntoArray(Part, TEXT(",")) < 5)
	{
		// -LOBoneDump: live component-space bones of the cast, for checking a new body's rig.
		if (FParse::Param(FCommandLine::Get(), TEXT("LOBoneDump")))
		{
			for (const TPair<TWeakObjectPtr<ULOBodyComponent>, FLOPose>& Person : People)
			{
				ULOBodyComponent* Body = Person.Key.Get();
				if (!Body || !Body->GetSkeletalMeshAsset())
				{
					continue;
				}
				for (const TCHAR* Bone : { TEXT("hand_r"), TEXT("index_metacarpal_r"), TEXT("index_01_r"), TEXT("index_03_r"), TEXT("thumb_01_r"), TEXT("lowerarm_twist_02_r"), TEXT("head") })
				{
					const FTransform T = Body->GetSocketTransform(Bone, RTS_Component);
					UE_LOG(LogLastOut, Display, TEXT("BONEDUMP %s %s loc %s scale %s"), *Body->GetSkeletalMeshAsset()->GetName(), Bone, *T.GetLocation().ToCompactString(), *T.GetScale3D().ToCompactString());
				}
			}
		}
		UE_LOG(LogLastOut, Display, TEXT("SHOTS DONE"));
		Controller->ConsoleCommand(TEXT("quit"));
		NextAt = Now + 1000.0;
		return;
	}
	Camera->SetActorLocationAndRotation(FVector(FCString::Atof(*Part[0]), FCString::Atof(*Part[1]), FCString::Atof(*Part[2])), FRotator(FCString::Atof(*Part[4]), FCString::Atof(*Part[3]), 0));
	Controller->SetViewTarget(Camera);
	// -LOCheckpoint: a BLUEFOR checkpoint on the east highway (two barriers, a spike strip, a car across the lane).
	if (Index == 0 && FParse::Param(FCommandLine::Get(), TEXT("LOCheckpoint")))
	{
		for (const FVector& At : { FVector(12860, 330, 57), FVector(12860, -330, 57), FVector(12300, 0, 4) })
		{
			if (ALORoadblock* Block = GetWorld()->SpawnActor<ALORoadblock>(At, FRotator::ZeroRotator); Block && At.Z < 10.0)
			{
				Block->SetSpikes();
			}
		}
		if (ALOCharacter* Driver = Cast<ALOCharacter>(Controller->GetPawn()))
		{
			if (ALOVehicle* Car = GetWorld()->SpawnActor<ALOVehicle>(FVector(13150, -60, 120), FRotator(0, 75, 0)))
			{
				Car->Setup(TEXT("Kestrel"), Driver->GetPlayerState<ALOPlayerState>());
			}
		}
	}
	// -LOCash=X,Y,Z: a sale payout on the ground there, belonging to the camera's player (shows the HUD chip too).
	if (FString CashAt; Index == 0 && FParse::Value(FCommandLine::Get(), TEXT("LOCash="), CashAt, false))
	{
		TArray<FString> Parts;
		CashAt.ParseIntoArray(Parts, TEXT(","));
		if (Parts.Num() == 3)
		{
			const FVector At(FCString::Atod(*Parts[0]), FCString::Atod(*Parts[1]), FCString::Atod(*Parts[2]));
			if (ALOCashPile* Pile = GetWorld()->SpawnActor<ALOCashPile>(At, FRotator(0, 20, 0)))
			{
				Pile->Amount = 48250;
				Pile->SellerName = Controller->PlayerState ? Controller->PlayerState->GetPlayerName() : FString();
			}
		}
	}
	if (Index == 0 && FParse::Param(FCommandLine::Get(), TEXT("LODrill")))
	{
		for (TActorIterator<ALOVaultDoor> It(GetWorld()); It; ++It)
		{
			It->PreviewDrill();
		}
	}
	if (Index == 0 && FParse::Param(FCommandLine::Get(), TEXT("LOCast")))
	{
		SpawnCast(Camera->GetActorTransform());
	}
	// Long enough for textures, shadows and exposure to settle.
	NextAt = Now + 5.0;
}

void ULOShotTour::SpawnCast(const FTransform& View)
{
	if (FParse::Param(FCommandLine::Get(), TEXT("LOCars")))
	{
		ALOCharacter* Driver = Cast<ALOCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn());
		for (int32 I = 0; I < 4 && Driver; ++I)
		{
			const FRotator Flat(0, View.Rotator().Yaw, 0);
			const FVector At = View.GetLocation() * FVector(1, 1, 0) + Flat.RotateVector(FVector(950, (I - 1.5) * 480, 120));
			if (ALOVehicle* Car = GetWorld()->SpawnActor<ALOVehicle>(At, Flat + FRotator(0, 125, 0)))
			{
				Car->Setup(I == 0 ? TEXT("Kestrel") : I == 1 ? TEXT("Runner") : I == 2 ? TEXT("Bulwark") : TEXT("Hauler"), Driver->GetPlayerState<ALOPlayerState>());
				// -LOLivery: every other car in the board's gold livery.
				if (FParse::Param(FCommandLine::Get(), TEXT("LOLivery")) && I % 2 == 0)
				{
					Car->SetLivery(TEXT("LiveryIngot"));
				}
				if (I == 1)
				{
					Car->OnInteractCompleted(Driver);
				}
			}
		}
		return;
	}
	// -LOPortrait: people standing close to the camera, for judging faces, clothing and gear at full resolution.
	if (FParse::Param(FCommandLine::Get(), TEXT("LOPortrait")))
	{
		static const int32 Tops[] = { 1, 4, 5, 3, 7 };
		static const int32 Bottoms[] = { 2, 4, 1, 5, 3 };
		for (int32 I = 0; I < 5; ++I)
		{
			FLOOutfit Outfit;
			Outfit.bFemale = I == 4;
			Outfit.Skin = ULOGameSettings::GetSkinColor((I * 2 + 1) % ULOGameSettings::SkinCount);
			Outfit.Look = I * 7;
			FLOStyle Style;
			Style.Top = Tops[I];
			Style.Bottom = Bottoms[I];
			Outfit.Style = Style.Pack();
			Outfit.Shirt = FLOStyle::TopColorOf(Style.Top);
			Outfit.Trousers = FLOStyle::BottomColorOf(Style.Bottom);
			Outfit.Torso = I == 1 ? FName(TEXT("SM_LO_Vest")) : I == 2 ? FName(TEXT("SM_LO_VestHeavy")) : FName();
			Outfit.Pack = I == 2 || I == 4 ? FName(TEXT("SM_LO_Pack")) : FName();
			Outfit.Weapon = I == 3 ? FName(TEXT("SM_LO_Latch1")) : FName();
			const FRotator Flat(0, View.Rotator().Yaw, 0);
			FVector At = View.GetLocation() + Flat.RotateVector(FVector(300, (I - 2.f) * 78, 0));
			FHitResult Hit;
			if (GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 100), At - FVector(0, 0, 600), ECC_Visibility))
			{
				At = Hit.ImpactPoint;
			}
			AActor* Actor = GetWorld()->SpawnActor<AActor>();
			ULOBodyComponent* Body = NewObject<ULOBodyComponent>(Actor);
			Actor->SetRootComponent(Body);
			Body->RegisterComponent();
			Actor->SetActorLocationAndRotation(At, Flat + FRotator(0, 10, 0));
			Body->Dress(Outfit);
			FLOPose Pose;
			Pose.Stance = I == 3 ? 1 : 0;
			People.Emplace(Body, Pose);
		}
		return;
	}
	// -LOPoses: the hand signs, a cuffed prisoner and a limp body, close to the camera.
	if (FParse::Param(FCommandLine::Get(), TEXT("LOPoses")))
	{
		for (int32 I = 0; I < 8; ++I)
		{
			FLOOutfit Outfit;
			Outfit.bFemale = I % 3 == 1;
			Outfit.Skin = ULOGameSettings::GetSkinColor((I * 2) % ULOGameSettings::SkinCount);
			Outfit.Look = I * 3;
			Outfit.Pack = I == 5 ? FName() : FName(TEXT("SM_LO_Pack"));
			FLOPose Pose;
			if (I < 5)
			{
				Pose.Gesture = uint8(I + 1);
			}
			Pose.bCuffed = I == 5;
			Pose.Stance = I == 4 ? 1 : 0;
			Outfit.Weapon = I == 4 ? FName(TEXT("SM_LO_Latch1")) : FName();
			const FRotator Flat(0, View.Rotator().Yaw, 0);
			FVector At = View.GetLocation() + Flat.RotateVector(FVector(470, (I - 3.5f) * 105, 0));
			FHitResult Hit;
			if (GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 100), At - FVector(0, 0, 600), ECC_Visibility))
			{
				At = Hit.ImpactPoint;
			}
			AActor* Actor = GetWorld()->SpawnActor<AActor>();
			ULOBodyComponent* Body = NewObject<ULOBodyComponent>(Actor);
			Actor->SetRootComponent(Body);
			Body->RegisterComponent();
			// The cuffed one shows the back, so the cuffs are in view.
			Actor->SetActorLocationAndRotation(At, Flat + FRotator(0, I == 5 ? 200 : 10, 0));
			Body->Dress(Outfit);
			if (I >= 6 && Body->GetPhysicsAsset())
			{
				// Limp bodies: full ragdoll, dropped from standing height.
				Body->SetCollisionProfileName(TEXT("Ragdoll"));
				Body->SetAllBodiesSimulatePhysics(true);
				Body->SetSimulatePhysics(true);
				Body->WakeAllRigidBodies();
				Body->SetAllPhysicsLinearVelocity(Flat.RotateVector(FVector(-150, I == 6 ? 80 : -80, 0)));
			}
			People.Emplace(Body, Pose);
		}
		return;
	}
	// -LOFaces: bare heads close to the camera.
	if (FParse::Param(FCommandLine::Get(), TEXT("LOFaces")))
	{
		for (int32 I = 0; I < 8; ++I)
		{
			FLOOutfit Outfit;
			Outfit.bFemale = I % 2 == 1;
			Outfit.Skin = ULOGameSettings::GetSkinColor(I % ULOGameSettings::SkinCount);
			Outfit.Look = 3 + I * 5;
			static const TCHAR* Charms[] = { TEXT("SM_LO_CharmWire"), TEXT("SM_LO_CharmKeyring"), TEXT("SM_LO_CharmDice") };
			Outfit.Patch = TEXT("SM_LO_PatchRecon");
			Outfit.Charm = Charms[I % 3];
			Outfit.Tattoo = TEXT("SM_LO_TattooLedger");
			const FRotator Flat(0, View.Rotator().Yaw, 0);
			AActor* Actor = GetWorld()->SpawnActor<AActor>();
			ULOBodyComponent* Body = NewObject<ULOBodyComponent>(Actor);
			Actor->SetRootComponent(Body);
			Body->RegisterComponent();
			Actor->SetActorLocationAndRotation(View.GetLocation() + Flat.RotateVector(FVector(130 + (I / 4) * 45, (I % 4 - 1.5) * 52 + (I / 4) * 20, -165)), Flat + FRotator(0, 90 + (I % 3 - 1) * 25, 0));
			Body->Dress(Outfit);
			People.Emplace(Body, FLOPose());
		}
		return;
	}
	for (int32 I = 0; I < 12; ++I)
	{
		FLOOutfit Outfit;
		Outfit.bFemale = I % 2 == 1;
		Outfit.Skin = ULOGameSettings::GetSkinColor(I % ULOGameSettings::SkinCount);
		Outfit.Mark = 1 + I % 4;
		Outfit.Look = I;
		FLOPose Pose;
		const TCHAR* Heads[] = { TEXT("SM_LO_Cap"), TEXT("SM_LO_Beanie"), TEXT("SM_LO_HardHat"), TEXT("SM_LO_Helmet") };
		Outfit.Headwear = I % 5 == 4 ? FName() : FName(Heads[I % 4]);
		static const TCHAR* Masks[] = { TEXT("SM_LO_Mask"), TEXT("SM_LO_MaskDriller"), TEXT("SM_LO_MaskSilence"), TEXT("SM_LO_MaskLastOut") };
		Outfit.Face = I % 3 == 1 ? FName(Masks[(I / 3) % 4]) : FName();
		Outfit.Torso = I % 3 == 0 ? FName() : FName(I % 2 ? TEXT("SM_LO_Vest") : TEXT("SM_LO_VestHeavy"));
		Outfit.Pack = I % 4 == 3 ? FName(TEXT("SM_LO_Pack")) : FName();
		static const TCHAR* CastCharms[] = { TEXT("SM_LO_CharmWire"), TEXT("SM_LO_CharmKeyring"), TEXT("SM_LO_CharmDice") };
		Outfit.Patch = TEXT("SM_LO_PatchRecon");
		Outfit.Charm = CastCharms[I % 3];
		Outfit.Tattoo = TEXT("SM_LO_TattooLedger");
		switch (I)
		{
		case 1: Pose.Velocity = FVector(400, 0, 0); break;
		case 2: Pose.Stance = 1; break;
		case 3: Pose.Stance = 2; break;
		case 4: Pose.Stance = 2; Pose.Velocity = FVector(400, 0, 0); break;
		case 5: Pose.bHandsUp = true; break;
		case 6: Pose.bReach = true; break;
		case 7: Pose.bMasking = true; break;
		case 8: Pose.bSeated = true; break;
		case 9: Pose.bSeated = Pose.bDriving = true; break;
		case 10: Pose.bDead = true; break;
		case 11: Pose.Velocity = FVector(130, 0, 0); break;
		default: break;
		}
		const TCHAR* Guns[] = { TEXT("SM_LO_Wasp2"), TEXT("SM_LO_Corvid3"), TEXT("SM_LO_Dockhammer1"), TEXT("SM_LO_Ridgeline2") };
		if (I < 4)
		{
			Pose = FLOPose();
			Pose.Stance = 2;
			Outfit.Face = NAME_None;
			Outfit.Torso = *FString::Printf(TEXT("SM_LO_Armor%d"), I + 1);
			Outfit.Headwear = *FString::Printf(TEXT("SM_LO_Helm%d"), FMath::Min(3, I + 1));
		}
		Outfit.Weapon = Pose.Stance == 2 ? FName(Guns[I % 4]) : Pose.Stance == 1 ? FName(TEXT("SM_LO_Latch3")) : FName();
		const FRotator Flat(0, View.Rotator().Yaw, 0);
		FVector At = View.GetLocation() + Flat.RotateVector(FVector(350 + (I / 6) * 260, (I % 6 - 2.5) * 115, 0));
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 100), At - FVector(0, 0, 600), ECC_Visibility))
		{
			At = Hit.ImpactPoint;
		}
		AActor* Actor = GetWorld()->SpawnActor<AActor>();
		ULOBodyComponent* Body = NewObject<ULOBodyComponent>(Actor);
		Actor->SetRootComponent(Body);
		Body->RegisterComponent();
		Actor->SetActorLocationAndRotation(At, Flat + FRotator(0, I % 6 == 3 ? 0 : 180 - 90 - 25, 0));
		Body->Dress(Outfit);
		People.Emplace(Body, Pose);
	}
}