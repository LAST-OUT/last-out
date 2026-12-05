#include "Player/LOSounds.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace LOSound
{
	// ------------------------------------------------------------ Loading

	static USoundBase* Load(const FString& Path)
	{
		// Kept loaded for the session: they are small and played often.
		static TMap<FString, USoundBase*> Cache;
		if (USoundBase** Found = Cache.Find(Path))
		{
			return *Found;
		}
		USoundBase* Sound = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("%s.%s"), *Path, *FPaths::GetBaseFilename(Path)), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Sound)
		{
			Sound->AddToRoot();
		}
		Cache.Add(Path, Sound);
		return Sound;
	}

	/** Spherical falloff with air absorption, so distant sounds lose their top end. */
	static USoundAttenuation* Falloff(float Inner, float Distance, bool bMuffle)
	{
		USoundAttenuation* Made = NewObject<USoundAttenuation>(GetTransientPackage());
		FSoundAttenuationSettings& S = Made->Attenuation;
		S.bAttenuate = true;
		S.bSpatialize = true;
		S.AttenuationShape = EAttenuationShape::Sphere;
		S.AttenuationShapeExtents = FVector(Inner, 0, 0);
		S.FalloffDistance = Distance;
		S.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;
		S.bAttenuateWithLPF = bMuffle;
		S.LPFRadiusMin = Inner;
		S.LPFRadiusMax = Inner + Distance;
		S.LPFFrequencyAtMax = 2500.f;
		Made->AddToRoot();
		return Made;
	}

	enum class EFall : uint8 { Gun, Quiet, Tail, Mech, Step, Impact };

	static USoundAttenuation* FallOf(EFall Kind)
	{
		static USoundAttenuation* const Made[] = {
			Falloff(700.f, 11000.f, true), Falloff(250.f, 2800.f, true), Falloff(2500.f, 30000.f, true),
			Falloff(150.f, 1400.f, false), Falloff(150.f, 1700.f, false), Falloff(200.f, 2600.f, true) };
		return Made[uint8(Kind)];
	}

	static void Play(const UObject* Context, const FString& Path, const FVector& At, EFall Kind, float Volume = 1.f, float Pitch = 1.f)
	{
		if (!Context || !Context->GetWorld() || Context->GetWorld()->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		if (USoundBase* Sound = Load(Path))
		{
			UGameplayStatics::PlaySoundAtLocation(Context, Sound, At, FRotator::ZeroRotator, Volume, Pitch * FMath::FRandRange(0.97f, 1.03f), 0.f, FallOf(Kind));
		}
	}

	static void Later(AActor* Owner, float Delay, const FString& Path, EFall Kind, float Volume = 1.f, float Pitch = 1.f)
	{
		if (!Owner)
		{
			return;
		}
		if (Delay <= 0.f)
		{
			Play(Owner, Path, Owner->GetActorLocation(), Kind, Volume, Pitch);
			return;
		}
		FTimerHandle Handle;
		Owner->GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(Owner, [Owner, Path, Kind, Volume, Pitch]()
		{
			Play(Owner, Path, Owner->GetActorLocation(), Kind, Volume, Pitch);
		}), Delay, false);
	}

	/** One of several numbered takes: %d in the path becomes 1..Count. */
	static FString Pick(const TCHAR* Format, int32 Count)
	{
		return FString(Format).Replace(TEXT("%d"), *FString::FromInt(FMath::RandRange(1, Count)));
	}

	// ------------------------------------------------------------ Guns

	static const TCHAR* Sfx = TEXT("/Game/FreeWeaponSFX/Cue/");
	static const TCHAR* Pistols = TEXT("/Game/MW_Pistol_SK/CUE/");

	FGun GunFor(FName MeshName)
	{
		const FString Name = MeshName.ToString();
		FGun Gun;
		Gun.Kind = Name.Contains(TEXT("Dockhammer")) ? EGun::Shotgun
			: Name.Contains(TEXT("Ridgeline")) ? EGun::Marksman
			: Name.Contains(TEXT("Wasp")) ? EGun::Smg
			: Name.Contains(TEXT("Corvid")) || Name.Contains(TEXT("Breakwater")) || Name.Contains(TEXT("Rifle")) ? EGun::Rifle
			: EGun::Pistol;
		// Mk3 of the pistol, SMG and rifle carry a suppressor.
		Gun.bQuiet = Name.EndsWith(TEXT("3")) && (Name.Contains(TEXT("Latch")) || Name.Contains(TEXT("Wasp")) || Name.Contains(TEXT("Corvid")));
		return Gun;
	}

	void Shot(AActor* Shooter, const FGun& Gun, const FVector& At)
	{
		FString Fire, Tail;
		float Pitch = 1.f, Volume = 1.f;
		switch (Gun.Kind)
		{
		case EGun::Pistol:
			Fire = FString(Pistols) + TEXT("Fire/SQ_03_Pistol_Type3_Fire_Cue");
			Tail = Pick(*(FString(Pistols) + TEXT("Tail_Outside/SW_Pistol_Tail_Outdoor_Normal_%d_Cue")), 4);
			break;
		case EGun::Smg:
			Fire = Pick(*(FString(Sfx) + TEXT("Handgun/Gunshots/sfx_wpn_hgn_gunshot_0%d_Cue")), 3);
			Tail = Pick(*(FString(Sfx) + TEXT("Handgun/Gunshots/sfx_wpn_hgn_tail_0%d_Cue")), 2);
			Pitch = 1.12f;
			Volume = 0.85f;
			break;
		case EGun::Shotgun:
			Fire = Pick(*(FString(Sfx) + TEXT("Shotgun/Gunshots/sfx_wpn_sgn_gunshot_0%d_Cue")), 3);
			Tail = Pick(*(FString(Sfx) + TEXT("Shotgun/Gunshots/sfx_wpn_sgn_tail_0%d_Cue")), 2);
			Later(Shooter, 0.34f, FString(Sfx) + TEXT("Shotgun/Reload/sfx_wpn_sgn_reload_02_pumpBack_Cue"), EFall::Mech, 0.8f);
			Later(Shooter, 0.52f, FString(Sfx) + TEXT("Shotgun/Reload/sfx_wpn_sgn_reload_05_pumpForward_Cue"), EFall::Mech, 0.8f);
			break;
		case EGun::Rifle:
			Fire = Pick(*(FString(Sfx) + TEXT("AssaultRifle/Gunshots/sfx_wpn_ar_gunshot_0%d_Cue")), 3);
			Tail = Pick(*(FString(Sfx) + TEXT("AssaultRifle/Gunshots/sfx_wpn_ar_tail_0%d_Cue")), 2);
			break;
		case EGun::Marksman:
			Fire = TEXT("/Game/NW_MuzzleFX/Sound/Sfx/SC_Shot_001");
			Tail = Pick(*(FString(Sfx) + TEXT("AssaultRifle/Gunshots/sfx_wpn_ar_tail_0%d_Cue")), 2);
			// A deeper rifle report under it gives the big calibre its weight.
			Play(Shooter, FString(Sfx) + TEXT("AssaultRifle/Gunshots/sfx_wpn_ar_gunshot_03_Cue"), At, Gun.bQuiet ? EFall::Quiet : EFall::Gun, 0.55f, 0.78f);
			Later(Shooter, 0.55f, FString(Sfx) + TEXT("AssaultRifle/Reload/sfx_wpn_ar_reload_04_charge_Cue"), EFall::Mech, 0.7f, 0.9f);
			break;
		}
		if (Gun.bQuiet)
		{
			Play(Shooter, Fire, At, EFall::Quiet, Volume * 0.3f, Pitch * 1.35f);
			return;
		}
		Play(Shooter, Fire, At, EFall::Gun, Volume, Pitch);
		Play(Shooter, Tail, At, EFall::Tail, 0.8f, Pitch);
	}

	void Reload(AActor* Shooter, const FGun& Gun, const FVector& At, float Seconds)
	{
		const float T = FMath::Max(0.6f, Seconds);
		switch (Gun.Kind)
		{
		case EGun::Pistol:
		{
			const FString R = FString(Pistols) + TEXT("Reload/Type_01/SQ_Pistol_Reload_Type_1_");
			Later(Shooter, 0.f, R + TEXT("Eject_Mag_Cue"), EFall::Mech);
			Later(Shooter, T * 0.5f, R + TEXT("Insert_Mag_Cue"), EFall::Mech);
			Later(Shooter, T * 0.82f, R + TEXT("Slide_1_Cue"), EFall::Mech);
			break;
		}
		case EGun::Shotgun:
		{
			const FString R = FString(Sfx) + TEXT("Shotgun/Reload/sfx_wpn_sgn_reload_0");
			const int32 Shells = FMath::Clamp(FMath::FloorToInt32((T - 0.6f) / 0.45f), 1, 6);
			for (int32 Index = 0; Index < Shells; ++Index)
			{
				Later(Shooter, 0.1f + Index * 0.45f, R + TEXT("3_shellDraw_Cue"), EFall::Mech, 0.8f);
				Later(Shooter, 0.3f + Index * 0.45f, R + TEXT("4_chambering_Cue"), EFall::Mech);
			}
			Later(Shooter, T - 0.35f, R + TEXT("2_pumpBack_Cue"), EFall::Mech);
			Later(Shooter, T - 0.18f, R + TEXT("5_pumpForward_Cue"), EFall::Mech);
			break;
		}
		default:
		{
			const FString R = FString(Sfx) + TEXT("AssaultRifle/Reload/sfx_wpn_ar_reload_0");
			Later(Shooter, 0.f, R + TEXT("1_magOut_Cue"), EFall::Mech);
			Later(Shooter, T * 0.3f, R + TEXT("2_magDraw_Cue"), EFall::Mech, 0.8f);
			Later(Shooter, T * 0.55f, R + TEXT("3_magIn_Cue"), EFall::Mech);
			Later(Shooter, T * 0.82f, R + TEXT("4_charge_Cue"), EFall::Mech, Gun.Kind == EGun::Smg ? 0.8f : 1.f, Gun.Kind == EGun::Smg ? 1.1f : 1.f);
			break;
		}
		}
	}

	void DryFire(AActor* Shooter, const FVector& At)
	{
		Play(Shooter, FString(Sfx) + TEXT("Handgun/Reload/sfx_wpn_hgn_reload_01_slideLock_Cue"), At, EFall::Mech, 0.55f, 1.5f);
	}

	void Equip(AActor* Owner, const FGun& Gun, const FVector& At)
	{
		const TCHAR* Kind = Gun.Kind == EGun::Pistol ? TEXT("Handgun/Foley/sfx_wpn_hgn") : Gun.Kind == EGun::Shotgun ? TEXT("Shotgun/Foley/sfx_wpn_sgn") : TEXT("AssaultRifle/Foley/sfx_wpn_ar");
		Play(Owner, Pick(*(FString(Sfx) + Kind + TEXT("_foley_equip_0%d_Cue")), 2), At, EFall::Mech, 0.7f);
	}

	// ------------------------------------------------------------ Ground

	enum class EGround : uint8 { Concrete, Dirt, Gravel, Grass, Metal, Wood, Sand, Glass };

	static EGround GroundOf(const FHitResult& Hit)
	{
		const UPrimitiveComponent* Part = Hit.GetComponent();
		if (!Part)
		{
			return EGround::Concrete;
		}
		if (Part->GetClass()->GetName().Contains(TEXT("Landscape")))
		{
			return EGround::Dirt;
		}
		int32 Section = 0;
		const UMaterialInterface* Material = Hit.FaceIndex >= 0 ? Part->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section) : nullptr;
		Material = Material ? Material : Part->GetMaterial(0);
		FString Name = Material ? Material->GetName() + TEXT(" ") + (Material->GetMaterial() ? Material->GetMaterial()->GetName() : FString()) : FString();
		Name += TEXT(" ") + Part->GetName() + TEXT(" ") + (Hit.GetActor() ? Hit.GetActor()->GetClass()->GetName() : FString());
		Name.ToLowerInline();
		struct FWord { const TCHAR* Word; EGround Ground; };
		static const FWord Words[] = {
			{ TEXT("gravel"), EGround::Gravel }, { TEXT("grass"), EGround::Grass }, { TEXT("leaves"), EGround::Grass }, { TEXT("dirt"), EGround::Dirt },
			{ TEXT("mud"), EGround::Dirt }, { TEXT("soil"), EGround::Dirt }, { TEXT("ground"), EGround::Dirt }, { TEXT("sand"), EGround::Sand },
			{ TEXT("wood"), EGround::Wood }, { TEXT("plank"), EGround::Wood }, { TEXT("pallet"), EGround::Wood }, { TEXT("crate"), EGround::Wood },
			{ TEXT("metal"), EGround::Metal }, { TEXT("steel"), EGround::Metal }, { TEXT("grate"), EGround::Metal }, { TEXT("container"), EGround::Metal },
			{ TEXT("vehicle"), EGround::Metal }, { TEXT("rust"), EGround::Metal }, { TEXT("glass"), EGround::Glass } };
		for (const FWord& Word : Words)
		{
			if (Name.Contains(Word.Word))
			{
				return Word.Ground;
			}
		}
		return EGround::Concrete;
	}

	static bool TraceGround(const AActor* Walker, const FVector& Feet, FHitResult& Hit)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(LOStep), true, Walker);
		Params.bReturnFaceIndex = true;
		return Walker->GetWorld()->LineTraceSingleByChannel(Hit, Feet + FVector(0, 0, 30), Feet - FVector(0, 0, 90), ECC_Visibility, Params);
	}

	void Step(AActor* Walker, const FVector& Feet, float Speed, bool bLanding)
	{
		if (!Walker || !Walker->GetWorld())
		{
			return;
		}
		FHitResult Hit;
		const EGround Ground = TraceGround(Walker, Feet, Hit) ? GroundOf(Hit) : EGround::Concrete;
		struct FSet { const TCHAR* Folder; const TCHAR* Prefix; int32 Walk, Jog, Run, Land; };
		static const FSet Sets[] = {
			{ TEXT("Concrete"), TEXT("Footstep_Concrete_Boots_"), 1, 8, 8, 4 },
			{ TEXT("Dirt"), TEXT("Footstep_Dirt_Boots_"), 1, 1, 1, 1 },
			{ TEXT("Gravel"), TEXT("Footstep_Gravel_Boots_"), 1, 1, 8, 1 },
			{ TEXT("Leaves"), TEXT("Footstep_FootstepLeaves_Boots_"), 1, 1, 1, 1 },
			{ TEXT("Metal"), TEXT("Footstep_Metal_Boots_"), 1, 1, 1, 1 },
			{ TEXT("Wood"), TEXT("Footstep_Wood_Boots_"), 1, 1, 1, 1 },
			{ TEXT("Sand"), TEXT("Footstep_Sand_Boots_"), 1, 1, 1, 1 },
			{ TEXT("Glass"), TEXT("Footstep_Glass_"), 1, 1, 1, 1 } };
		const FSet& Set = Sets[uint8(Ground)];
		const TCHAR* Kind = bLanding ? TEXT("Land") : Speed > 560.f ? TEXT("Run") : Speed > 300.f ? TEXT("Jog") : TEXT("Walk");
		const int32 Count = bLanding ? Set.Land : Speed > 560.f ? Set.Run : Speed > 300.f ? Set.Jog : Set.Walk;
		const float Volume = bLanding ? 0.8f : Speed > 560.f ? 0.7f : Speed > 300.f ? 0.55f : 0.4f;
		Play(Walker, FString::Printf(TEXT("/Game/Essential_Foosteps_SK/CUE/%s/%s%s_%d_Cue"), Set.Folder, Set.Prefix, Kind, Count), Feet, EFall::Step, Volume, FMath::FRandRange(0.92f, 1.08f));
	}

	// ------------------------------------------------------------ Hits

	void Impact(AActor* Shooter, const FVector& From, const FVector& To)
	{
		if (!Shooter || !Shooter->GetWorld())
		{
			return;
		}
		const FVector Dir = (To - From).GetSafeNormal();
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(LOImpact), true, Shooter);
		Params.bReturnFaceIndex = true;
		if (!Shooter->GetWorld()->LineTraceSingleByChannel(Hit, To - Dir * 40.0, To + Dir * 40.0, ECC_Visibility, Params))
		{
			return;
		}
		const TCHAR* Free = TEXT("/Game/Free_Sounds_Pack/cue/");
		if (Cast<APawn>(Hit.GetActor()))
		{
			Play(Shooter, FString(Free) + TEXT("Punch_2-1_Cue"), Hit.ImpactPoint, EFall::Impact, 0.45f, 1.35f);
			return;
		}
		switch (GroundOf(Hit))
		{
		case EGround::Metal: Play(Shooter, FString(Free) + TEXT("Shield_Metal_Impact_1-3_Cue"), Hit.ImpactPoint, EFall::Impact, 0.35f, 1.4f); break;
		case EGround::Wood: Play(Shooter, FString(Free) + TEXT("Shield_Wood_Impact_2-1_Cue"), Hit.ImpactPoint, EFall::Impact, 0.4f, 1.3f); break;
		default: Play(Shooter, FString(Free) + TEXT("Rock_Impact_11_Cue"), Hit.ImpactPoint, EFall::Impact, 0.35f, 1.5f); break;
		}
	}

	void HitConfirm(const UObject* Context, bool bKill)
	{
		if (USoundBase* Sound = Load(bKill ? TEXT("/Game/Free_Sounds_Pack/cue/Hit_Generic_2-1_Cue") : TEXT("/Game/Free_Sounds_Pack/cue/Hit_Generic_5-1_Cue")))
		{
			UGameplayStatics::PlaySound2D(Context, Sound, bKill ? 0.55f : 0.35f, bKill ? 0.85f : 1.6f);
		}
	}
}
