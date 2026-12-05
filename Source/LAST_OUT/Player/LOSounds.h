// LAST OUT - which sound plays for guns, steps and hits. Paths point at sound packs in Content; swap them here.
#pragma once

#include "CoreMinimal.h"

class AActor;
class UObject;
struct FHitResult;

namespace LOSound
{
	/** Sound family of a gun, picked from its mesh name. */
	enum class EGun : uint8 { Pistol, Smg, Shotgun, Rifle, Marksman };

	struct FGun
	{
		EGun Kind = EGun::Pistol;
		bool bQuiet = false;
	};

	LAST_OUT_API FGun GunFor(FName MeshName);

	/** Shot, its tail and anything mechanical after it (pump, bolt). Client only. */
	LAST_OUT_API void Shot(AActor* Shooter, const FGun& Gun, const FVector& At);
	/** Magazine out, in and charge, spread over the reload. */
	LAST_OUT_API void Reload(AActor* Shooter, const FGun& Gun, const FVector& At, float Seconds);
	LAST_OUT_API void DryFire(AActor* Shooter, const FVector& At);
	LAST_OUT_API void Equip(AActor* Owner, const FGun& Gun, const FVector& At);

	/** A footstep or landing, picked by the ground under the feet. Speed in cm/s. */
	LAST_OUT_API void Step(AActor* Walker, const FVector& Feet, float Speed, bool bLanding);

	/** Bullet arriving where a shot ended. Looks at what is there. */
	LAST_OUT_API void Impact(AActor* Shooter, const FVector& From, const FVector& To);

	/** Shooter's own confirmation that a shot hit someone. */
	LAST_OUT_API void HitConfirm(const UObject* Context, bool bKill);
}
