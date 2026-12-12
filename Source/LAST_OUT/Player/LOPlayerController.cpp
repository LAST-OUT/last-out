#include "Player/LOPlayerController.h"
#include "World/LOCashPile.h"
#include "Game/LOShops.h"

#include "Camera/CameraComponent.h"
#include "Engine/DataTable.h"
#include "Engine/DebugCameraController.h"
#include "Engine/GameViewportClient.h"
#include "TimerManager.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Game/LOGameMode.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Interaction/LOInteraction.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerState.h"
#include "Player/LOSounds.h"
#include "Player/LOUserSettings.h"
#include "Test/LOTestDriver.h"
#include "UI/SLOMenu.h"
#include "World/LOBase.h"
#include "World/LOVehicle.h"
#include "World/LOWorldActors.h"

#define LOCTEXT_NAMESPACE "LastOut"

void ALOPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	ApplyInteractKey();
	ULOUserSettings::Get().ApplyLook();
	// Field of view from the settings onto whatever we are driving or walking as (cheap, and picks up new pawns).
	FTimerHandle Fov;
	GetWorldTimerManager().SetTimer(Fov, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (APawn* Mine = GetPawn())
		{
			const float Want = FMath::Clamp(ULOUserSettings::Get().FieldOfView, 70.f, 110.f);
			if (ALOCharacter* Walker = Cast<ALOCharacter>(Mine))
			{
				// Aiming narrows the view from this; the character eases its own camera.
				Walker->SetBaseFov(Want);
				return;
			}
			TInlineComponentArray<UCameraComponent*> Cameras(Mine);
			for (UCameraComponent* Camera : Cameras)
			{
				Camera->SetFieldOfView(Want);
			}
		}
	}), 0.25f, true);
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Menu = SNew(SLOMenu).Controller(this);
		Viewport->AddViewportWidgetContent(Menu.ToSharedRef(), 10);
		SetPage(ELOMenuPage::None);
	}
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("LOTestClient")))
	{
		NewObject<ULOTestDriver>(this)->RegisterComponent();
	}
#endif
}

void ALOPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Menu.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
		{
			Viewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
		}
		Menu.Reset();
	}
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Input

void ALOPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);

	BaseContext = NewObject<UInputMappingContext>(this);
	InteractContext = NewObject<UInputMappingContext>(this);
	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};
	auto Button = [&](const TCHAR* Name, FKey Key)
	{
		UInputAction* Action = MakeAction(Name, EInputActionValueType::Boolean);
		BaseContext->MapKey(Action, Key);
		return Action;
	};

	UInputAction* Move = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	auto MapMove = [&](FKey Key, bool bForward, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = BaseContext->MapKey(Move, Key);
		if (bForward)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(BaseContext)); // X -> Y
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(BaseContext));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::A, false, true);
	UInputAction* Look = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	BaseContext->MapKey(Look, EKeys::Mouse2D);

	UInputAction* JumpAction = Button(TEXT("IA_Jump"), EKeys::SpaceBar);
	UInputAction* Sprint = Button(TEXT("IA_Sprint"), EKeys::LeftShift);
	UInputAction* Fire = Button(TEXT("IA_Fire"), EKeys::LeftMouseButton);
	UInputAction* MaskAction = Button(TEXT("IA_Mask"), EKeys::M);
	UInputAction* Surrender = Button(TEXT("IA_Surrender"), EKeys::G);
	UInputAction* Crew = Button(TEXT("IA_Crew"), EKeys::P);
	Input->BindAction(Crew, ETriggerEvent::Started, this, &ALOPlayerController::OnCrew);
	UInputAction* TrunkAction = Button(TEXT("IA_Trunk"), EKeys::T);
	Input->BindAction(TrunkAction, ETriggerEvent::Started, this, &ALOPlayerController::OnTrunk);
	UInputAction* HealAction = Button(TEXT("IA_Heal"), EKeys::H);
	Input->BindAction(HealAction, ETriggerEvent::Started, this, &ALOPlayerController::OnHeal);
	Input->BindAction(Button(TEXT("IA_Reload"), EKeys::R), ETriggerEvent::Started, this, &ALOPlayerController::OnReload);
	Input->BindAction(Button(TEXT("IA_Primary"), EKeys::One), ETriggerEvent::Started, this, &ALOPlayerController::OnPrimary);
	Input->BindAction(Button(TEXT("IA_Sidearm"), EKeys::Two), ETriggerEvent::Started, this, &ALOPlayerController::OnSidearm);
	Input->BindAction(Button(TEXT("IA_Unlocks"), EKeys::U), ETriggerEvent::Started, this, &ALOPlayerController::OnUnlocks);
	Input->BindAction(Button(TEXT("IA_Codex"), EKeys::K), ETriggerEvent::Started, this, &ALOPlayerController::OnCodex);
	Input->BindAction(Button(TEXT("IA_Map"), EKeys::N), ETriggerEvent::Started, this, &ALOPlayerController::OnMap);
	UInputAction* Inventory = Button(TEXT("IA_Inventory"), EKeys::Tab);
	UInputAction* Settings = Button(TEXT("IA_Settings"), EKeys::O);
	InteractAction = MakeAction(TEXT("IA_Interact"), EInputActionValueType::Boolean);
	// Hand signs: thumbs up, thumbs down, wave, point, stop.
	const FKey SignKeys[] = { EKeys::Z, EKeys::X, EKeys::C, EKeys::V, EKeys::B };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(SignKeys); ++Index)
	{
		Input->BindActionValueLambda(Button(*FString::Printf(TEXT("IA_Sign%d"), Index + 1), SignKeys[Index]), ETriggerEvent::Started, [this, Index](const FInputActionValue&)
		{
			if (ALOCharacter* Me = GetPawn<ALOCharacter>(); Me && Page == ELOMenuPage::None)
			{
				Me->ServerGesture(uint8(Index + 1));
			}
		});
	}

	Input->BindAction(Move, ETriggerEvent::Triggered, this, &ALOPlayerController::OnMove);
	Input->BindAction(Look, ETriggerEvent::Triggered, this, &ALOPlayerController::OnLook);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ALOPlayerController::OnJump);
	Input->BindAction(Sprint, ETriggerEvent::Started, this, &ALOPlayerController::OnSprint);
	Input->BindAction(Sprint, ETriggerEvent::Completed, this, &ALOPlayerController::OnSprintEnd);
	Input->BindAction(Fire, ETriggerEvent::Triggered, this, &ALOPlayerController::OnFire);
	// Hold right mouse to aim over the shoulder; middle mouse switches to the gun's sights while aiming; Ctrl crouches.
	UInputAction* AimAction = Button(TEXT("IA_Aim"), EKeys::RightMouseButton);
	Input->BindActionValueLambda(AimAction, ETriggerEvent::Started, [this](const FInputActionValue&)
	{
		if (ALOCharacter* Me = GetPawn<ALOCharacter>(); Me && Page == ELOMenuPage::None)
		{
			Me->SetAim(true);
		}
	});
	Input->BindActionValueLambda(AimAction, ETriggerEvent::Completed, [this](const FInputActionValue&)
	{
		if (ALOCharacter* Me = GetPawn<ALOCharacter>())
		{
			Me->SetAim(false);
		}
	});
	Input->BindActionValueLambda(Button(TEXT("IA_Sights"), EKeys::MiddleMouseButton), ETriggerEvent::Started, [this](const FInputActionValue&)
	{
		if (ALOCharacter* Me = GetPawn<ALOCharacter>(); Me && Page == ELOMenuPage::None)
		{
			Me->ToggleSights();
		}
	});
	Input->BindActionValueLambda(Button(TEXT("IA_Crouch"), EKeys::LeftControl), ETriggerEvent::Started, [this](const FInputActionValue&)
	{
		if (ALOCharacter* Me = GetPawn<ALOCharacter>(); Me && Page == ELOMenuPage::None)
		{
			Me->ToggleCrouch();
		}
	});
	Input->BindAction(MaskAction, ETriggerEvent::Started, this, &ALOPlayerController::OnMask);
	Input->BindAction(Surrender, ETriggerEvent::Started, this, &ALOPlayerController::OnSurrender);
	Input->BindAction(Inventory, ETriggerEvent::Started, this, &ALOPlayerController::OnInventory);
	Input->BindAction(Settings, ETriggerEvent::Started, this, &ALOPlayerController::OnSettings);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ALOPlayerController::OnInteract);
	Input->BindAction(InteractAction, ETriggerEvent::Completed, this, &ALOPlayerController::OnInteractEnd);
	Input->BindAction(InteractAction, ETriggerEvent::Canceled, this, &ALOPlayerController::OnInteractEnd);
}

void ALOPlayerController::ApplyInteractKey()
{
	UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Input || !BaseContext)
	{
		return;
	}
	InteractContext->UnmapAll();
	InteractContext->MapKey(InteractAction, ULOUserSettings::Get().InteractKey);
	Input->RemoveMappingContext(InteractContext);
	Input->AddMappingContext(BaseContext, 0);
	Input->AddMappingContext(InteractContext, 1);
}

bool ALOPlayerController::IsReservedKey(const FKey& Key)
{
	static const TSet<FKey> Reserved = { EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::SpaceBar, EKeys::LeftShift, EKeys::M, EKeys::G, EKeys::H, EKeys::P, EKeys::T, EKeys::R, EKeys::U, EKeys::K, EKeys::N, EKeys::One, EKeys::Two, EKeys::Tab, EKeys::O, EKeys::Escape, EKeys::LeftMouseButton, EKeys::RightMouseButton, EKeys::MiddleMouseButton, EKeys::LeftControl, EKeys::Tilde, EKeys::Z, EKeys::X, EKeys::C, EKeys::V, EKeys::B };
	return !Key.IsValid() || Reserved.Contains(Key);
}

void ALOPlayerController::OnMove(const FInputActionValue& Value)
{
	if (APawn* P = GetPawn(); P && Page == ELOMenuPage::None)
	{
		const FVector2D Axis = Value.Get<FVector2D>();
		if (const ALOCharacter* Rider = Cast<ALOCharacter>(P); Rider && Rider->Vehicle)
		{
			DriveInput = Axis;
			return;
		}
		const FRotationMatrix Facing(FRotator(0, GetControlRotation().Yaw, 0));
		P->AddMovementInput(Facing.GetUnitAxis(EAxis::X), Axis.Y);
		P->AddMovementInput(Facing.GetUnitAxis(EAxis::Y), Axis.X);
	}
}

void ALOPlayerController::OnLook(const FInputActionValue& Value)
{
	if (Page == ELOMenuPage::None)
	{
		const FVector2D Axis = Value.Get<FVector2D>();
		AddYawInput(Axis.X);
		AddPitchInput(-Axis.Y);
	}
}

void ALOPlayerController::OnJump() { if (ACharacter* C = GetPawn<ACharacter>()) { C->Jump(); } }
void ALOPlayerController::OnSprint() { if (ALOCharacter* C = GetPawn<ALOCharacter>()) { C->SetSprinting(true); } }
void ALOPlayerController::OnSprintEnd() { if (ALOCharacter* C = GetPawn<ALOCharacter>()) { C->SetSprinting(false); } }

void ALOPlayerController::OnFire()
{
	ALOCharacter* MyCharacter = GetPawn<ALOCharacter>();
	if (!MyCharacter || Page != ELOMenuPage::None)
	{
		return;
	}
	FVector Eye;
	FRotator Rotation;
	GetPlayerViewPoint(Eye, Rotation);
	FVector End = Eye + Rotation.Vector() * ULOGameSettings::Get().WeaponRange;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LOAim), false, MyCharacter);
	FCollisionObjectQueryParams Objects(FCollisionObjectQueryParams::AllObjects);
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Eye, End, Objects, Params))
	{
		End = Hit.ImpactPoint;
	}
	MyCharacter->TryFire(End);
}

void ALOPlayerController::OnInteract()
{
	if (ALOCharacter* MyCharacter = GetPawn<ALOCharacter>(); MyCharacter && Page == ELOMenuPage::None)
	{
		if (MyCharacter->Vehicle)
		{
			MyCharacter->ServerLeaveVehicle();
			return;
		}
		UpdateCandidate();
		MyCharacter->Interaction->InputPressed(Candidate.Get());
	}
}

void ALOPlayerController::OnInteractEnd()
{
	if (ALOCharacter* MyCharacter = GetPawn<ALOCharacter>())
	{
		MyCharacter->Interaction->InputReleased();
	}
}

void ALOPlayerController::OnMask()
{
	if (const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>())
	{
		ServerRequestMask(!PS->bMaskOn);
	}
}

void ALOPlayerController::OnSurrender()
{
	if (ALOCharacter* C = GetPawn<ALOCharacter>())
	{
		C->ServerToggleSurrender();
	}
}

void ALOPlayerController::OnTrunk()
{
	if (Page != ELOMenuPage::None)
	{
		SetPage(ELOMenuPage::None);
		return;
	}
	const ALOCharacter* MyCharacter = GetPawn<ALOCharacter>();
	TrunkVehicle.Reset();
	for (TActorIterator<ALOVehicle> It(GetWorld()); It && MyCharacter; ++It)
	{
		if (ULOInteractionComponent::IsInRange(MyCharacter, *It, 0.f))
		{
			TrunkVehicle = *It;
		}
	}
	if (TrunkVehicle.IsValid())
	{
		SetPage(ELOMenuPage::Trunk);
	}
}

void ALOPlayerController::OnReload() { if (ALOCharacter* C = GetPawn<ALOCharacter>()) { C->ServerReload(); } }
void ALOPlayerController::OnPrimary() { if (ALOCharacter* C = GetPawn<ALOCharacter>()) { C->ServerPickWeapon(false); } }
void ALOPlayerController::OnSidearm() { if (ALOCharacter* C = GetPawn<ALOCharacter>()) { C->ServerPickWeapon(true); } }
void ALOPlayerController::OnUnlocks() { SetPage(Page == ELOMenuPage::None ? ELOMenuPage::Unlocks : ELOMenuPage::None); }
void ALOPlayerController::OnCodex() { SetPage(Page == ELOMenuPage::None ? ELOMenuPage::Codex : ELOMenuPage::None); }
void ALOPlayerController::OnMap() { SetPage(Page == ELOMenuPage::None ? ELOMenuPage::Map : Page == ELOMenuPage::Map ? ELOMenuPage::None : Page); }
void ALOPlayerController::OnCrew() { SetPage(Page == ELOMenuPage::None ? ELOMenuPage::Crew : ELOMenuPage::None); }

void ALOPlayerController::OnHeal()
{
	const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	const FLOItemInstance* Kit = PS ? PS->Inventory.Items.FindByPredicate([](const FLOItemInstance& I) { return I.ItemId == TEXT("MedKit"); }) : nullptr;
	if (Kit)
	{
		ServerUseItem(Kit->InstanceId);
	}
}

void ALOPlayerController::OnInventory() { SetPage(Page == ELOMenuPage::None ? ELOMenuPage::Inventory : ELOMenuPage::None); }
void ALOPlayerController::OnSettings() { SetPage(Page == ELOMenuPage::None ? ELOMenuPage::Settings : ELOMenuPage::None); }

void ALOPlayerController::SetPage(ELOMenuPage NewPage)
{
	const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	if (NewPage == ELOMenuPage::None && PS && PS->bExtracted)
	{
		NewPage = ELOMenuPage::Extracted; // The only way on from here is Return as Settler.
	}
	if (NewPage == ELOMenuPage::None && PS && PS->bShiftOver && !GetPawn())
	{
		NewPage = ELOMenuPage::ShiftOver;
	}
	Page = NewPage;
	if (!Menu.IsValid())
	{
		return;
	}
	Menu->Rebuild();
	if (Page == ELOMenuPage::None)
	{
		SetShowMouseCursor(false);
		SetInputMode(FInputModeGameOnly());
	}
	else
	{
		SetShowMouseCursor(true);
		FInputModeGameAndUI Mode;
		Mode.SetWidgetToFocus(Menu);
		SetInputMode(Mode);
	}
}

void ALOPlayerController::UpdateCandidate()
{
	Candidate.Reset();
	const ALOCharacter* MyCharacter = GetPawn<ALOCharacter>();
	if (!MyCharacter || MyCharacter->IsDead() || MyCharacter->Vehicle)
	{
		return;
	}
	FVector Eye;
	FRotator Rotation;
	GetPlayerViewPoint(Eye, Rotation);
	// Measure from the character's eyes, not the camera: the third-person camera sits behind the body,
	// so a thing between the camera and the player would otherwise look "straight ahead".
	Eye = MyCharacter->GetPawnViewLocation();
	double Best = -2.0;
	auto Consider = [&](AActor* Actor)
	{
		if (ULOInteractionComponent::IsInRange(MyCharacter, Actor, 0.f))
		{
			const double Facing = FVector::DotProduct(Rotation.Vector(), (Actor->GetActorLocation() - Eye).GetSafeNormal());
			if (Facing > Best)
			{
				Best = Facing;
				Candidate = Actor;
			}
		}
	};
	for (TActorIterator<ALOInteractableActor> It(GetWorld()); It; ++It)
	{
		Consider(*It);
	}
	const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	if (PS && PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
		{
			const ALOPlayerState* Other = It->GetPlayerState<ALOPlayerState>();
			if (*It != MyCharacter && !It->IsDead() && Other && Other->PlayerRole == ELOPlayerRole::Raider)
			{
				Consider(*It);
			}
		}
	}
}

void ALOPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (ALOCharacter* Rider = GetPawn<ALOCharacter>(); Rider && Rider->Vehicle && Rider->VehicleSeat == 0 && GetWorld()->GetTimeSeconds() >= NextDrive)
	{
		NextDrive = GetWorld()->GetTimeSeconds() + 0.04;
		Rider->ServerDrive(DriveInput.Y, DriveInput.X);
	}
	DriveInput = FVector2D::ZeroVector;
	UpdateCandidate();
	if (GuideTarget.IsValid() && GetPawn() && FVector::Dist(GuideTarget->GetActorLocation(), GetPawn()->GetActorLocation()) < 260.0)
	{
		GuideTarget.Reset();
	}
	if (Page == ELOMenuPage::Loot && (!LootSource.IsValid() || LootSource->IsActorBeingDestroyed() || !GetPawn() || FVector::Dist(LootSource->GetActorLocation(), GetPawn()->GetActorLocation()) > 450.0))
	{
		LootSource.Reset();
		SetPage(ELOMenuPage::None);
	}
	const double Now = FPlatformTime::Seconds();
	Messages.RemoveAll([Now](const TPair<double, FText>& M) { return Now - M.Key > 6.0; });
	if (Menu.IsValid())
	{
		Menu->RefreshIfChanged();
	}
}

// ---------------------------------------------------------------- Client messages

void ALOPlayerController::AddMessage(const FText& Message)
{
	if (!Message.IsEmpty())
	{
		UE_LOG(LogLastOut, Log, TEXT("MSG %s"), *Message.ToString());
		Messages.Emplace(FPlatformTime::Seconds(), Message);
		if (Page == ELOMenuPage::Extracted)
		{
			ReturnStatus = Message;
		}
		while (Messages.Num() > 5)
		{
			Messages.RemoveAt(0);
		}
	}
}

void ALOPlayerController::ClientNotify_Implementation(const FText& Message)
{
	AddMessage(Message);
}

void ALOPlayerController::ClientAlarm_Implementation(const FLOAlarm& Alarm)
{
	if (Alarm.bClear)
	{
		Alarms.Remove(Alarm.Id);
		return;
	}
	Alarms.Add(Alarm.Id, TPair<double, FLOAlarm>(FPlatformTime::Seconds(), Alarm));
}

void ALOPlayerController::ClientRaidAlert_Implementation(const FLORaidAlert& Alert)
{
	if (Alert.Type == ELORaidAlertType::Resolved)
	{
		Alerts.Remove(Alert.IncidentId);
		AddMessage(LOCTEXT("AlertResolved", "Incident closed."));
		return;
	}
	Alerts.Add(Alert.IncidentId, Alert);
	if (Alert.Type == ELORaidAlertType::Tracked)
	{
		return;
	}
	if (Alert.Type == ELORaidAlertType::Sighting)
	{
		AddMessage(LOCTEXT("AlertSeen", "CAMERA: masked person seen."));
		return;
	}
	AddMessage(FText::Format(Alert.Type == ELORaidAlertType::Started ? LOCTEXT("AlertStart", "RAID ALERT: {0}") : LOCTEXT("AlertLoot", "LOOT TAKEN: {0}"), Alert.ObjectiveName));
}

void ALOPlayerController::ClientExtracted_Implementation(int32 SecuredCount)
{
	LastSecured = SecuredCount;
	ReturnStatus = FText::GetEmpty();
	AddMessage(FText::Format(LOCTEXT("Extracted", "Extracted. {0} items secured."), FText::AsNumber(SecuredCount)));
	SetPage(ELOMenuPage::Extracted);
}

void ALOPlayerController::ClientOpenMarket_Implementation()
{
	SetPage(ELOMenuPage::Market);
}

void ALOPlayerController::ClientGateFade_Implementation(float Seconds)
{
	if (!PlayerCameraManager)
	{
		return;
	}
	PlayerCameraManager->StartCameraFade(0.f, 1.f, Seconds, FLinearColor::Black, false, true);
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this, Seconds]()
	{
		if (PlayerCameraManager)
		{
			PlayerCameraManager->StartCameraFade(1.f, 0.f, Seconds, FLinearColor::Black, false, false);
		}
	}), Seconds + 0.35f, false);
}

void ALOPlayerController::ClientOpenPage_Implementation(uint8 NewPage)
{
	SetPage(ELOMenuPage(NewPage));
}

void ALOPlayerController::ClientOpenMoney_Implementation(uint8 Place)
{
	MoneyPlace = ELOMoneyPlace(FMath::Min<uint8>(Place, uint8(ELOMoneyPlace::Casino)));
	SetPage(ELOMenuPage::Money);
}

void ALOPlayerController::GuideTo(UClass* ActorClass, const FText& Label)
{
	GuideTarget.Reset();
	GuideLabel = Label;
	double Best = TNumericLimits<double>::Max();
	for (TActorIterator<AActor> It(GetWorld(), ActorClass); It && GetPawn(); ++It)
	{
		const double Distance = FVector::DistSquared(It->GetActorLocation(), GetPawn()->GetActorLocation());
		if (Distance < Best)
		{
			Best = Distance;
			GuideTarget = *It;
		}
	}
}

void ALOPlayerController::ClientHitMarker_Implementation(uint8 Flags)
{
	HitMarkerTime = GetWorld()->GetRealTimeSeconds();
	HitMarkerFlags = Flags;
	LOSound::HitConfirm(this, (Flags & 4) != 0);
}

void ALOPlayerController::ClientSaleResult_Implementation(FGuid SaleId, bool bOk, int64 Payout, const FText& Error)
{
	LastSaleId = SaleId;
	bLastSaleOk = bOk;
	LastPayout = Payout;
	AddMessage(bOk ? FText::Format(LOCTEXT("Sold", "Sold for ${0}. The cash is at your feet: take it before someone else does."), FText::AsNumber(Payout)) : Error);
	if (Menu.IsValid())
	{
		Menu->OnSaleResult(SaleId);
	}
}

// ---------------------------------------------------------------- Requests

void ALOPlayerController::ServerRequestMask_Implementation(bool bWantMask)
{
	GetWorld()->GetAuthGameMode<ALOGameMode>()->RequestMask(this, bWantMask);
}

void ALOPlayerController::ServerMoveItem_Implementation(FGuid ItemId, FIntPoint Pos, bool bRotated)
{
	if (ALOPlayerState* PS = GetPlayerState<ALOPlayerState>())
	{
		PS->Inventory.TryMove(ItemId, Pos, bRotated);
		PS->ForceNetUpdate();
	}
}

void ALOPlayerController::ServerEquipBackpack_Implementation(FGuid ItemId)
{
	if (ALOPlayerState* PS = GetPlayerState<ALOPlayerState>())
	{
		PS->Inventory.TryEquipBackpack(ItemId, ULOGameSettings::Get().BaseGridSize);
		PS->ForceNetUpdate();
	}
}

void ALOPlayerController::ServerUnequipBackpack_Implementation()
{
	if (ALOPlayerState* PS = GetPlayerState<ALOPlayerState>())
	{
		if (!PS->Inventory.TryUnequipBackpack(ULOGameSettings::Get().BaseGridSize))
		{
			ClientNotify(LOCTEXT("PackFull", "Make room before taking off the pack."));
		}
		PS->ForceNetUpdate();
	}
}

void ALOPlayerController::ServerEquipGear_Implementation(FGuid ItemId, bool bWear)
{
	ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	if (!PS || PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		return;
	}
	if (!(bWear ? PS->Inventory.TryEquipGear(ItemId) : PS->Inventory.TryUnequipGear(ItemId)))
	{
		ClientNotify(LOCTEXT("GearFull", "Make room in your pack first."));
	}
	PS->ForceNetUpdate();
}

void ALOPlayerController::ServerResearch_Implementation(FName UnlockId) { GetWorld()->GetAuthGameMode<ALOGameMode>()->Research(this, UnlockId); }
void ALOPlayerController::ServerBuyGear_Implementation(FGuid PurchaseId, FName UnlockId) { GetWorld()->GetAuthGameMode<ALOGameMode>()->BuyGear(this, PurchaseId, UnlockId); }

void ALOPlayerController::ServerReturnAsSettler_Implementation()
{
	GetWorld()->GetAuthGameMode<ALOGameMode>()->ReturnAsSettler(this);
}

void ALOPlayerController::ServerSell_Implementation(FGuid SaleId, const TArray<FGuid>& ItemIds)
{
	if (ItemIds.Num() <= 256)
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->Sell(this, SaleId, ItemIds);
	}
}

void ALOPlayerController::ServerClaimKit_Implementation() { GetWorld()->GetAuthGameMode<ALOGameMode>()->ClaimKit(this); }
void ALOPlayerController::ServerLockerMove_Implementation(FGuid ItemId, bool bStore) { GetWorld()->GetAuthGameMode<ALOGameMode>()->MoveLockerItem(this, ItemId, bStore); }
void ALOPlayerController::ServerTravelTo_Implementation(FName Destination) { GetWorld()->GetAuthGameMode<ALOGameMode>()->TravelTo(this, Destination); }

void ALOPlayerController::ServerSocial_Implementation(uint8 Action, const FString& Target, const FString& Extra) { GetWorld()->GetAuthGameMode<ALOGameMode>()->Social(this, Action, Target, Extra); }
void ALOPlayerController::ServerPlot_Implementation(uint8 Action, FName Arg, FGuid ItemId, const FString& Target)
{
	if (Action <= uint8(ELOPlotAction::PullCrate) && Target.Len() <= 64)
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->PlotAction(this, Action, Arg, ItemId, Target);
	}
}

void ALOPlayerController::ServerVehicle_Implementation(FName Kind, bool bBuy) { GetWorld()->GetAuthGameMode<ALOGameMode>()->RequestVehicle(this, Kind, bBuy); }

void ALOPlayerController::ServerTrunk_Implementation(ALOVehicle* Vehicle, FGuid ItemId, bool bStore)
{
	if (IsValid(Vehicle))
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->MoveTrunkItem(this, Vehicle, ItemId, bStore);
	}
}

void ALOPlayerController::ServerShop_Implementation(FGuid TradeId, FName ShopId, FName ItemId, FGuid SellItem) { LOShops::Trade(this, TradeId, ShopId, ItemId, SellItem); }

void ALOPlayerController::ServerLoot_Implementation(AActor* Source, FGuid InstanceId, bool bStore)
{
	if (IsValid(Source))
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->MoveLootItem(this, Source, InstanceId, bStore);
	}
}

void ALOPlayerController::ServerLootAll_Implementation(AActor* Source)
{
	if (IsValid(Source))
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->LootAll(this, Source);
	}
}

void ALOPlayerController::ServerDropItem_Implementation(FGuid InstanceId) { GetWorld()->GetAuthGameMode<ALOGameMode>()->DropCarried(this, InstanceId); }

void ALOPlayerController::ClientOpenLoot_Implementation(AActor* Source)
{
	LootSource = Source;
	SetPage(ELOMenuPage::Loot);
}

void ALOPlayerController::ServerCollectDeliveries_Implementation() { GetWorld()->GetAuthGameMode<ALOGameMode>()->CollectDeliveries(this); }
void ALOPlayerController::ServerFence_Implementation(FGuid SaleId) { GetWorld()->GetAuthGameMode<ALOGameMode>()->Fence(this, SaleId); }
void ALOPlayerController::ServerSmuggle_Implementation(FGuid SaleId) { GetWorld()->GetAuthGameMode<ALOGameMode>()->Smuggle(this, SaleId); }
void ALOPlayerController::ServerUseItem_Implementation(FGuid ItemId) { GetWorld()->GetAuthGameMode<ALOGameMode>()->UseItem(this, ItemId); }
void ALOPlayerController::ServerGoOnDuty_Implementation(uint8 Rank) { GetWorld()->GetAuthGameMode<ALOGameMode>()->GoOnDuty(this, Rank); }
void ALOPlayerController::ServerBuyTicket_Implementation(uint8 Rank) { GetWorld()->GetAuthGameMode<ALOGameMode>()->BuyTicket(this, Rank); }
void ALOPlayerController::ServerMoney_Implementation(uint8 Action, int64 Amount) { GetWorld()->GetAuthGameMode<ALOGameMode>()->Money(this, Action, Amount); }
void ALOPlayerController::ServerStash_Implementation(uint8 Action, int64 Amount) { GetWorld()->GetAuthGameMode<ALOGameMode>()->CashStash(this, Action, Amount); }
void ALOPlayerController::ServerWardrobe_Implementation(int32 Style) { GetWorld()->GetAuthGameMode<ALOGameMode>()->Wardrobe(this, Style); }
void ALOPlayerController::ServerClaimBoard_Implementation(int32 Step) { GetWorld()->GetAuthGameMode<ALOGameMode>()->ClaimBoard(this, Step); }
void ALOPlayerController::ServerWearMask_Implementation(FName Cosmetic)
{
	if (ALOPlayerState* PS = GetPlayerState<ALOPlayerState>(); PS && PS->HasSession())
	{
		FString Error;
		// Masks swap; charms, patches, tattoos and liveries toggle, one of each kind.
		const bool bExtra = !LOBoard::ExtraKind(Cosmetic).IsEmpty();
		const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData&) { return bExtra ? LOBoard::ToggleExtra(P, Cosmetic, Error) : LOBoard::WearMask(P, Cosmetic, Error); }, Error);
		UE_LOG(LogLastOut, Log, TEXT("MASK %s wears %s ok=%d %s"), *PS->GetPlayerName(), *Cosmetic.ToString(), bOk, *Error);
	}
}
void ALOPlayerController::ServerBlackjack_Implementation(uint8 Action, int64 Stake) { GetWorld()->GetAuthGameMode<ALOGameMode>()->Blackjack(this, Action, Stake); }
void ALOPlayerController::ServerBarter_Implementation(int32 Deal) { GetWorld()->GetAuthGameMode<ALOGameMode>()->Barter(this, Deal); }
void ALOPlayerController::ServerRoulette_Implementation(uint8 Bet, int32 Pick, int64 Stake) { GetWorld()->GetAuthGameMode<ALOGameMode>()->Roulette(this, Bet, Pick, Stake); }

static bool AreTestHooksOn()
{
#if UE_BUILD_SHIPPING
	return false;
#else
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("LOTestHooks"));
	return bOn;
#endif
}

void ALOPlayerController::ServerTestTeleport_Implementation(FVector Location)
{
	if (AreTestHooksOn() && GetPawn())
	{
		// Something standing on the spot (a passer-by, a planter) makes TeleportTo refuse: try a ring round it.
		for (int32 Try = 0; Try < 9; ++Try)
		{
			const FVector Spot = Try == 0 ? Location : Location + FRotator(0, Try * 45.0, 0).Vector() * 90.0;
			if (GetPawn()->TeleportTo(Spot, GetPawn()->GetActorRotation()))
			{
				return;
			}
		}
		UE_LOG(LogLastOut, Warning, TEXT("TEST teleport to %s refused (blocked)"), *Location.ToCompactString());
	}
}

void ALOPlayerController::ServerTestHurt_Implementation()
{
	if (ALOCharacter* MyCharacter = GetPawn<ALOCharacter>(); MyCharacter && AreTestHooksOn())
	{
		MyCharacter->Heal(-40.f);
	}
}

void ALOPlayerController::ServerTestFailSaves_Implementation(bool bFail)
{
	if (AreTestHooksOn())
	{
		if (IConsoleVariable* FailSaves = IConsoleManager::Get().FindConsoleVariable(TEXT("LO.FailSaves")))
		{
			FailSaves->Set(bFail ? 1 : 0, ECVF_SetByCode);
		}
	}
}

void ALOPlayerController::ServerTestGive_Implementation(FName ItemId, int32 Quantity, int32 Money)
{
	if (ALOPlayerState* PS = GetPlayerState<ALOPlayerState>(); PS && AreTestHooksOn())
	{
		FString Error;
		PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv)
		{
			P.Currency = FMath::Max<int64>(0, P.Currency + Money);
			return ItemId.IsNone() || Inv.TryAdd(FLOItemInstance::Make(ItemId, Quantity, false));
		}, Error);
	}
}

// TEST-ONLY: play-test console commands. The server half (ServerTestGive) checks -LOTestHooks again.
void ALOPlayerController::Give(FName ItemId, int32 Quantity)
{
	if (!AreTestHooksOn())
	{
		ClientMessage(TEXT("Give needs -LOTestHooks on the command line."));
	}
	else if (!ULOGameSettings::FindItem(ItemId))
	{
		ClientMessage(FString::Printf(TEXT("No item '%s'. Type ListItems to see the ids."), *ItemId.ToString()));
	}
	else
	{
		ServerTestGive(ItemId, FMath::Max(1, Quantity), 0);
		ClientMessage(FString::Printf(TEXT("Gave %d x %s (if the bag has room)."), FMath::Max(1, Quantity), *ItemId.ToString()));
	}
}

void ALOPlayerController::GiveMoney(const FString& AmountText)
{
	if (!AreTestHooksOn())
	{
		ClientMessage(TEXT("GiveMoney needs -LOTestHooks on the command line."));
		return;
	}
	FString Digits;
	for (const TCHAR C : AmountText)
	{
		if (FChar::IsDigit(C) || (C == TEXT('-') && Digits.IsEmpty()))
		{
			Digits.AppendChar(C);
		}
	}
	const int32 Amount = Digits.IsEmpty() || Digits == TEXT("-") ? 100000 : FCString::Atoi(*Digits);
	ServerTestGive(NAME_None, 0, Amount);
	ClientMessage(FString::Printf(TEXT("Gave $%d."), Amount));
}

void ALOPlayerController::TP()
{
	if (!AreTestHooksOn())
	{
		ClientMessage(TEXT("TP needs -LOTestHooks on the command line."));
		return;
	}
	for (TActorIterator<ADebugCameraController> It(GetWorld()); It; ++It)
	{
		if (It->OriginalControllerRef == this)
		{
			FVector Eye;
			FRotator Look;
			It->GetPlayerViewPoint(Eye, Look);
			FHitResult Hit;
			FCollisionQueryParams Params(TEXT("LOTestTP"), false, GetPawn());
			const bool bGround = GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye - FVector(0, 0, 200000), ECC_Visibility, Params);
			ServerTestTeleport((bGround ? Hit.ImpactPoint : Eye) + FVector(0, 0, 120));
			ClientMessage(TEXT("Moved to where the debug camera was."));
			return;
		}
	}
	ClientMessage(TEXT("No debug camera yet: ToggleDebugCamera, fly somewhere, ToggleDebugCamera again, then TP."));
}

void ALOPlayerController::ListItems(const FString& Filter)
{
	const UDataTable* Table = ULOGameSettings::Get().ItemTable.LoadSynchronous();
	if (!Table)
	{
		ClientMessage(TEXT("No item table."));
		return;
	}
	TArray<FString> Ids;
	for (const FName& Id : Table->GetRowNames())
	{
		if (Filter.IsEmpty() || Id.ToString().Contains(Filter))
		{
			Ids.Add(Id.ToString());
		}
	}
	Ids.Sort();
	for (int32 i = 0; i < Ids.Num(); i += 8)
	{
		ClientMessage(FString::Join(TArrayView<const FString>(Ids).Mid(i, FMath::Min(8, Ids.Num() - i)), TEXT("  ")));
	}
	ClientMessage(FString::Printf(TEXT("%d items."), Ids.Num()));
}

void ALOPlayerController::ServerTestVehicle_Implementation(FName Kind, FVector Location, float Yaw)
{
	if (AreTestHooksOn())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ALOVehicle* Car = GetWorld()->SpawnActor<ALOVehicle>(Location, FRotator(0, Yaw, 0), Params))
		{
			Car->Setup(Kind, GetPlayerState<ALOPlayerState>());
		}
	}
}

void ALOPlayerController::ServerTestCash_Implementation(int64 Amount, const FString& Seller)
{
	if (AreTestHooksOn())
	{
		if (ALOCharacter* Me = GetPawn<ALOCharacter>())
		{
			if (ALOCashPile* Pile = ALOCashPile::Drop(Me, Amount))
			{
				Pile->SellerName = Seller;
			}
		}
	}
}

void ALOPlayerController::ServerTestFeat_Implementation(FName Feat, int32 By)
{
	if (AreTestHooksOn())
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->AddFeat(GetPlayerState<ALOPlayerState>(), Feat, By);
	}
}

void ALOPlayerController::ServerTestKill_Implementation()
{
	if (ALOCharacter* MyCharacter = GetPawn<ALOCharacter>(); MyCharacter && AreTestHooksOn())
	{
		MyCharacter->Kill();
	}
}

#undef LOCTEXT_NAMESPACE
