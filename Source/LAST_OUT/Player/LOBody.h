// LAST OUT - people. One skeletal body used by players, Rook, residents and the menu preview.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "LOBody.generated.h"

class UAnimSequence;
class UMaterialInstanceDynamic;
class UPhysicsAsset;
class UStaticMesh;
class UStaticMeshComponent;

/** What the body is doing. The owner fills this in every frame. */
struct FLOPose
{
	/** Relative to the way the body faces. */
	FVector Velocity = FVector::ZeroVector;
	float AimPitch = 0.f;
	/** 0 empty hands, 1 pistol, 2 rifle. */
	uint8 Stance = 0;
	bool bFalling = false;
	bool bDead = false;
	bool bSeated = false;
	bool bDriving = false;
	bool bHandsUp = false;
	bool bReach = false;
	bool bMasking = false;
	/** On the knees, hands cuffed behind the back. */
	bool bCuffed = false;
	bool bCrouched = false;
	bool bSwimming = false;
	/** ELOGesture. 0 = none. */
	uint8 Gesture = 0;
};

/** Hand signs anyone can make. Kept in this order: it is sent over the network. */
enum class ELOGesture : uint8 { None, ThumbsUp, ThumbsDown, Wave, Point, Stop, Count };

/** Chosen face details and clothing colours, packed in one number so they travel in the join URL and one replicated field.
 *  Each part is 4 bits; 0 means "pick from the seed" so old profiles keep their look. */
struct FLOStyle
{
	int32 Face = 0, Hair = 0, HairColor = 0, Eyes = 0, Beard = 0, Top = 0, Bottom = 0;

	static constexpr int32 Faces = 3, Hairs = 7, HairColors = 6, EyeColors = 4, Beards = 4, Tops = 12, Bottoms = 8;
	/** Picks used when nothing was chosen (teal top, charcoal trousers), and the intake whites with orange shorts. */
	static constexpr int32 DefaultTop = 9, DefaultBottom = 6, IntakeTop = 10, IntakeBottom = 7;
	LAST_OUT_API static FLOStyle Unpack(int32 Packed);
	LAST_OUT_API int32 Pack() const;
	LAST_OUT_API static FLinearColor HairColorOf(int32 Index);
	LAST_OUT_API static FLinearColor EyeColorOf(int32 Index);
	LAST_OUT_API static FLinearColor TopColorOf(int32 Index);
	LAST_OUT_API static FLinearColor BottomColorOf(int32 Index);
	/** 1-based hair choice to a mesh name. None for bald. */
	LAST_OUT_API static FName HairMesh(int32 Index);
};

/** Blends the assigned clips and adds the poses that have no clip (hands up, seated, reaching, putting on a mask). */
UCLASS(Transient)
class LAST_OUT_API ULOAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;

	FLOPose Pose;
	/** Goes from 1 to 0 after every shot. */
	float Recoil = 0.f;

	/** Order: per stance Idle, Forward, Back, Left, Right; then Walk, Fall, Death. */
	UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Clips;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};

struct FLOOutfit
{
	bool bFemale = false;
	FLinearColor Skin = FLinearColor(0.35f, 0.2f, 0.12f);
	FLinearColor Shirt = FLinearColor(0.2f, 0.14f, 0.08f);
	FLinearColor Trousers = FLinearColor(0.05f, 0.05f, 0.06f);
	FLinearColor Trim = FLinearColor(0.5f, 0.05f, 0.02f);
	/** Any number. Changes face, hair and eyes. */
	int32 Look = 0;
	/** 1-4, printed on the back. */
	int32 Mark = 0;
	/** FLOStyle::Pack(). Parts left at 0 come from Look. */
	int32 Style = 0;
	/** Names of meshes in /Game/LastOut/Meshes. None leaves the spot empty. */
	FName Headwear, Face, Torso, Pack, Weapon;
	/** Operation Board rewards: left chest patch, right chest charm, nape tattoo. */
	FName Patch, Charm, Tattoo;
};

UCLASS(ClassGroup = LastOut, meta = (BlueprintSpawnableComponent))
class LAST_OUT_API ULOBodyComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	ULOBodyComponent();

	/** Safe to call often. Does nothing on a dedicated server. */
	void Dress(const FLOOutfit& Outfit);
	void SetPose(const FLOPose& Pose);
	void Kick();
	/** World position shots seem to leave from. */
	FVector GetMuzzle() const;
	/** Name of the gun mesh in the hand, or None. */
	FName GetWeaponName() const;
	/** The gun in the hand (has a "Sight" socket for aiming down the sights), or null. */
	UStaticMeshComponent* GetWeaponComponent() const { return Worn.IsValidIndex(4) ? Worn[4].Get() : nullptr; }
	/** Owner looking down the sights: hides the whole body from the owner's own camera; only the gun stays. */
	void SetFirstPerson(bool bOn);
	/** Owner down the sights: the gun leaves the hand and rides View, barrel along the view, its sight point (gun mesh
	 *  space) Ahead cm straight in front of the eye. Null View puts it back in the hand. Safe to call every frame. */
	void HoldGunToView(USceneComponent* View, const FVector& SightLocal, float Ahead);
	/** Handcuffs between the wrists while the pose is cuffed. Call after SetPose. */
	void UpdateCuffs(bool bOn);

	/** Replace these to swap the base characters. They must use a mannequin-compatible skeleton. */
	UPROPERTY(EditAnywhere, Category = "Last Out") TSoftObjectPtr<USkeletalMesh> MaleMesh;
	UPROPERTY(EditAnywhere, Category = "Last Out") TSoftObjectPtr<USkeletalMesh> FemaleMesh;
	UPROPERTY(EditAnywhere, Category = "Last Out") TSoftObjectPtr<UMaterialInterface> MaleMaterial;
	UPROPERTY(EditAnywhere, Category = "Last Out") TSoftObjectPtr<UMaterialInterface> FemaleMaterial;

	/** Realistic male body (QuantumCharacter pack): the lower body leads and plays the animation, the parts below follow it.
	 *  Leave RealMale empty to use the simple MaleMesh. Tintable copies of its materials come from Tools/lo_quantum.py. */
	UPROPERTY(EditAnywhere, Category = "Last Out") TSoftObjectPtr<USkeletalMesh> RealMale;
	UPROPERTY(EditAnywhere, Category = "Last Out") TArray<TSoftObjectPtr<USkeletalMesh>> RealMaleParts;
	UPROPERTY(EditAnywhere, Category = "Last Out") TSoftObjectPtr<UPhysicsAsset> RealMalePhysics;
	/** Realistic female body (owner's CC4 model, rebound to the mannequin by Tools/lo_female.py): one mesh with its own
	 *  shirt, trousers and boots. Leave empty to use the simple FemaleMesh. */
	UPROPERTY(EditAnywhere, Category = "Last Out") TSoftObjectPtr<USkeletalMesh> RealFemale;
	UPROPERTY(EditAnywhere, Category = "Last Out") TSoftObjectPtr<UPhysicsAsset> RealFemalePhysics;

	/** True while the realistic body is worn. */
	bool IsRealistic() const { return bRealistic; }

private:
	void Wear(int32 Slot, FName MeshName, FName Bone, const FLOOutfit& Outfit);

	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Worn;
	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
	bool bRealistic = false;
	bool bFirstPerson = false;
	/** The body's own OwnerNoSee from before first person, put back after. */
	bool bSavedNoSee = false;
	bool BaseNoSee() const { return bFirstPerson ? bSavedNoSee : bOwnerNoSee; }
	/** Where the gun sits in the hand (set by Wear), and the view it rides while down the sights. */
	FName GunParent;
	FTransform GunGrip;
	TWeakObjectPtr<USceneComponent> GunView;
	/** Worn slots on the head and neck: hair or headwear, face, simple head, neck tattoo. */
	static bool IsHeadSlot(int32 Slot) { return Slot == 0 || Slot == 1 || Slot == 5 || Slot == 9; }
	/** Realistic male part that is the head. */
	static constexpr int32 HeadPart = 2;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Cuffs;
};