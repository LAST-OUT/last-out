#include "Player/LOBody.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

static constexpr int32 PerStance = 5;
static constexpr int32 WalkClip = 15;
static constexpr int32 FallClip = 16;
static constexpr int32 DeathClip = 17;
static constexpr int32 ClipCount = 18;

// ---------------------------------------------------------------- Blending

struct FLOAnimProxy : public FAnimInstanceProxy
{
	explicit FLOAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
		ULOAnimInstance* Mine = CastChecked<ULOAnimInstance>(Instance);
		In = Mine->Pose;
		Mine->Recoil = FMath::Max(0.f, Mine->Recoil - DeltaSeconds * 7.f);
		Recoil = Mine->Recoil;
		for (int32 Index = 0; Index < ClipCount; ++Index)
		{
			Clips[Index] = Mine->Clips.IsValidIndex(Index) ? Mine->Clips[Index].Get() : nullptr;
		}
		// Soft tissue: the chest's motion (world, as last drawn) pushes a damped spring; Evaluate offsets the breast bones.
		const USkeletalMeshComponent* Mesh = Instance->GetSkelMeshComponent();
		if (Mesh && DeltaSeconds > 0.f && Mesh->GetBoneIndex(TEXT("breast_l")) != INDEX_NONE)
		{
			const FVector Chest = Mesh->GetBoneLocation(TEXT("spine_05"));
			const FQuat ToMesh = Mesh->GetComponentQuat().Inverse();
			if (bChestKnown)
			{
				const FVector Velocity = (Chest - LastChest) / DeltaSeconds;
				const FVector Accel = ToMesh.RotateVector((Velocity - LastChestVelocity) / DeltaSeconds).GetClampedToMaxSize(6000.f);
				LastChestVelocity = Velocity;
				// Stiff enough to settle in about half a second, loose enough to follow every step.
				const float Stiff = 260.f, Damp = 9.f;
				const int32 Steps = FMath::Clamp(FMath::CeilToInt(DeltaSeconds / 0.008f), 1, 8);
				const float Dt = DeltaSeconds / Steps;
				for (int32 Step = 0; Step < Steps; ++Step)
				{
					Jiggle.Velocity += (-Stiff * Jiggle.Offset - Damp * Jiggle.Velocity - Accel * 0.9f) * Dt;
					Jiggle.Offset += Jiggle.Velocity * Dt;
				}
				Jiggle.Offset = Jiggle.Offset.GetClampedToMaxSize(2.2f);
			}
			LastChest = Chest;
			bChestKnown = true;
		}
	}

	struct FSpring { FVector Offset = FVector::ZeroVector, Velocity = FVector::ZeroVector; };
	FSpring Jiggle;
	FVector LastChest = FVector::ZeroVector, LastChestVelocity = FVector::ZeroVector;
	bool bChestKnown = false;

	virtual void Update(float DeltaSeconds) override
	{
		FAnimInstanceProxy::Update(DeltaSeconds);
		float Target[ClipCount] = {};
		const float Speed = In.Velocity.Size2D();
		if (In.bDead)
		{
			Target[DeathClip] = 1.f;
		}
		else if (In.bFalling && !In.bSeated)
		{
			Target[FallClip] = 1.f;
		}
		else if (In.bSwimming)
		{
			// The swim pose is built on the empty-handed idle; the stroke comes from Swim below.
			Target[0] = 1.f;
		}
		else
		{
			const int32 Base = FMath::Min<int32>(In.Stance, 2) * PerStance;
			const float Move = In.bSeated ? 0.f : FMath::Clamp((Speed - 5.f) / 90.f, 0.f, 1.f);
			Target[Base] = 1.f - Move;
			if (Move > 0.f)
			{
				const FVector Dir = In.Velocity.GetSafeNormal2D();
				const float Sum = FMath::Abs(Dir.X) + FMath::Abs(Dir.Y);
				// Residents stroll. Anything faster jogs.
				const float Stroll = In.Stance == 0 ? 1.f - FMath::Clamp((Speed - 190.f) / 120.f, 0.f, 1.f) : 0.f;
				const float Ahead = FMath::Max(0.f, float(Dir.X)) / Sum * Move;
				Target[WalkClip] = Ahead * Stroll;
				Target[Base + 1] = Ahead * (1.f - Stroll);
				Target[Base + 2] = FMath::Max(0.f, float(-Dir.X)) / Sum * Move;
				Target[Base + 3] = FMath::Max(0.f, float(-Dir.Y)) / Sum * Move;
				Target[Base + 4] = FMath::Max(0.f, float(Dir.Y)) / Sum * Move;
			}
		}
		const float Blend = bFirst ? 1.f : 1.f - FMath::Exp(-DeltaSeconds * 11.f);
		bFirst = false;
		float Rate = 0.f, RateWeight = 0.f;
		for (int32 Index = 0; Index < ClipCount; ++Index)
		{
			Weight[Index] += (Target[Index] - Weight[Index]) * Blend;
			if (IsMove(Index) && Clips[Index] && Weight[Index] > 0.01f)
			{
				// Feet should match the ground: one cycle covers the distance the clip was made for.
				const float Covers = Index == WalkClip ? 165.f : 400.f;
				Rate += Weight[Index] * FMath::Clamp(Speed / Covers, 0.5f, 1.7f) / FMath::Max(0.1f, Clips[Index]->GetPlayLength());
				RateWeight += Weight[Index];
			}
		}
		Stride = FMath::Frac(Stride + (RateWeight > 0.f ? Rate / RateWeight : 1.f) * DeltaSeconds);
		Idle += DeltaSeconds;
		Dying = In.bDead ? Dying + DeltaSeconds : 0.f;

		auto Ease = [DeltaSeconds](float& Value, bool bOn, float Pace) { Value += ((bOn ? 1.f : 0.f) - Value) * (1.f - FMath::Exp(-DeltaSeconds * Pace)); };
		Ease(Seated, In.bSeated && !In.bDead, 14.f);
		Ease(Driving, In.bDriving && !In.bDead, 14.f);
		Ease(HandsUp, In.bHandsUp && !In.bDead, 7.f);
		Ease(Reach, In.bReach && !In.bDead, 8.f);
		Ease(Masking, In.bMasking && !In.bDead, 8.f);
		Ease(Cuffed, In.bCuffed && !In.bDead, 6.f);
		Ease(Crouching, In.bCrouched && !In.bDead && !In.bSeated && !In.bCuffed && !In.bFalling && !In.bSwimming, 10.f);
		Ease(Swimming, In.bSwimming && !In.bDead, 6.f);
		SwimMove += (FMath::Clamp((In.Velocity.Size() - 30.f) / 150.f, 0.f, 1.f) - SwimMove) * (1.f - FMath::Exp(-DeltaSeconds * 4.f));
		SwimClock += DeltaSeconds * FMath::Lerp(0.6f, 0.9f + In.Velocity.Size() / 600.f, SwimMove);
		CrouchMove = FMath::Clamp((Speed - 5.f) / 90.f, 0.f, 1.f);
		const bool bSign = In.Gesture != 0 && !In.bDead && !In.bCuffed && !In.bHandsUp && !In.bReach && !In.bDriving;
		if (bSign && In.Gesture != Sign)
		{
			Sign = In.Gesture;
			SignClock = 0.f;
		}
		SignClock += DeltaSeconds;
		Ease(Signing, bSign, 10.f);
		Ease(Aiming, In.Stance > 0 && !In.bDead && !In.bSeated && !In.bHandsUp && !In.bCuffed && !bSign && !In.bSwimming, 8.f);
		Pitch = FMath::FInterpTo(Pitch, In.AimPitch, DeltaSeconds, 14.f);
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		TArray<int32, TInlineAllocator<ClipCount>> Used;
		TArray<float, TInlineAllocator<ClipCount>> Weights;
		float Total = 0.f;
		for (int32 Index = 0; Index < ClipCount; ++Index)
		{
			if (Clips[Index] && Weight[Index] > 0.01f)
			{
				Used.Add(Index);
				Weights.Add(Weight[Index]);
				Total += Weight[Index];
			}
		}
		if (Used.IsEmpty())
		{
			Output.ResetToRefPose();
			return true;
		}
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		TArray<FCompactPose, TInlineAllocator<8>> Poses;
		TArray<FBlendedCurve, TInlineAllocator<8>> Curves;
		TArray<UE::Anim::FStackAttributeContainer, TInlineAllocator<8>> Attributes;
		Poses.SetNum(Used.Num());
		Curves.SetNum(Used.Num());
		Attributes.SetNum(Used.Num());
		for (int32 Index = 0; Index < Used.Num(); ++Index)
		{
			Weights[Index] /= Total;
			Poses[Index].SetBoneContainer(&Bones);
			Curves[Index].InitFrom(Output.Curve);
			const UAnimSequence* Clip = Clips[Used[Index]];
			const float Length = Clip->GetPlayLength();
			const float Time = Used[Index] == DeathClip ? FMath::Min(Dying, Length - 0.01f) : IsMove(Used[Index]) ? Stride * Length : FMath::Fmod(Idle, Length);
			FAnimationPoseData Data(Poses[Index], Curves[Index], Attributes[Index]);
			Clip->GetAnimationPose(Data, FAnimExtractContext(double(Time), false));
		}
		FAnimationPoseData Result(Output);
		FAnimationRuntime::BlendPosesTogether(Poses, Curves, Attributes, Weights, Result);

		FCompactPose& Pose = Output.Pose;
		// The capsule moves the body, never the clip.
		Pose[FCompactPoseBoneIndex(0)] = Pose.GetRefPose(FCompactPoseBoneIndex(0));

		// Mesh space: +Y is ahead, +X is the body's left, +Z is up.
		if (Aiming > 0.01f)
		{
			Turn(Pose, TEXT("spine_02"), FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Pitch * 0.45f + Recoil * 3.f) * Aiming));
			Turn(Pose, TEXT("spine_04"), FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Pitch * 0.45f) * Aiming));
		}
		if (Crouching > 0.01f)
		{
			Crouch(Pose, Crouching, Stride, CrouchMove);
		}
		if (Swimming > 0.01f)
		{
			Swim(Pose, Swimming, SwimClock, SwimMove);
		}
		if (Seated > 0.01f)
		{
			for (const float Side : { 1.f, -1.f })
			{
				const bool bLeft = Side > 0.f;
				Point(Pose, bLeft ? TEXT("thigh_l") : TEXT("thigh_r"), bLeft ? TEXT("calf_l") : TEXT("calf_r"), FVector(0.22f * Side, 0.95f, 0.08f), Seated);
				Point(Pose, bLeft ? TEXT("calf_l") : TEXT("calf_r"), bLeft ? TEXT("foot_l") : TEXT("foot_r"), FVector(0.05f * Side, 0.45f, -0.9f), Seated);
				Arm(Pose, bLeft, FVector(0.28f * Side, 0.45f, -0.85f), FVector(-0.1f * Side, 0.9f, 0.05f), Seated * (1.f - Driving));
				Arm(Pose, bLeft, FVector(0.22f * Side, 0.75f, -0.6f), FVector(-0.15f * Side, 0.95f, 0.22f), Seated * Driving);
			}
		}
		if (HandsUp > 0.01f)
		{
			Arm(Pose, true, FVector(0.85f, 0.1f, 0.3f), FVector(0.12f, 0.1f, 1.f), HandsUp);
			Arm(Pose, false, FVector(-0.85f, 0.1f, 0.3f), FVector(-0.12f, 0.1f, 1.f), HandsUp);
		}
		if (Reach > 0.01f)
		{
			const float Work = FMath::Sin(Idle * 7.f) * 0.12f;
			Arm(Pose, true, FVector(0.25f, 0.65f, -0.7f), FVector(-0.2f, 1.f, 0.1f + Work), Reach);
			Arm(Pose, false, FVector(-0.25f, 0.65f, -0.7f), FVector(0.2f, 1.f, 0.1f - Work), Reach);
		}
		if (Masking > 0.01f)
		{
			Arm(Pose, true, FVector(0.6f, 0.6f, -0.1f), FVector(-0.55f, 0.15f, 0.8f), Masking);
			Arm(Pose, false, FVector(-0.6f, 0.6f, -0.1f), FVector(0.55f, 0.15f, 0.8f), Masking);
			Turn(Pose, TEXT("neck_01"), FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-14.f) * Masking));
		}
		if (Cuffed > 0.01f)
		{
			Kneel(Pose, Cuffed);
		}
		if (Signing > 0.01f && Sign != 0)
		{
			Gesture(Pose, ELOGesture(Sign), In.Stance > 0, Signing, SignClock);
		}
		if (!Jiggle.Offset.IsNearlyZero(0.01f) && !In.bDead)
		{
			// Mesh space offset; the two sides lag a touch differently so they do not move as one block.
			Shift(Pose, TEXT("breast_l"), Jiggle.Offset * FVector(1.f, 0.9f, 1.f));
			Shift(Pose, TEXT("breast_r"), Jiggle.Offset * FVector(1.f, 1.1f, 0.95f));
		}
		Pose.NormalizeRotations();
		return true;
	}

	// ------------------------------------------------ Crouching

	/** Knees bent, hips low and back. The movement component keeps the feet on the floor; the legs swing a little
	 *  with the stride when moving. */
	static void Crouch(FCompactPose& Pose, float Alpha, float Stride, float Move)
	{
		Shift(Pose, TEXT("pelvis"), FVector(0, -14.f, -27.f) * Alpha);
		for (const float Side : { 1.f, -1.f })
		{
			const bool bLeft = Side > 0.f;
			const TCHAR* S = bLeft ? TEXT("_l") : TEXT("_r");
			const float Swing = FMath::Sin((Stride + (bLeft ? 0.f : 0.5f)) * UE_TWO_PI) * 0.3f * Move;
			Point(Pose, *(FString(TEXT("thigh")) + S), *(FString(TEXT("calf")) + S), FVector(0.14f * Side, 0.9f + Swing, -0.35f), Alpha);
			Point(Pose, *(FString(TEXT("calf")) + S), *(FString(TEXT("foot")) + S), FVector(0.03f * Side, -0.2f - Swing * 0.5f, -0.98f), Alpha);
		}
	}

	// ------------------------------------------------ Swimming

	/** Treading water upright when still; lying forward in a front crawl with a flutter kick when moving.
	 *  Stroke directions are worked out for an upright body and then leant with it. */
	static void Swim(FCompactPose& Pose, float Alpha, float Clock, float Move)
	{
		const float Tilt = FMath::Lerp(12.f, 70.f, Move);
		const FQuat Lean(FVector::XAxisVector, FMath::DegreesToRadians(-Tilt) * Alpha);
		// Lying flat the back rides at the waterline instead of the head going under.
		Shift(Pose, TEXT("pelvis"), FVector(0, 0, 26.f * Move) * Alpha);
		Turn(Pose, TEXT("pelvis"), Lean);
		// Eyes forward, not down at the sea floor.
		Turn(Pose, TEXT("neck_01"), FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Tilt * 0.55f) * Alpha));
		auto Mix = [Move, &Lean](const FVector& Still, const FVector& Moving) { return Lean.RotateVector(FMath::Lerp(Still.GetSafeNormal(), Moving.GetSafeNormal(), Move).GetSafeNormal()); };
		for (const float Side : { 1.f, -1.f })
		{
			const bool bLeft = Side > 0.f;
			const TCHAR* S = bLeft ? TEXT("_l") : TEXT("_r");
			const float Phase = (Clock + (bLeft ? 0.f : 0.5f)) * UE_TWO_PI;
			// Still: hands scull out to the sides. Moving: each arm turns a full circle, reach over the head, pull
			// under the body, out by the hip and back over the water.
			const FVector TreadUpper(0.85f * Side, 0.3f + 0.15f * FMath::Sin(Phase), -0.35f);
			const FVector TreadLower(0.45f * Side, 0.85f, -0.1f + 0.12f * FMath::Sin(Phase));
			const FVector CrawlUpper(0.18f * Side, FMath::Sin(Phase), FMath::Cos(Phase));
			const FVector CrawlLower(0.12f * Side, FMath::Sin(Phase + 0.35f), FMath::Cos(Phase + 0.35f));
			Arm(Pose, bLeft, Mix(TreadUpper, CrawlUpper), Mix(TreadLower, CrawlLower), Alpha);
			// Legs: a slow bicycle kick treading, a quick flutter swimming.
			const float Kick = FMath::Sin(Phase * (Move > 0.5f ? 3.f : 1.f));
			Point(Pose, *(FString(TEXT("thigh")) + S), *(FString(TEXT("calf")) + S), Mix(FVector(0.12f * Side, 0.25f * Kick, -1.f), FVector(0.08f * Side, 0.18f * Kick, -1.f)), Alpha);
			Point(Pose, *(FString(TEXT("calf")) + S), *(FString(TEXT("foot")) + S), Mix(FVector(0.05f * Side, -0.15f + 0.2f * Kick, -1.f), FVector(0.05f * Side, -0.1f - 0.15f * Kick, -1.f)), Alpha);
		}
	}

	// ------------------------------------------------ Kneeling, cuffed

	static FVector At(const FCompactPose& Pose, const FString& Name)
	{
		const FCompactPoseBoneIndex Bone = Find(Pose, *Name);
		return Bone.IsValid() ? InMesh(Pose, Bone).GetLocation() : FVector::ZeroVector;
	}

	/** Moves a bone by a mesh space offset. */
	static void Shift(FCompactPose& Pose, const TCHAR* Name, const FVector& By)
	{
		const FCompactPoseBoneIndex Bone = Find(Pose, Name);
		if (Bone.IsValid())
		{
			const FQuat Parent = InMesh(Pose, Pose.GetParentBoneIndex(Bone)).GetRotation();
			Pose[Bone].AddToTranslation(Parent.Inverse().RotateVector(By));
		}
	}

	/** On both knees, back straight, hands together behind the back, head down. */
	static void Kneel(FCompactPose& Pose, float Alpha)
	{
		Shift(Pose, TEXT("pelvis"), FVector(0, -6.f, -46.f) * Alpha);
		for (const float Side : { 1.f, -1.f })
		{
			const bool bLeft = Side > 0.f;
			const TCHAR* S = bLeft ? TEXT("_l") : TEXT("_r");
			Point(Pose, *(FString(TEXT("thigh")) + S), *(FString(TEXT("calf")) + S), FVector(0.1f * Side, 0.22f, -1.f), Alpha);
			Point(Pose, *(FString(TEXT("calf")) + S), *(FString(TEXT("foot")) + S), FVector(0.03f * Side, -1.f, -0.1f), Alpha);
			Point(Pose, *(FString(TEXT("foot")) + S), *(FString(TEXT("ball")) + S), FVector(0.f, -0.55f, -0.85f), Alpha);
			Arm(Pose, bLeft, FVector(0.28f * Side, -0.32f, -0.9f), FVector(-0.78f * Side, -0.42f, 0.22f), Alpha);
			Fingers(Pose, bLeft, { 15.f, 35.f, 40.f, 45.f, 50.f }, Alpha);
		}
		Turn(Pose, TEXT("spine_03"), FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-6.f) * Alpha));
		Turn(Pose, TEXT("neck_01"), FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-22.f) * Alpha));
	}

	// ------------------------------------------------ Hands

	/** Bends each finger toward the palm. Order: thumb, index, middle, ring, pinky. Degrees per joint. */
	static void Fingers(FCompactPose& Pose, bool bLeft, const TArray<float>& Curl, float Alpha)
	{
		const TCHAR* S = bLeft ? TEXT("_l") : TEXT("_r");
		const FVector Hand = At(Pose, FString(TEXT("hand")) + S);
		const FVector Ahead = (At(Pose, FString(TEXT("middle_01")) + S) - Hand).GetSafeNormal();
		const FVector Across = (At(Pose, FString(TEXT("pinky_01")) + S) - At(Pose, FString(TEXT("index_01")) + S)).GetSafeNormal();
		// The palm side follows from which side the index is on, mirrored for the left hand.
		const FVector Palm = FVector::CrossProduct(Ahead, Across).GetSafeNormal() * (bLeft ? 1.f : -1.f);
		if (Palm.IsNearlyZero())
		{
			return;
		}
		static const TCHAR* const Names[] = { TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
		for (int32 Finger = 0; Finger < 5 && Finger < Curl.Num(); ++Finger)
		{
			// Thumb joints bend less; its first joint barely moves.
			const float Shares[] = { Finger == 0 ? 0.25f : 1.f, Finger == 0 ? 0.8f : 1.1f, Finger == 0 ? 0.9f : 0.75f };
			for (int32 Joint = 1; Joint <= 3; ++Joint)
			{
				const FString Bone = FString::Printf(TEXT("%s_%02d%s"), Names[Finger], Joint, S);
				const FString Next = Joint < 3 ? FString::Printf(TEXT("%s_%02d%s"), Names[Finger], Joint + 1, S) : FString();
				const FVector Dir = Joint < 3 ? (At(Pose, Next) - At(Pose, Bone)).GetSafeNormal() : (At(Pose, Bone) - At(Pose, FString::Printf(TEXT("%s_02%s"), Names[Finger], S))).GetSafeNormal();
				const FVector Axis = FVector::CrossProduct(Dir, Palm).GetSafeNormal();
				if (!Axis.IsNearlyZero())
				{
					Turn(Pose, *Bone, FQuat(Axis, FMath::DegreesToRadians(Curl[Finger] * Shares[Joint - 1]) * Alpha));
				}
			}
		}
	}

	/** Turns the forearm about its own length so a direction on the hand points as close to Want as it can. */
	static void Roll(FCompactPose& Pose, bool bLeft, const FVector& Have, const FVector& Want, float Alpha)
	{
		const TCHAR* S = bLeft ? TEXT("_l") : TEXT("_r");
		const FVector Axis = (At(Pose, FString(TEXT("hand")) + S) - At(Pose, FString(TEXT("lowerarm")) + S)).GetSafeNormal();
		const FVector A = (Have - Axis * FVector::DotProduct(Have, Axis)).GetSafeNormal();
		const FVector B = (Want - Axis * FVector::DotProduct(Want, Axis)).GetSafeNormal();
		if (A.IsNearlyZero() || B.IsNearlyZero() || Axis.IsNearlyZero())
		{
			return;
		}
		const float Angle = FMath::Atan2(FVector::DotProduct(FVector::CrossProduct(A, B), Axis), FVector::DotProduct(A, B));
		Turn(Pose, *(FString(TEXT("lowerarm")) + S), FQuat(Axis, Angle * Alpha));
	}

	static FVector PalmOf(const FCompactPose& Pose, bool bLeft)
	{
		const TCHAR* S = bLeft ? TEXT("_l") : TEXT("_r");
		const FVector Ahead = (At(Pose, FString(TEXT("middle_01")) + S) - At(Pose, FString(TEXT("hand")) + S)).GetSafeNormal();
		const FVector Across = (At(Pose, FString(TEXT("pinky_01")) + S) - At(Pose, FString(TEXT("index_01")) + S)).GetSafeNormal();
		return FVector::CrossProduct(Ahead, Across).GetSafeNormal() * (bLeft ? 1.f : -1.f);
	}

	/** One-handed signs. The free hand is used: the left one while holding a gun. */
	static void Gesture(FCompactPose& Pose, ELOGesture Which, bool bLeft, float Alpha, float Clock)
	{
		const float Side = bLeft ? 1.f : -1.f;
		const TCHAR* S = bLeft ? TEXT("_l") : TEXT("_r");
		auto Thumb = [&]() { return (At(Pose, FString(TEXT("thumb_03")) + S) - At(Pose, FString(TEXT("thumb_01")) + S)).GetSafeNormal(); };
		switch (Which)
		{
		case ELOGesture::ThumbsUp:
		case ELOGesture::ThumbsDown:
		{
			// Forearm raised in front of the shoulder, fist out, thumb straight.
			Arm(Pose, bLeft, FVector(0.4f * Side, 0.6f, -0.7f), FVector(0.22f * Side, 0.8f, 0.6f), Alpha);
			Fingers(Pose, bLeft, { -25.f, 95.f, 100.f, 100.f, 100.f }, Alpha);
			Roll(Pose, bLeft, Thumb(), FVector(0, 0, Which == ELOGesture::ThumbsUp ? 1.f : -1.f), Alpha);
			break;
		}
		case ELOGesture::Wave:
		{
			const float Sway = FMath::Sin(Clock * 9.f) * 0.35f;
			Arm(Pose, bLeft, FVector(0.85f * Side, 0.15f, 0.45f), FVector((0.15f + Sway) * Side, 0.15f, 1.f), Alpha);
			Fingers(Pose, bLeft, { 0.f, 5.f, 5.f, 8.f, 10.f }, Alpha);
			Roll(Pose, bLeft, PalmOf(Pose, bLeft), FVector(0, 1.f, 0), Alpha);
			break;
		}
		case ELOGesture::Point:
		{
			Arm(Pose, bLeft, FVector(0.2f * Side, 1.f, 0.12f), FVector(0.05f * Side, 1.f, 0.1f), Alpha);
			Fingers(Pose, bLeft, { 45.f, 0.f, 100.f, 100.f, 100.f }, Alpha);
			Roll(Pose, bLeft, PalmOf(Pose, bLeft), FVector(0, 0, -1.f), Alpha);
			break;
		}
		case ELOGesture::Stop:
		{
			Arm(Pose, bLeft, FVector(0.25f * Side, 0.95f, -0.05f), FVector(0.05f * Side, 0.6f, 0.8f), Alpha);
			Point(Pose, *(FString(TEXT("hand")) + S), *(FString(TEXT("middle_01")) + S), FVector(0.f, 0.15f, 1.f), Alpha);
			Fingers(Pose, bLeft, { 0.f, 0.f, 0.f, 3.f, 5.f }, Alpha);
			Roll(Pose, bLeft, PalmOf(Pose, bLeft), FVector(0, 1.f, 0), Alpha);
			break;
		}
		default:
			break;
		}
	}

private:
	static bool IsMove(int32 Index) { return Index < WalkClip ? Index % PerStance != 0 : Index == WalkClip; }

	static FCompactPoseBoneIndex Find(const FCompactPose& Pose, const TCHAR* Name)
	{
		const FBoneContainer& Bones = Pose.GetBoneContainer();
		const int32 Index = Bones.GetPoseBoneIndexForBoneName(Name);
		return Index == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
	}

	static FTransform InMesh(const FCompactPose& Pose, FCompactPoseBoneIndex Bone)
	{
		FTransform Result = FTransform::Identity;
		for (; Bone.IsValid(); Bone = Pose.GetParentBoneIndex(Bone))
		{
			Result = Result * Pose[Bone];
		}
		return Result;
	}

	/** Rotates one bone, and everything below it, about a mesh space axis. */
	static void Turn(FCompactPose& Pose, const TCHAR* Name, const FQuat& By)
	{
		const FCompactPoseBoneIndex Bone = Find(Pose, Name);
		if (Bone.IsValid())
		{
			const FQuat Parent = InMesh(Pose, Pose.GetParentBoneIndex(Bone)).GetRotation();
			Pose[Bone].SetRotation((Parent.Inverse() * By * Parent * Pose[Bone].GetRotation()).GetNormalized());
		}
	}

	/** Turns a bone so its child lies in the given mesh space direction. */
	static void Point(FCompactPose& Pose, const TCHAR* Name, const TCHAR* Child, const FVector& Direction, float Alpha)
	{
		const FCompactPoseBoneIndex Bone = Find(Pose, Name);
		const FCompactPoseBoneIndex End = Find(Pose, Child);
		if (Bone.IsValid() && End.IsValid() && Alpha > 0.01f)
		{
			const FVector Now = InMesh(Pose, End).GetLocation() - InMesh(Pose, Bone).GetLocation();
			Turn(Pose, Name, FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenVectors(Now, Direction), FMath::Min(1.f, Alpha)));
		}
	}

	static void Arm(FCompactPose& Pose, bool bLeft, const FVector& Upper, const FVector& Lower, float Alpha)
	{
		Point(Pose, bLeft ? TEXT("upperarm_l") : TEXT("upperarm_r"), bLeft ? TEXT("lowerarm_l") : TEXT("lowerarm_r"), Upper, Alpha);
		Point(Pose, bLeft ? TEXT("lowerarm_l") : TEXT("lowerarm_r"), bLeft ? TEXT("hand_l") : TEXT("hand_r"), Lower, Alpha);
	}

	FLOPose In;
	const UAnimSequence* Clips[ClipCount] = {};
	float Weight[ClipCount] = {};
	float Stride = 0.f, Idle = 0.f, Dying = 0.f, Recoil = 0.f, Pitch = 0.f;
	float Crouching = 0.f, CrouchMove = 0.f;
	float Swimming = 0.f, SwimMove = 0.f, SwimClock = 0.f;
	float Seated = 0.f, Driving = 0.f, HandsUp = 0.f, Reach = 0.f, Masking = 0.f, Aiming = 0.f, Cuffed = 0.f, Signing = 0.f, SignClock = 0.f;
	uint8 Sign = 0;
	bool bFirst = true;
};

FAnimInstanceProxy* ULOAnimInstance::CreateAnimInstanceProxy() { return new FLOAnimProxy(this); }

void ULOAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	if (!Clips.IsEmpty())
	{
		return;
	}
	static const TCHAR* Paths[ClipCount] = {
		TEXT("Unarmed/MM_Idle"), TEXT("Unarmed/Jog/MF_Unarmed_Jog_Fwd"), TEXT("Unarmed/Jog/MF_Unarmed_Jog_Bwd"), TEXT("Unarmed/Jog/MF_Unarmed_Jog_Left"), TEXT("Unarmed/Jog/MF_Unarmed_Jog_Right"),
		TEXT("Pistol/MF_Pistol_Idle_ADS"), TEXT("Pistol/Jog/MF_Pistol_Jog_Fwd"), TEXT("Pistol/Jog/MF_Pistol_Jog_Bwd"), TEXT("Pistol/Jog/MF_Pistol_Jog_Left"), TEXT("Pistol/Jog/MF_Pistol_Jog_Right"),
		TEXT("Rifle/MF_Rifle_Idle_ADS"), TEXT("Rifle/Jog/MF_Rifle_Jog_Fwd"), TEXT("Rifle/Jog/MF_Rifle_Jog_Bwd"), TEXT("Rifle/Jog/MF_Rifle_Jog_Left"), TEXT("Rifle/Jog/MF_Rifle_Jog_Right"),
		TEXT("Unarmed/Walk/MF_Unarmed_Walk_Fwd"), TEXT("Unarmed/Jump/MM_Fall_Loop"), TEXT("Death/MM_Death_Front_01") };
	for (const TCHAR* Path : Paths)
	{
		const FString Name = FPaths::GetBaseFilename(Path);
		Clips.Add(LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/%s.%s"), Path, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet));
	}
}

// ---------------------------------------------------------------- Body

ULOBodyComponent::ULOBodyComponent()
{
	MaleMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/LastOut/Characters/SKM_LO_Male.SKM_LO_Male")));
	FemaleMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/LastOut/Characters/SKM_LO_Female.SKM_LO_Female")));
	MaleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LastOut/Materials/MI_LO_PersonMale.MI_LO_PersonMale")));
	FemaleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LastOut/Materials/MI_LO_PersonFemale.MI_LO_PersonFemale")));
	RealMale = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/QuantumCharacter/Mesh/Modules/SKM_Jeans.SKM_Jeans")));
	// 0-2 always worn; 3-5 are the pack's own armour, shown instead of the simple armour meshes.
	for (const TCHAR* Part : { TEXT("SKM_Arms"), TEXT("SKM_Shirt_RolledUp_Blue"), TEXT("SKM_Head"), TEXT("SKM_Bulletproof_Bege"), TEXT("SKM_Drops_1_Bege"), TEXT("SKM_Patch_Back") })
	{
		RealMaleParts.Add(TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/QuantumCharacter/Mesh/Modules/%s.%s"), Part, Part))));
	}
	RealMalePhysics = TSoftObjectPtr<UPhysicsAsset>(FSoftObjectPath(TEXT("/Game/QuantumCharacter/Mesh/PA_QuantumCharacter.PA_QuantumCharacter")));
	RealFemale = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/LastOut/Characters/Female/SKM_LO_FemaleReal.SKM_LO_FemaleReal")));
	RealFemalePhysics = TSoftObjectPtr<UPhysicsAsset>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin.PA_Mannequin")));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRelativeRotation(FRotator(0, -90.f, 0));
	VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
}

void ULOBodyComponent::Dress(const FLOOutfit& Outfit)
{
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// Realistic bodies when their assets are there (male: Quantum pack plus the tintable copies; female: the CC4 body);
	// the simple bodies otherwise.
	USkeletalMesh* Real = nullptr;
	if (Outfit.bFemale)
	{
		Real = RealFemale.IsNull() ? nullptr : RealFemale.LoadSynchronous();
	}
	else
	{
		Real = RealMale.IsNull() ? nullptr : RealMale.LoadSynchronous();
		if (Real && !LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/LastOut/Characters/Quantum/M_LOQ_Shirt.M_LOQ_Shirt"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			Real = nullptr;
		}
	}
	const bool bRealFemale = Real && Outfit.bFemale;
	// Bodies of different build share SK_Mannequin. Animations carry Quinn's bone lengths; left on "Animation", those
	// overwrite a body's own shoulders, elbows and spine and the limbs bend in the wrong places. So every bone keeps its
	// mesh's own length ("Skeleton"), except the root and the pelvis which carry the motion (once per skeleton).
	if (USkeleton* Skel = Real ? Real->GetSkeleton() : nullptr)
	{
		static TSet<TWeakObjectPtr<USkeleton>> Done;
		if (!Done.Contains(Skel))
		{
			Done.Add(Skel);
			const FReferenceSkeleton& Ref = Skel->GetReferenceSkeleton();
			Skel->SetBoneTranslationRetargetingMode(0, EBoneTranslationRetargetingMode::Skeleton, true);
			Skel->SetBoneTranslationRetargetingMode(0, EBoneTranslationRetargetingMode::Animation, false);
			if (const int32 Pelvis = Ref.FindBoneIndex(TEXT("pelvis")); Pelvis != INDEX_NONE)
			{
				Skel->SetBoneTranslationRetargetingMode(Pelvis, EBoneTranslationRetargetingMode::AnimationScaled, false);
			}
			for (int32 Bone = 0; Bone < Ref.GetNum(); ++Bone)
			{
				if (Ref.GetBoneName(Bone).ToString().StartsWith(TEXT("ik_")))
				{
					Skel->SetBoneTranslationRetargetingMode(Bone, EBoneTranslationRetargetingMode::Animation, false);
				}
			}
		}
	}
	if (USkeletalMesh* Wanted = Real ? Real : (Outfit.bFemale ? FemaleMesh : MaleMesh).LoadSynchronous(); Wanted && Wanted != GetSkeletalMeshAsset())
	{
		SetSkeletalMesh(Wanted);
		EmptyOverrideMaterials();
		bRealistic = Real != nullptr;
		SetPhysicsAsset(bRealFemale ? RealFemalePhysics.LoadSynchronous() : bRealistic ? RealMalePhysics.LoadSynchronous() : nullptr, true);
		// Refit everything worn to the new body.
		for (UStaticMeshComponent* Item : Worn)
		{
			if (Item)
			{
				Item->SetStaticMesh(nullptr);
			}
		}
	}
	// Body armour on the realistic body: the pack's vest; heavier armour adds leg pouches and a back patch.
	const FString TorsoName = Outfit.Torso.ToString();
	// (The pack's vest is cut for the male body; the female body wears the simple armour meshes.)
	const bool bVest = bRealistic && !bRealFemale && !Outfit.Torso.IsNone();
	const bool bHeavy = bVest && (TorsoName.Contains(TEXT("Heavy")) || (TorsoName.StartsWith(TEXT("SM_LO_Armor")) && FCString::Atoi(*TorsoName.RightChop(11)) >= 3));
	Parts.SetNum(RealMaleParts.Num());
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		const bool bOn = bRealistic && !bRealFemale && (Index < 3 || (Index == 3 && bVest) || (Index > 3 && bHeavy));
		if (!Parts[Index] && bOn)
		{
			USkeletalMeshComponent* Part = NewObject<USkeletalMeshComponent>(GetOwner());
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetupAttachment(this);
			Part->SetLeaderPoseComponent(this);
			Part->VisibilityBasedAnimTickOption = VisibilityBasedAnimTickOption;
			Part->RegisterComponent();
			Parts[Index] = Part;
		}
		if (Parts[Index])
		{
			USkeletalMesh* Model = bOn ? RealMaleParts[Index].LoadSynchronous() : nullptr;
			if (Parts[Index]->GetSkeletalMeshAsset() != Model)
			{
				Parts[Index]->SetSkeletalMesh(Model);
				Parts[Index]->EmptyOverrideMaterials();
			}
			Parts[Index]->SetOwnerNoSee(BaseNoSee() || bFirstPerson);
			Parts[Index]->SetVisibility(bOn && IsVisible());
		}
	}
	if (GetAnimClass() != ULOAnimInstance::StaticClass())
	{
		SetAnimInstanceClass(ULOAnimInstance::StaticClass());
	}
	// The same person always gets the same hair and eyes.
	const FLinearColor Hairs[] = { FLinearColor(0.012f, 0.009f, 0.008f), FLinearColor(0.035f, 0.018f, 0.01f), FLinearColor(0.085f, 0.04f, 0.018f), FLinearColor(0.15f, 0.1f, 0.055f), FLinearColor(0.085f, 0.028f, 0.013f) };
	const FLinearColor Eyes[] = { FLinearColor(0.05f, 0.022f, 0.01f), FLinearColor(0.04f, 0.1f, 0.16f), FLinearColor(0.05f, 0.09f, 0.04f) };
	const uint32 Seed = GetTypeHash(FIntVector(int32(Outfit.Skin.R * 1000), 7 + Outfit.Look, Outfit.bFemale));
	const FLOStyle Style = FLOStyle::Unpack(Outfit.Style);
	const FLinearColor Hair = Style.HairColor > 0 ? FLOStyle::HairColorOf(Style.HairColor) : Hairs[Outfit.Skin.R < 0.2f ? Seed % 2 : Seed % 5];
	const FLinearColor Eye = Style.Eyes > 0 ? FLOStyle::EyeColorOf(Style.Eyes) : Eyes[(Seed / 5) % 3];
	if (bRealistic && bRealFemale)
	{
		// One mesh: skin slots get the tone, hair the hair colour, and the fabric slots the outfit colours. The CC4 skin
		// texture is lighter than the Quantum scan, hence its own reference tone. The 2.6 was measured: side by side
		// at the same tone her face rendered 2.6 times brighter than the male head (the same in all three channels).
		const FLinearColor Ref = FLinearColor(0.62f, 0.42f, 0.33f) * 2.6f;
		const FLinearColor SkinTint(Outfit.Skin.R / Ref.R, Outfit.Skin.G / Ref.G, Outfit.Skin.B / Ref.B, 1.f);
		const TArray<FName> Slots = GetMaterialSlotNames();
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			const FString Slot = Slots[Index].ToString();
			FLinearColor Tint(-1.f, 0.f, 0.f);
			if (Slot.StartsWith(TEXT("Std_Skin")))
			{
				Tint = SkinTint;
			}
			else if (Slot.StartsWith(TEXT("Female_Angled")))
			{
				Tint = Hair * 1.6f; // eyebrows
			}
			else if (Slot == TEXT("Shirt"))
			{
				// Her top is a shell cut from the body; in a skin-like colour it reads as bare skin, so those become slate.
				// Warm tans and khakis are skin hues: they get much darker. Pale tops are kept to a mid tone.
				FLinearColor S = Outfit.Shirt;
				// Greys and whites are not skin hues and are kept.
				if (S.R >= S.G && S.G >= S.B && S.B > S.R * 0.3f && S.R - S.B > S.R * 0.12f)
				{
					static const FLinearColor Garments[] = { FLinearColor(0.025f, 0.045f, 0.12f), FLinearColor(0.055f, 0.065f, 0.025f),
						FLinearColor(0.12f, 0.018f, 0.02f), FLinearColor(0.035f, 0.035f, 0.04f) };
					S = Garments[GetTypeHash(FIntVector(int32(S.R * 997), int32(S.G * 991), int32(S.B * 983))) % 4];
				}
				// The gains bring the fabric scan's dark average back to the chosen colour: the intake white tank reads white
				// and the orange shorts orange, as in the owner's close-up (measured in the line-up shots).
				const float NearSkin = FMath::Abs(S.R - Outfit.Skin.R) + FMath::Abs(S.G - Outfit.Skin.G) + FMath::Abs(S.B - Outfit.Skin.B);
				Tint = NearSkin < 0.3f ? FLinearColor(0.05f, 0.07f, 0.09f) : S * 8.5f;
			}
			else if (Slot == TEXT("Pants"))
			{
				Tint = Outfit.Trousers * 4.5f;
			}
			else if (Slot == TEXT("Ga_Eye"))
			{
				Tint = FLinearColor::White;
			}
			if (Tint.R >= 0.f)
			{
				UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(GetMaterial(Index));
				Dynamic = Dynamic ? Dynamic : CreateDynamicMaterialInstance(Index);
				if (Dynamic)
				{
					Dynamic->SetVectorParameterValue(TEXT("Tint"), Tint);
				}
			}
		}
	}
	else if (bRealistic)
	{
		// Scanned skin keeps its detail and is shifted toward the chosen tone; clothes are greyscale times the chosen colour.
		const FLinearColor Ref(0.58f, 0.34f, 0.22f);
		const FLinearColor SkinTint(Outfit.Skin.R / Ref.R, Outfit.Skin.G / Ref.G, Outfit.Skin.B / Ref.B, 1.f);
		auto Paint = [](UMeshComponent* Mesh, FName Slot, const TCHAR* Name, float Recolor, const FLinearColor& Tint, float Contrast = 1.f)
		{
			const int32 Index = Mesh ? Mesh->GetMaterialIndex(Slot) : INDEX_NONE;
			UMaterialInterface* Parent = Index == INDEX_NONE ? nullptr : LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/LastOut/Characters/Quantum/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!Parent)
			{
				return;
			}
			UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Index));
			if (!Dynamic || Dynamic->Parent != Parent)
			{
				Dynamic = Mesh->CreateDynamicMaterialInstance(Index, Parent);
			}
			Dynamic->SetScalarParameterValue(TEXT("Recolor"), Recolor);
			Dynamic->SetVectorParameterValue(TEXT("Tint"), Tint);
			Dynamic->SetScalarParameterValue(TEXT("Contrast"), Contrast);
		};
		// Clothes: most of the scan's own colour variation is replaced, a little is kept, and contrast is raised so the
		// fabric still shows folds and wear. The gains bring the average back to the chosen colour.
		Paint(this, TEXT("M_Jeans"), TEXT("M_LOQ_Jeans"), 0.85f, Outfit.Trousers * 6.5f, 1.3f);
		Paint(Parts.IsValidIndex(0) ? Parts[0].Get() : nullptr, TEXT("M_Arms"), TEXT("M_LOQ_Arms"), 0.f, SkinTint);
		Paint(Parts.IsValidIndex(1) ? Parts[1].Get() : nullptr, TEXT("M_Shirt_RolledUp"), TEXT("M_LOQ_Shirt"), 0.85f, Outfit.Shirt * 12.f, 1.3f);
		Paint(Parts.IsValidIndex(2) ? Parts[2].Get() : nullptr, TEXT("M_Head"), TEXT("M_LOQ_Head"), 0.f, SkinTint);
	}
	else if (UMaterialInterface* Cloth = (Outfit.bFemale ? FemaleMaterial : MaleMaterial).LoadSynchronous())
	{
		for (int32 Index = 0; Index < GetNumMaterials(); ++Index)
		{
			UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(GetMaterial(Index));
			Dynamic = Dynamic ? Dynamic : CreateDynamicMaterialInstance(Index, Cloth);
			Dynamic->SetVectorParameterValue(TEXT("Skin"), Outfit.Skin);
			Dynamic->SetVectorParameterValue(TEXT("Shirt"), Outfit.Shirt);
			Dynamic->SetVectorParameterValue(TEXT("Trousers"), Outfit.Trousers);
			Dynamic->SetVectorParameterValue(TEXT("Trim"), Outfit.Trim);
			Dynamic->SetScalarParameterValue(TEXT("Mark"), float(Outfit.Mark));
		}
	}
	const bool bHair = Outfit.Headwear.IsNone();
	static const TCHAR* const MaleHair[] = { TEXT("SM_LO_HairShort"), TEXT("SM_LO_HairCurlsM"), TEXT("SM_LO_HairShort"), TEXT("") };
	// The owner's close-up: a short side-swept pixie is her usual look.
	static const TCHAR* const FemaleHair[] = { TEXT("SM_LO_HairPixie"), TEXT("SM_LO_HairBob"), TEXT("SM_LO_HairPixie"), TEXT("SM_LO_HairTail") };
	const uint32 Pick = (Seed / 15) % 4;
	const FName HairMesh = Style.Hair > 0 ? FLOStyle::HairMesh(Style.Hair) : FName(Outfit.bFemale ? FemaleHair[Pick] : MaleHair[Pick]);
	// The realistic male head has its own hair; the simple hair pieces would sit on it like a helmet. The realistic
	// female head is bald (brows only), so she wears the hair pieces.
	Wear(0, bHair ? (bRealistic && !bRealFemale ? FName() : HairMesh) : Outfit.Headwear, TEXT("head"), Outfit);
	const int32 FaceIndex = Style.Face > 0 ? FMath::Clamp(Style.Face, 1, FLOStyle::Faces) : 1 + int32((Seed / 60) % 3);
	// The realistic body brings its own head, and its shirt has a collar.
	Wear(5, bRealistic ? FName() : FName(*FString::Printf(TEXT("SM_LO_Head%s%d"), Outfit.bFemale ? TEXT("F") : TEXT("M"), FaceIndex)), TEXT("head"), Outfit);
	const float Stubble = Outfit.bFemale ? 0.f : Style.Beard > 0 ? float(Style.Beard - 1) * 0.33f : 0.3f + float((Seed / 180) % 3) * 0.3f;
	if (Worn[5] && Worn[5]->GetStaticMesh())
	{
		for (int32 Index = 0; Index < Worn[5]->GetNumMaterials(); ++Index)
		{
			UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Worn[5]->GetMaterial(Index));
			Dynamic = Dynamic ? Dynamic : Worn[5]->CreateDynamicMaterialInstance(Index);
			Dynamic->SetVectorParameterValue(TEXT("Skin"), Outfit.Skin);
			Dynamic->SetVectorParameterValue(TEXT("Hair"), Hair);
			Dynamic->SetVectorParameterValue(TEXT("Eyes"), Eye);
			Dynamic->SetScalarParameterValue(TEXT("Female"), Outfit.bFemale ? 1.f : 0.f);
			Dynamic->SetScalarParameterValue(TEXT("Stubble"), Stubble);
		}
	}
	if (bHair && Worn[0] && Worn[0]->GetStaticMesh())
	{
		UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Worn[0]->GetMaterial(0));
		Dynamic = Dynamic ? Dynamic : Worn[0]->CreateDynamicMaterialInstance(0);
		Dynamic->SetVectorParameterValue(TEXT("Color"), Hair);
		// The surface's second tone defaulted to near-black: on fair hair it showed as dark flecks.
		Dynamic->SetVectorParameterValue(TEXT("Second"), Hair * 0.7f);
	}
	Wear(6, bRealistic ? FName() : Outfit.bFemale ? FName(TEXT("SM_LO_CollarF")) : FName(TEXT("SM_LO_CollarM")), TEXT("spine_05"), Outfit);
	if (Worn[6] && Worn[6]->GetStaticMesh())
	{
		UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Worn[6]->GetMaterial(0));
		Dynamic = Dynamic ? Dynamic : Worn[6]->CreateDynamicMaterialInstance(0);
		Dynamic->SetVectorParameterValue(TEXT("Color"), Outfit.Shirt * 0.85f);
		Dynamic->SetVectorParameterValue(TEXT("Second"), Outfit.Shirt * 0.6f);
	}
	Wear(1, Outfit.Face, TEXT("head"), Outfit);
	Wear(2, bVest ? FName() : Outfit.Torso, TEXT("spine_03"), Outfit);
	Wear(3, Outfit.Pack, TEXT("spine_03"), Outfit);
	Wear(4, Outfit.Weapon, TEXT("HandGrip_R"), Outfit);
	Wear(7, Outfit.Patch, TEXT("spine_03"), Outfit);
	Wear(8, Outfit.Charm, TEXT("spine_03"), Outfit);
	Wear(9, Outfit.Tattoo, TEXT("neck_01"), Outfit);
}

void ULOBodyComponent::Wear(int32 Slot, FName MeshName, FName Bone, const FLOOutfit& Outfit)
{
	if (Worn.Num() <= Slot)
	{
		Worn.SetNum(Slot + 1);
	}
	UStaticMesh* Model = nullptr;
	if (!MeshName.IsNone())
	{
		const FString Name = MeshName.ToString();
		Model = LoadObject<UStaticMesh>(nullptr, *(Name.StartsWith(TEXT("/")) ? Name : FString::Printf(TEXT("/Game/LastOut/Meshes/%s.%s"), *Name, *Name)), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (!Model)
	{
		if (Worn[Slot])
		{
			Worn[Slot]->SetStaticMesh(nullptr);
		}
		return;
	}
	if (!Worn[Slot])
	{
		UStaticMeshComponent* Item = NewObject<UStaticMeshComponent>(GetOwner());
		Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Item->SetupAttachment(this, Bone);
		Item->RegisterComponent();
		Worn[Slot] = Item;
	}
	UStaticMeshComponent* Item = Worn[Slot];
	Item->SetOwnerNoSee(BaseNoSee() || (bFirstPerson && Slot != 4));
	Item->SetVisibility(IsVisible());
	if (Slot == 4)
	{
		// The grip socket lives on the mannequin skeleton. A body without it holds the gun at the same spot on its hand bone.
		FName Parent = Bone;
		FTransform Grip = FTransform::Identity;
		if (!DoesSocketExist(Bone))
		{
			static TWeakObjectPtr<USkeleton> Manny;
			if (!Manny.IsValid())
			{
				Manny = LoadObject<USkeleton>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			}
			if (const USkeletalMeshSocket* Socket = Manny.IsValid() ? Manny->FindSocket(Bone) : nullptr)
			{
				Parent = Socket->BoneName;
				Grip = FTransform(Socket->RelativeRotation, Socket->RelativeLocation, Socket->RelativeScale);
			}
		}
		GunParent = Parent;
		GunGrip = Grip;
		// Down the sights the gun rides the camera (HoldGunToView); it comes back to this grip after.
		if (!GunView.IsValid())
		{
			if (Item->GetAttachParent() != this || Item->GetAttachSocketName() != Parent)
			{
				Item->AttachToComponent(this, FAttachmentTransformRules::KeepRelativeTransform, Parent);
			}
			Item->SetRelativeTransform(Grip);
		}
	}
	if (Item->GetStaticMesh() == Model)
	{
		return;
	}
	Item->SetStaticMesh(Model);
	Item->EmptyOverrideMaterials();
	// Clothing is modelled around the standing simple body, so it is placed relative to that body's bone rest position
	// (also on the realistic body, which has the same height).
	const USkeletalMesh* Fit = bRealistic ? (Outfit.bFemale ? FemaleMesh : MaleMesh).LoadSynchronous() : GetSkeletalMeshAsset();
	if (Slot != 4 && Fit)
	{
		auto RestOf = [Bone](const USkeletalMesh* Mesh)
		{
			const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
			FTransform Rest = FTransform::Identity;
			for (int32 Index = Skeleton.FindBoneIndex(Bone); Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index))
			{
				Rest = Rest * Skeleton.GetRefBonePose()[Index];
			}
			return Rest;
		};
		const FTransform Rest = RestOf(Fit);
		// The realistic chest is shallower front to back: pull body armour and pack straps in toward the spine
		// (mesh space: Y is front to back) so they sit on the shirt instead of floating in front of it.
		// The realistic female is slimmer still: her pack hung a hand's width off her back.
		const float Depth = !bRealistic ? 1.f : Outfit.bFemale ? (Slot == 3 ? 0.55f : 1.f) : Slot == 3 ? 0.8f : Slot == 2 ? 0.88f : 1.f;
		// Her shoulders are narrower too: without this the pack's straps stood out past them.
		const float Width = bRealistic && Outfit.bFemale && Slot == 3 ? 0.85f : 1.f;
		if (Depth < 1.f || Width < 1.f)
		{
			const FVector Scale(Width, Depth, 1.f);
			const FVector Spine = Rest.GetLocation();
			Item->SetRelativeTransform(FTransform(FQuat::Identity, Spine - Spine * Scale, Scale) * Rest.Inverse());
		}
		else
		{
			Item->SetRelativeTransform(Rest.Inverse());
		}
	}
}

void ULOBodyComponent::SetPose(const FLOPose& Pose)
{
	if (ULOAnimInstance* Anim = Cast<ULOAnimInstance>(GetAnimInstance()))
	{
		Anim->Pose = Pose;
	}
}

void ULOBodyComponent::Kick()
{
	if (ULOAnimInstance* Anim = Cast<ULOAnimInstance>(GetAnimInstance()))
	{
		Anim->Recoil = 1.f;
	}
}

void ULOBodyComponent::SetFirstPerson(bool bOn)
{
	if (bFirstPerson == bOn)
	{
		return;
	}
	// Only this machine's copy changes, and this is only called for the locally controlled pawn. The camera sits in
	// the head and the gun is held up to it, so the body, its parts and everything worn but the gun go out of sight.
	if (bOn)
	{
		bSavedNoSee = bOwnerNoSee;
	}
	const bool bBase = bSavedNoSee;
	bFirstPerson = bOn;
	SetOwnerNoSee(bBase || bOn);
	for (int32 Slot = 0; Slot < Worn.Num(); ++Slot)
	{
		if (Worn[Slot])
		{
			Worn[Slot]->SetOwnerNoSee(bBase || (bOn && Slot != 4));
		}
	}
	for (USkeletalMeshComponent* Part : Parts)
	{
		if (Part)
		{
			Part->SetOwnerNoSee(bBase || bOn);
		}
	}
	if (Cuffs)
	{
		Cuffs->SetOwnerNoSee(bBase || bOn);
	}
}

void ULOBodyComponent::HoldGunToView(USceneComponent* View, const FVector& SightLocal, float Ahead)
{
	UStaticMeshComponent* Gun = GetWeaponComponent();
	if (!Gun || !View)
	{
		if (Gun && (GunView.IsValid() || Gun->GetAttachParent() != this))
		{
			Gun->AttachToComponent(this, FAttachmentTransformRules::KeepRelativeTransform, GunParent);
			Gun->SetRelativeTransform(GunGrip);
		}
		GunView = nullptr;
		return;
	}
	if (Gun->GetAttachParent() != View)
	{
		Gun->AttachToComponent(View, FAttachmentTransformRules::KeepRelativeTransform);
	}
	GunView = View;
	// Gun meshes point the barrel along +Y with +Z up; the view looks along +X.
	const FQuat Turn = FRotator(0.f, -90.f, 0.f).Quaternion();
	const FVector Scale = GunGrip.GetScale3D();
	Gun->SetRelativeTransform(FTransform(Turn, FVector(Ahead, 0.f, 0.f) - Turn.RotateVector(SightLocal * Scale), Scale));
}

FName ULOBodyComponent::GetWeaponName() const
{
	const UStaticMeshComponent* Gun = Worn.IsValidIndex(4) ? Worn[4].Get() : nullptr;
	return Gun && Gun->GetStaticMesh() ? Gun->GetStaticMesh()->GetFName() : NAME_None;
}

void ULOBodyComponent::UpdateCuffs(bool bOn)
{
	if (!bOn)
	{
		if (Cuffs)
		{
			Cuffs->SetVisibility(false);
		}
		return;
	}
	if (!Cuffs)
	{
		UStaticMesh* Model = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/LastOut/Meshes/SM_LO_Handcuffs.SM_LO_Handcuffs"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Model)
		{
			return;
		}
		Cuffs = NewObject<UStaticMeshComponent>(GetOwner());
		Cuffs->SetStaticMesh(Model);
		Cuffs->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cuffs->SetCastShadow(false);
		Cuffs->SetUsingAbsoluteLocation(true);
		Cuffs->SetUsingAbsoluteRotation(true);
		Cuffs->SetUsingAbsoluteScale(true);
		// A little over life size so they read from a distance.
		Cuffs->SetWorldScale3D(FVector(1.25f));
		Cuffs->SetupAttachment(this);
		Cuffs->RegisterComponent();
	}
	// Placed each frame between the wrists, rings along the line from the left wrist to the right.
	const FVector Left = GetBoneLocation(TEXT("hand_l")), Right = GetBoneLocation(TEXT("hand_r"));
	const FVector Across = (Right - Left).GetSafeNormal();
	Cuffs->SetVisibility(IsVisible() && !Across.IsNearlyZero());
	if (!Across.IsNearlyZero())
	{
		Cuffs->SetWorldLocationAndRotation((Left + Right) * 0.5, FRotationMatrix::MakeFromXZ(Across, FVector::UpVector).ToQuat());
	}
}

// ---------------------------------------------------------------- Style

FLOStyle FLOStyle::Unpack(int32 Packed)
{
	FLOStyle S;
	int32* Parts[] = { &S.Face, &S.Hair, &S.HairColor, &S.Eyes, &S.Beard, &S.Top, &S.Bottom };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Parts); ++Index)
	{
		*Parts[Index] = (Packed >> (Index * 4)) & 15;
	}
	S.Face = FMath::Min(S.Face, Faces);
	S.Hair = FMath::Min(S.Hair, Hairs);
	S.HairColor = FMath::Min(S.HairColor, HairColors);
	S.Eyes = FMath::Min(S.Eyes, EyeColors);
	S.Beard = FMath::Min(S.Beard, Beards);
	S.Top = FMath::Min(S.Top, Tops);
	S.Bottom = FMath::Min(S.Bottom, Bottoms);
	return S;
}

int32 FLOStyle::Pack() const
{
	const int32 Parts[] = { Face, Hair, HairColor, Eyes, Beard, Top, Bottom };
	int32 Packed = 0;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Parts); ++Index)
	{
		Packed |= (FMath::Clamp(Parts[Index], 0, 15)) << (Index * 4);
	}
	return Packed;
}

FLinearColor FLOStyle::HairColorOf(int32 Index)
{
	static const FLinearColor Colors[] = { FLinearColor(0.012f, 0.009f, 0.008f), FLinearColor(0.035f, 0.018f, 0.01f), FLinearColor(0.085f, 0.04f, 0.018f),
		FLinearColor(0.2f, 0.13f, 0.06f), FLinearColor(0.11f, 0.03f, 0.012f), FLinearColor(0.2f, 0.2f, 0.19f) };
	return Colors[FMath::Clamp(Index - 1, 0, HairColors - 1)];
}

FLinearColor FLOStyle::EyeColorOf(int32 Index)
{
	static const FLinearColor Colors[] = { FLinearColor(0.05f, 0.022f, 0.01f), FLinearColor(0.04f, 0.1f, 0.16f), FLinearColor(0.05f, 0.09f, 0.04f), FLinearColor(0.08f, 0.085f, 0.09f) };
	return Colors[FMath::Clamp(Index - 1, 0, EyeColors - 1)];
}

FLinearColor FLOStyle::TopColorOf(int32 Index)
{
	// Olive, forest, khaki, charcoal, navy, maroon, sand, black; then teal, white, orange, mid grey (added later, so
	// saved picks keep their colour).
	static const FLinearColor Colors[] = { FLinearColor(0.05f, 0.09f, 0.03f), FLinearColor(0.025f, 0.06f, 0.03f), FLinearColor(0.16f, 0.13f, 0.07f), FLinearColor(0.035f, 0.036f, 0.038f),
		FLinearColor(0.015f, 0.025f, 0.07f), FLinearColor(0.12f, 0.02f, 0.025f), FLinearColor(0.3f, 0.24f, 0.15f), FLinearColor(0.012f, 0.012f, 0.014f),
		FLinearColor(0.012f, 0.16f, 0.2f), FLinearColor(0.5f, 0.5f, 0.48f), FLinearColor(0.5f, 0.1f, 0.015f), FLinearColor(0.1f, 0.1f, 0.105f) };
	return Colors[FMath::Clamp(Index - 1, 0, Tops - 1)];
}

FLinearColor FLOStyle::BottomColorOf(int32 Index)
{
	// Field brown, olive drab, tan, denim, black; then charcoal, orange, mid grey.
	static const FLinearColor Colors[] = { FLinearColor(0.075f, 0.065f, 0.04f), FLinearColor(0.055f, 0.06f, 0.035f), FLinearColor(0.2f, 0.16f, 0.09f), FLinearColor(0.03f, 0.05f, 0.09f), FLinearColor(0.02f, 0.02f, 0.024f),
		FLinearColor(0.035f, 0.036f, 0.04f), FLinearColor(0.5f, 0.1f, 0.015f), FLinearColor(0.1f, 0.1f, 0.105f) };
	return Colors[FMath::Clamp(Index - 1, 0, Bottoms - 1)];
}

FName FLOStyle::HairMesh(int32 Index)
{
	static const TCHAR* const Names[] = { TEXT("SM_LO_HairShort"), TEXT("SM_LO_HairCurlsM"), TEXT("SM_LO_HairBob"), TEXT("SM_LO_HairTail"), TEXT("SM_LO_HairCurlsF"), TEXT(""), TEXT("SM_LO_HairPixie") };
	const TCHAR* Name = Names[FMath::Clamp(Index - 1, 0, Hairs - 1)];
	return *Name ? FName(Name) : NAME_None;
}

FVector ULOBodyComponent::GetMuzzle() const
{
	const UStaticMeshComponent* Gun = Worn.IsValidIndex(4) ? Worn[4].Get() : nullptr;
	return Gun && Gun->GetStaticMesh() ? Gun->Bounds.Origin + GetOwner()->GetActorForwardVector() * 30.0 : GetComponentLocation() + FVector(0, 0, 140);
}