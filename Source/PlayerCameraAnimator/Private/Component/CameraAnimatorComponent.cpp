// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/CameraAnimatorComponent.h"
#include "Interface/CameraAnimatorInterface.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraComponent.h"

// Sets default values for this component's properties
UCameraAnimatorComponent::UCameraAnimatorComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	CameraImpactTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("Impact Timeline"));
	HeadBobTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("HeadBob Timeline")); 
	CustomShakeTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("CustomShake Timeline"));
	// ...

}

void UCameraAnimatorComponent::TriggerCameraImpact(FGameplayTag HitTag, const FName HitDirection, const float Magnitude)
{
	const FRotator* TargetOffset = HitDirectionToRotation.Find(HitDirection);
	
	// if a bad hit direction is given then just use a basic value.
	if (!TargetOffset)
	{
		const FRotator GenericRot = FRotator(0, 0, 1);
		UE_LOG(LogClass, Warning, TEXT("Bad hit direction given to TriggerCameraImpact (%s). Using basic value."), *HitDirection.ToString());
		TargetOffset = &GenericRot;
		
	}


	ImpactTargetOffset = *TargetOffset;
	CurrentImpactMagnitudeMultiplier = Magnitude;
	if (CameraImpactTimeline)
	{
		CameraImpactTimeline->PlayFromStart();
	}
}


void UCameraAnimatorComponent::SetupHeadBobTimeline()
{
	if (HeadBobCurve && HeadBobTimeline)
	{
		FOnTimelineVector ProgressFunction;
		ProgressFunction.BindUFunction(this, FName("HandleHeadBobTimelineProgress"));

		HeadBobTimeline->AddInterpVector(HeadBobCurve, ProgressFunction);
		HeadBobTimeline->SetLooping(true);
		HeadBobTimeline->SetPlayRate(HeadBobFrequency);
	}
}

// Called when the game starts
void UCameraAnimatorComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...

	AActor* Owner = GetOwner();
	
	// Ensure owners implement the interface
	check(GetOwner());
	
	if (Owner->Implements<UCameraAnimatorInterface>())
	{
		OwnerCameraRoot = ICameraAnimatorInterface::Execute_GetTargetCameraComponent(Owner);
	}
	check(OwnerCameraRoot);

	
	CameraRestRotation = OwnerCameraRoot->GetRelativeRotation();
	SetupImpactTimeline();
	SetupHeadBobTimeline();

}

void UCameraAnimatorComponent::SetupImpactTimeline()
{
	if (ImpactAnimationCurve && CameraImpactTimeline)
	{
		FOnTimelineFloat ProgressFunction;
		ProgressFunction.BindUFunction(this, FName("HandleImpactTimelineProgress"));

		FOnTimelineEvent TimelineFinished;
		TimelineFinished.BindUFunction(this, FName("HandleImpactTimelineFinished"));

		CameraImpactTimeline->AddInterpFloat(ImpactAnimationCurve, ProgressFunction);
		CameraImpactTimeline->SetTimelineFinishedFunc(TimelineFinished);
		CameraImpactTimeline->SetLooping(false);
	}
}

void UCameraAnimatorComponent::HandleImpactTimelineProgress(float Value)
{
	
	ImpactOffset = FMath::Lerp(
		FRotator::ZeroRotator,
		ImpactTargetOffset * CurrentImpactMagnitudeMultiplier,
		Value
	);
}

void UCameraAnimatorComponent::HandleImpactTimelineFinished()
{
	ImpactOffset = FRotator::ZeroRotator;
}

void UCameraAnimatorComponent::StartHeadBob()
{

	if (!HeadBobTimeline)
	{
		UE_LOG(LogTemp, Warning, TEXT("No Head Bob Timeline"));
		return;
	}

	if (HeadBobTimeline->IsPlaying())
	{
		return;
	};

	if (HeadBobTimeline && !HeadBobTimeline->IsPlaying())
	{
		HeadBobTimeline->PlayFromStart();
		return;
	}
}

// Stop head bobbing
void UCameraAnimatorComponent::StopHeadBob()
{
	if (HeadBobTimeline && HeadBobTimeline->IsPlaying())
	{
		HeadBobTimeline->Stop();
		HeadBobOffset = FRotator::ZeroRotator;
	}
}

// Head bob timeline progress
void UCameraAnimatorComponent::HandleHeadBobTimelineProgress(FVector Value)
{
	float PitchBob = Value.X * HeadBobAmplitude;
	float YawBob =Value.Y * HeadBobAmplitude;
	float RollBob = Value.Z * HeadBobAmplitude;
	// Apply the combined offset
	HeadBobOffset = FRotator(PitchBob, YawBob, RollBob);
}


void UCameraAnimatorComponent::SetupCustomShakeTimeline(UCurveVector* ShakeCurve, float Magnitude, float TimelineLength)
{
	if (!CustomShakeTimeline || !ShakeCurve) return;

	CustomShakeTimeline->Stop();
	CustomShakeOffset = FRotator::ZeroRotator;

	// Timeline settings
	CustomShakeTimeline->SetTimelineLengthMode(ETimelineLengthMode::TL_TimelineLength);
	CustomShakeTimeline->SetTimelineLength(TimelineLength);
	CustomShakeTimeline->SetLooping(false);
	CustomShakeTimeline->SetPlayRate(1.0f);

	FOnTimelineVector ProgressFunction;
	ProgressFunction.BindUFunction(this, FName("HandleCustomShakeTimelineProgress"));

	FOnTimelineEvent TimelineFinished;
	TimelineFinished.BindUFunction(this, FName("HandleCustomShakeTimelineFinished"));

	static const FName CustomShakeTrackName(TEXT("CustomShakeTrack"));

	// Add fresh vector track
	CustomShakeTimeline->AddInterpVector(ShakeCurve, ProgressFunction, CustomShakeTrackName);
	CustomShakeTimeline->SetTimelineFinishedFunc(TimelineFinished);

	ActiveCustomShakeVectorCurve = ShakeCurve;
	CustomShakeMagnitude = Magnitude;

	CustomShakeTimeline->PlayFromStart();
}

// Public function to trigger the shake
void UCameraAnimatorComponent::CustomShake(UCurveVector* ShakeCurve, float Magnitude, float TimelineLength)
{
	SetupCustomShakeTimeline(ShakeCurve, Magnitude, TimelineLength);
}

// Timeline progress
void UCameraAnimatorComponent::HandleCustomShakeTimelineProgress(FVector Value)
{
	// Example: shake on pitch, you can expand to yaw/roll as needed
	// Value.X = Pitch, Value.Y = Yaw, Value.Z = Roll
	CustomShakeOffset = FRotator(Value.X * CustomShakeMagnitude,
		Value.Y * CustomShakeMagnitude,
		Value.Z * CustomShakeMagnitude);
}

// Timeline finished
void UCameraAnimatorComponent::HandleCustomShakeTimelineFinished()
{
	CustomShakeOffset = FRotator::ZeroRotator;
}


// Called every frame
void UCameraAnimatorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// --- Auto head bob detection ---
	bool bShouldHeadBob = false;
	bool bIsFalling = false;
	if (AActor* Owner = GetOwner())
	{
		FVector Velocity = FVector::ZeroVector;

		// Try to get velocity from Character or Pawn
		if (ACharacter* Character = Cast<ACharacter>(Owner))
		{
			if (Character->GetCharacterMovement())
			{
				Velocity = Character->GetVelocity();
				bIsFalling = Character->GetCharacterMovement()->IsFalling();
			}
		}
		else if (APawn* Pawn = Cast<APawn>(Owner))
		{
			if (Pawn->GetMovementComponent())
			{
				Velocity = Pawn->GetVelocity();
				bIsFalling = Pawn->GetMovementComponent()->IsFalling();
			}
		}
		else
		{
			Velocity = Owner->GetVelocity();
		}

		// Consider a small threshold to avoid bobbing when nearly stationary
		constexpr float MinSpeedForBob = 5.0f;
		bShouldHeadBob = Velocity.SizeSquared() > FMath::Square(MinSpeedForBob) && !bIsFalling;
	}

	if (bShouldHeadBob)
	{
		StartHeadBob();
	}
	else
	{
		StopHeadBob();
	}

	// --- Existing camera offset logic ---
	if (OwnerCameraRoot)
	{
		FRotator FinalOffset = HeadBobOffset + CustomShakeOffset + ImpactOffset;
		OwnerCameraRoot->SetRelativeRotation(CameraRestRotation + FinalOffset);
	}
	// ...
}

