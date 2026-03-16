// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTags.h"
#include "Components/TimelineComponent.h"
#include "Curves/CurveFloat.h"
#include "CameraAnimatorComponent.generated.h"

class UCameraComponent;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PLAYERCAMERAANIMATOR_API UCameraAnimatorComponent : public UActorComponent
{
	GENERATED_BODY()

public:	

	UCameraAnimatorComponent();

	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;


	// Triggers the impact animation, for situations like player receiving hits from specific directions.
	UFUNCTION(BlueprintCallable)
	void TriggerCameraImpact(FGameplayTag HitTag, const FName HitDirection, const float Magnitude);

	UFUNCTION(BlueprintCallable, Category = "Camera Animation|HeadBob")
	void StartHeadBob();

	UFUNCTION(BlueprintCallable, Category = "Camera Animation|HeadBob")
	void StopHeadBob();


	UFUNCTION(BlueprintCallable, Category = "Camera Animation|CustomShake")
	void CustomShake(UCurveVector* ShakeCurve, float Magnitude, float TimelineLength = 1.0f);

protected:

	// --- Custom Shake ---
	UFUNCTION()
	void HandleCustomShakeTimelineProgress(FVector Value);

	UFUNCTION()
	void HandleCustomShakeTimelineFinished();

	UFUNCTION()
	void HandleHeadBobTimelineProgress(FVector Value);

	UPROPERTY()
	UTimelineComponent* CustomShakeTimeline = nullptr;

	UPROPERTY()
	UCurveVector* ActiveCustomShakeVectorCurve = nullptr;

	float CustomShakeMagnitude = 1.0f;

	FRotator CustomShakeOffset = FRotator::ZeroRotator;

	void SetupCustomShakeTimeline(UCurveVector* ShakeCurve, float Magnitude, float TimelineLength);

	// --- Head Bob ---
	UPROPERTY(EditAnywhere, Category = "Camera Animation|HeadBob")
	UCurveVector* HeadBobCurve;

	UPROPERTY(EditAnywhere, Category = "Camera Animation|HeadBob")
	float HeadBobAmplitude = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Camera Animation|HeadBob")
	float HeadBobFrequency = 1.5f;

	UPROPERTY()
	UTimelineComponent* HeadBobTimeline;

	FRotator HeadBobOffset;

	void SetupHeadBobTimeline();

	// Defines the rotators for hits from specified directions. Tweak these to define the base rotation angles
	// that should be applied when TriggerCameraImpact() is called.
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category ="Camera Impact")
	TMap<FName, FRotator> HitDirectionToRotation = 
	{
		{ "Right",      FRotator(0.f, -5.f, 0.f) },     
		{ "Left",       FRotator(0.f, 5.f, 0.f) },
		{ "Top",        FRotator(-5.f, 0.f, 0.f) },
		{ "Bottom",     FRotator(5.f, 0.f, 0.f) },
		{ "Top Right",  FRotator(-3.f, -3.f, 0.f) },
		{ "Bottom Left",FRotator(3.f, 3.f, 0.f) },
	};

	// this is the "resting" camera rotation. this is grabbed on begin play and is considered the start and end
	// rotation for any camera animations.
	UPROPERTY()
	FRotator CameraRestRotation;

	FRotator ImpactOffset = FRotator::ZeroRotator;

	UPROPERTY()
	FRotator ImpactTargetOffset;


	// Called when the game starts
	virtual void BeginPlay() override;

	UPROPERTY()
	USceneComponent* OwnerCameraRoot;

	UFUNCTION()
	void HandleImpactTimelineProgress(float Value);

	UFUNCTION()
	void HandleImpactTimelineFinished();

	UPROPERTY()
	UTimelineComponent* CameraImpactTimeline;

	// The curve to use for impacts. Should ramp up and back for a smooth animations.
	UPROPERTY(EditAnywhere, Category = "Camera Animation")
	UCurveFloat* ImpactAnimationCurve;


private:

	float CurrentImpactMagnitudeMultiplier{ 1.0f };

	void SetupImpactTimeline();


};
