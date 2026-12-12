// LAST OUT - scripted clients for the unlock tree, worn gear, ammunition, run-overs and the holding cell.
#include "Test/LOTestDriver.h"

#include "EngineUtils.h"
#include "Interaction/LOInteraction.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Player/LOBody.h"
#include "Game/LOGameMode.h"
#include "World/LOSafeArea.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Player/LOUserSettings.h"
#include "Profile/LOProfile.h"
#include "World/LOVehicle.h"

namespace LOTestGear
{
	static int64 Money = 0;
	static int32 Ammo = 0;
	static FGuid Purchase;
	static FGuid Instance;
}

void ULOTestDriver::BuildGear()
{
	auto Rook = [this]() { return FindDesk(uint8(ELODeskService::Board)); };
	auto Have = [this](const TCHAR* Id) { return PS()->Inventory.Count(Id); };
	auto Wear = [this](const TCHAR* Id)
	{
		for (const FLOItemInstance& Item : PS()->Inventory.Items)
		{
			if (Item.ItemId == Id) { PC()->ServerEquipGear(Item.InstanceId, true); return; }
		}
	};
	auto Worn = [this](ELOGearSlot Slot, const TCHAR* Id) { const FLOItemInstance* Item = PS()->Inventory.Worn(Slot); return Item && Item->ItemId == Id; };
	auto Learn = [this](const TCHAR* Id)
	{
		const FName Name(Id);
		Step(FString(TEXT("U unlocks ")) + Id, [this, Name]() { LOTestGear::Money = PS()->Currency; PC()->ServerResearch(Name); }, [this, Name]()
		{
			return PS()->Unlocks.Contains(Name) && PS()->Currency == LOTestGear::Money - ULOGameSettings::FindUnlock(Name)->Cost;
		});
	};
	auto Buy = [this, Have](const TCHAR* Id, const TCHAR* Item, bool bCity)
	{
		const FName Name(Id);
		Step(FString(bCity ? TEXT("U city price for ") : TEXT("U home price for ")) + Id, [this, Name]()
		{
			LOTestGear::Money = PS()->Currency;
			LOTestGear::Purchase = FGuid::NewGuid();
			PC()->ServerBuyGear(LOTestGear::Purchase, Name);
		}, [this, Name, Have, Item, bCity]()
		{
			return Have(Item) > 0 && PS()->Currency == LOTestGear::Money - LOSettlement::GetGearPrice(*ULOGameSettings::FindUnlock(Name), bCity);
		});
	};

	Step(TEXT("U arrives in the safe area"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return InSafeArea(); }, 60.0);
	Step(TEXT("U has money"), [this]() { PC()->ServerTestGive(TEXT("Rations"), 1, 20000); }, [this]() { return PS()->Currency == 20000; });
	After(TEXT("U no unlocks away from the board"), 1.5, [this]() { PC()->ServerResearch(TEXT("LightRounds")); }, [this]() { return PS()->Unlocks.IsEmpty() && PS()->Currency == 20000; });
	GoTo(TEXT("unlock board"), Rook);
	After(TEXT("U prerequisites are enforced"), 1.5, [this]() { PC()->ServerResearch(TEXT("Wasp1")); }, [this]() { return PS()->Unlocks.IsEmpty() && PS()->Currency == 20000; });
	After(TEXT("U locked gear cannot be bought at home"), 1.5, [this]() { PC()->ServerBuyGear(FGuid::NewGuid(), TEXT("Latch1")); }, [this]() { return PS()->Currency == 20000; });
	for (const TCHAR* Id : { TEXT("LightRounds"), TEXT("Latch1"), TEXT("Wasp1"), TEXT("Armor1"), TEXT("Helm1") }) { Learn(Id); }
	After(TEXT("U paid once only"), 1.5, [this]() { LOTestGear::Money = PS()->Currency; PC()->ServerResearch(TEXT("Wasp1")); }, [this]() { return PS()->Currency == LOTestGear::Money; });
	After(TEXT("U district gate holds"), 1.5, [this]() { PC()->ServerResearch(TEXT("Wasp2")); }, [this]() { return !PS()->Unlocks.Contains(TEXT("Wasp2")) && PS()->Currency == LOTestGear::Money; });
	Buy(TEXT("Wasp1"), TEXT("Wasp1"), false);
	After(TEXT("U the same purchase is not charged twice"), 1.5, [this]() { LOTestGear::Money = PS()->Currency; PC()->ServerBuyGear(LOTestGear::Purchase, TEXT("Wasp1")); }, [this, Have]() { return Have(TEXT("Wasp1")) == 1 && PS()->Currency == LOTestGear::Money; });
	Buy(TEXT("Latch1"), TEXT("Latch1"), false);
	Buy(TEXT("Armor1"), TEXT("Armor1"), false);
	Buy(TEXT("Helm1"), TEXT("Helm1"), false);
	Buy(TEXT("LightRounds"), TEXT("AmmoLight"), false);
	for (const TCHAR* Page : { TEXT("gear"), TEXT("unlocks") })
	{
		const bool bGear = FCString::Strcmp(Page, TEXT("gear")) == 0;
		if (bGear)
		{
			Step(TEXT("U wears the SMG"), [Wear]() { Wear(TEXT("Wasp1")); }, [Worn]() { return Worn(ELOGearSlot::Primary, TEXT("Wasp1")); });
			Step(TEXT("U wears the sidearm"), [Wear]() { Wear(TEXT("Latch1")); }, [Worn]() { return Worn(ELOGearSlot::Sidearm, TEXT("Latch1")); });
			Step(TEXT("U wears the vest"), [Wear]() { Wear(TEXT("Armor1")); }, [this, Worn]() { return Worn(ELOGearSlot::Armor, TEXT("Armor1")) && PS()->ShownArmor == TEXT("Armor1"); });
			Step(TEXT("U wears the helmet"), [Wear]() { Wear(TEXT("Helm1")); }, [Worn]() { return Worn(ELOGearSlot::Helmet, TEXT("Helm1")); });
		}
		After(FString(TEXT("U opens the page: ")) + Page, 2.5, [this, bGear]() { PC()->SetPage(bGear ? ELOMenuPage::Inventory : ELOMenuPage::Unlocks); }, [this]() { return PC()->GetPage() != ELOMenuPage::None; });
	}
	Step(TEXT("menu closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

	GoTo(TEXT("travel terminal"), [this]() { return FindNamed(ALOTravelTerminal::StaticClass(), NAME_None); });
	// The safe area is on the same map as the city, so wait for another copy of it, not just the map name.
	Step(TEXT("U gear is still worn in Raven's Gate"), [this]()
	{
		const ALOGameState* GS = GetWorld()->GetGameState<ALOGameState>();
		LOTestGear::Instance = GS ? GS->InstanceId : FGuid();
		PC()->ServerTravelTo(TEXT("RavensGate"));
	}, [this, Worn]()
	{
		const ALOGameState* GS = GetWorld()->GetGameState<ALOGameState>();
		return GS && GS->InstanceId.IsValid() && GS->InstanceId != LOTestGear::Instance && Me() && PS()->ZoneId == TEXT("LivingCore") && Worn(ELOGearSlot::Primary, TEXT("Wasp1")) && Worn(ELOGearSlot::Armor, TEXT("Armor1")) && PS()->Unlocks.Num() == 5;
	}, 60.0);
	GoTo(TEXT("Outfitter"), [this]() { return FindNamed(ALOOutfitter::StaticClass(), NAME_None); });
	Step(TEXT("U E opens the Outfitter"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Outfitter; });
	After(TEXT("U the Outfitter page stays"), 2.0, nullptr, [this]() { return PC()->GetPage() == ELOMenuPage::Outfitter; });
	Buy(TEXT("Helm2"), TEXT("Helm2"), true);
	After(TEXT("U top tier is not sold in the city"), 1.5, [this]() { LOTestGear::Money = PS()->Currency; PC()->ServerBuyGear(FGuid::NewGuid(), TEXT("Armor4")); }, [this]() { return PS()->Currency == LOTestGear::Money; });
	Step(TEXT("outfitter closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

	Step(TEXT("W masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	Step(TEXT("W the SMG is in hand"), nullptr, [this]() { return PS()->ShownWeapon == TEXT("Wasp1"); });
	// Down the sights the gun is held up to the camera: its sight point straight ahead of the eye, barrel along the view,
	// the body out of the owner's sight. Letting go puts the gun back in the hand.
	auto InSights = [this]()
	{
		const ULOBodyComponent* Body = Me()->GetBody();
		const UStaticMeshComponent* Gun = Body ? Body->GetWeaponComponent() : nullptr;
		if (!Me()->IsUsingSights() || !Gun || !Gun->GetStaticMesh() || Gun->GetAttachParent() != Me()->Camera || Gun->bOwnerNoSee || !Body->bOwnerNoSee)
		{
			return false;
		}
		// Measured against the view the player really sees (the camera manager's point of view), not the camera
		// component: the sight point must sit on the screen centre and the barrel must point along the view.
		const APlayerCameraManager* Manager = PC()->PlayerCameraManager;
		const FVector Eye = Manager->GetCameraLocation();
		const FVector Ahead = Manager->GetCameraRotation().Vector();
		const FVector Sight = Gun->GetComponentTransform().TransformPosition(Me()->GetSightPoint());
		const FVector Barrel = Gun->GetComponentTransform().TransformVectorNoScale(FVector(0, 1, 0));
		const float OffCentre = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((Sight - Eye).GetSafeNormal() | Ahead, -1.0, 1.0)));
		UE_LOG(LogLastOut, Display, TEXT("TEST sights: %.3f deg off centre, %.1f cm out, eye %s camera %s"), OffCentre, (Sight - Eye) | Ahead,
			*Eye.ToCompactString(), *Me()->Camera->GetComponentLocation().ToCompactString());
		return OffCentre < 0.1f && FMath::Abs(((Sight - Eye) | Ahead) - Me()->GetSightAhead()) < 1.0 && (Barrel | Ahead) > 0.999;
	};
	auto InHand = [this]()
	{
		const ULOBodyComponent* Body = Me()->GetBody();
		const UStaticMeshComponent* Gun = Body ? Body->GetWeaponComponent() : nullptr;
		return !Me()->IsAiming() && !Me()->IsUsingSights() && Gun && Gun->GetAttachParent() == Body && !Body->bOwnerNoSee;
	};
	Step(TEXT("W right mouse aims the SMG"), [this]() { Key(EKeys::RightMouseButton, true); }, [this]() { return Me()->IsAiming(); });
	// The SMG is a weapon-pack mesh without a Sight socket: its item row's SightOffset (Tools/lo_arms.py) is the sight.
	Step(TEXT("W middle mouse holds the SMG up to the eye"), [this]() { Tap(EKeys::MiddleMouseButton); }, [this, InSights]()
	{
		const FLOItemRow* Row = ULOGameSettings::FindItem(TEXT("Wasp1"));
		return InSights() && Row && !Row->SightOffset.IsZero() && Me()->GetSightPoint().Equals(Row->SightOffset);
	}, 5.0);
	Step(TEXT("W letting go of right mouse puts it back in the hand"), [this]() { Key(EKeys::RightMouseButton, false); }, InHand, 5.0);
	Step(TEXT("W R loads it from the pack"), [this]() { LOTestGear::Ammo = PS()->Inventory.Count(TEXT("AmmoLight")) + Me()->Loaded; Tap(EKeys::R); }, [this]()
	{
		return Me()->Loaded == 25 && PS()->Inventory.Count(TEXT("AmmoLight")) == LOTestGear::Ammo - 25;
	});
	Step(TEXT("W firing uses rounds"), [this]() { Key(EKeys::LeftMouseButton, true); }, [this]() { return Me()->Loaded <= 15; });
	Step(TEXT("W runs dry and reloads by itself"), nullptr, [this]() { return Me()->Loaded <= 5 && PS()->Inventory.Count(TEXT("AmmoLight")) < 5; }, 20.0);
	Step(TEXT("stopped firing"), [this]() { Key(EKeys::LeftMouseButton, false); }, []() { return true; });
	Step(TEXT("W 2 draws the sidearm"), [this]() { Tap(EKeys::Two); }, [this]() { return PS()->ShownWeapon == TEXT("Latch1"); });
	// The sidearm is one of ours, with a Sight socket: the eye lines up with it.
	Step(TEXT("W right mouse aims the sidearm"), [this]() { Key(EKeys::RightMouseButton, true); }, [this]() { return Me()->IsAiming(); });
	Step(TEXT("W the sidearm's Sight socket lines up with the eye"), [this]() { Tap(EKeys::MiddleMouseButton); }, [this, InSights]()
	{
		const UStaticMeshComponent* Gun = Me()->GetBody()->GetWeaponComponent();
		return InSights() && Gun->DoesSocketExist(ALOCharacter::SightSocket);
	}, 5.0);
	Step(TEXT("W the sidearm goes back in the hand"), [this]() { Key(EKeys::RightMouseButton, false); }, InHand, 5.0);
	Step(TEXT("W 1 goes back to the SMG"), [this]() { Tap(EKeys::One); }, [this]() { return PS()->ShownWeapon == TEXT("Wasp1"); });
	Step(TEXT("W death drops everything worn"), [this]() { PC()->ServerTestKill(); }, [this]() { return Me() && !Me()->IsDead() && PS()->Inventory.Items.IsEmpty() && PS()->IsProtectedSettler(); }, 30.0);
	Step(TEXT("U unlocks survive death"), nullptr, [this]() { return PS()->Unlocks.Num() == 5; });
}

// ---------------------------------------------------------------- Two clients on one road

void ULOTestDriver::BuildRoad(bool bDriver)
{
	const FString Mine = bDriver ? TEXT("driver") : TEXT("walker");
	const FString Theirs = bDriver ? TEXT("walker") : TEXT("driver");
	static const FVector Spot(-800, -480, 110);
	auto Other = [this, Mine, Theirs]() -> ALOCharacter*
	{
		const FString Name = PS()->GetPlayerName().Replace(*Mine, *Theirs);
		for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
		{
			const ALOPlayerState* State = It->GetPlayerState<ALOPlayerState>();
			if (State && State->GetPlayerName() == Name) { return *It; }
		}
		return nullptr;
	};
	auto MyVehicle = [this]() -> ALOVehicle*
	{
		for (TActorIterator<ALOVehicle> It(GetWorld()); It; ++It)
		{
			if (It->OwnerName == PS()->GetPlayerName()) { return *It; }
		}
		return nullptr;
	};
	auto Pool = [this]() -> AActor*
	{
		AActor* Best = nullptr;
		for (TActorIterator<ALOMotorPool> It(GetWorld()); It; ++It)
		{
			if (!Best || FMath::Abs(It->GetActorLocation().X + 2500.0) < FMath::Abs(Best->GetActorLocation().X + 2500.0)) { Best = *It; }
		}
		return Best;
	};
	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);

	if (!bDriver)
	{
		auto Stand = [this](const FString& Name)
		{
			Step(Name, [this]() { PC()->ServerTestTeleport(Spot); }, [this]() { return Me() && !Me()->IsDown() && FVector::Dist2D(Me()->GetActorLocation(), Spot) < 150.0; });
		};
		for (int32 Round = 1; Round <= 2; ++Round)
		{
			Stand(FString::Printf(TEXT("on the road, round %d"), Round));
			Step(TEXT("K knocked down by a Settler"), nullptr, [this]() { return Me() && Me()->IsDown(); }, 150.0);
			Step(TEXT("K back up and unhurt"), nullptr, [this]() { return Me() && !Me()->IsDown() && !Me()->IsDead() && Me()->Health == Me()->GetMaxHealth(); });
		}
		Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
		Stand(TEXT("on the road as a Raider"));
		Step(TEXT("K knocked down by a Raider"), nullptr, [this]() { return Me() && Me()->IsDown(); }, 200.0);
		Step(TEXT("K and hurt"), nullptr, [this]() { return Me() && (Me()->IsDead() || Me()->Health < Me()->GetMaxHealth()); });
		return;
	}

	auto Take = [this, Pool, MyVehicle](const FString& Round)
	{
		GoTo(TEXT("motor pool ") + Round, Pool);
		Step(TEXT("borrows a vehicle"), [this]() { PC()->ServerVehicle(TEXT("Runner"), false); }, [MyVehicle]() { return MyVehicle() && FVector::Dist2D(MyVehicle()->GetActorLocation(), FVector(-2500, -480, 0)) < 300.0; });
		Step(TEXT("beside it"), [this, MyVehicle]() { PC()->ServerTestTeleport(MyVehicle()->GetActorTransform().TransformPositionNoScale(FVector(0, 190, 60))); }, [this, MyVehicle]()
		{
			if (!Me() || !MyVehicle() || !ULOInteractionComponent::IsInRange(Me(), MyVehicle(), 0.f)) { return false; }
			Face(MyVehicle());
			return true;
		});
		Step(TEXT("gets in"), [this]() { Tap(EKeys::E); }, [this, MyVehicle]() { return Me()->Vehicle && Me()->Vehicle == MyVehicle(); });
	};
	auto Ready = [Other]() { return Other() && !Other()->IsDown() && !Other()->IsDead() && FVector::Dist2D(Other()->GetActorLocation(), Spot) < 150.0; };

	Take(TEXT("1"));
	Step(TEXT("walker ahead"), nullptr, Ready, 90.0);
	Step(TEXT("K first run-over is a warning"), [this]() { Key(EKeys::W, true); }, [this]() { return PS()->Offences == 1; }, 20.0);
	Step(TEXT("stops"), [this]() { Key(EKeys::W, false); }, [this]() { return Me()->Vehicle && FMath::Abs(Me()->Vehicle->GetSpeed()) < 60.f; });
	Step(TEXT("gets out"), [this]() { Tap(EKeys::E); }, [this]() { return !Me()->Vehicle; });
	Take(TEXT("2"));
	Step(TEXT("walker ahead again"), nullptr, Ready, 90.0);
	Step(TEXT("K second one means the cell"), [this]() { Key(EKeys::W, true); }, [this]() { return PS()->CellSeconds > 0 && !Me()->Vehicle && FVector::Dist2D(Me()->GetActorLocation(), FVector(-8300, -3800, 0)) < 420.0; }, 20.0);
	Step(TEXT("key up"), [this]() { Key(EKeys::W, false); }, []() { return true; });
	After(TEXT("K no masks in the cell"), 2.0, [this]() { Tap(EKeys::M); }, [this]() { return !PS()->bMaskOn && PS()->CellSeconds > 0; });
	After(TEXT("K leaving is undone"), 2.5, [this]() { PC()->ServerTestTeleport(FVector(-7000, 0, 110)); }, [this]() { return FVector::Dist2D(Me()->GetActorLocation(), FVector(-8300, -3800, 0)) < 420.0 || PS()->CellSeconds == 0; });
	Step(TEXT("K released on the same map"), nullptr, [this]() { return PS()->CellSeconds == 0 && FVector::Dist2D(Me()->GetActorLocation(), FVector(-8300, -3800, 0)) > 800.0; }, 60.0);
	Take(TEXT("3"));
	Step(TEXT("masked at the wheel"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	Step(TEXT("walker ahead as a Raider"), nullptr, Ready, 90.0);
	Step(TEXT("K Raider run-over hurts"), [this]() { Key(EKeys::W, true); }, [Other]() { return Other() && (Other()->IsDead() || Other()->Health < Other()->GetMaxHealth()); }, 20.0);
	Step(TEXT("key up again"), [this]() { Key(EKeys::W, false); }, [this]() { return PS()->Offences == 0; });
}
