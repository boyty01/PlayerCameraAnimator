// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CameraAnimatorInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UCameraAnimatorInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class PLAYERCAMERAANIMATOR_API ICameraAnimatorInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	// Should return the associated camera or scene root of the camera that should be manipulated by the animator.
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category ="CameraAnimator")
	class USceneComponent* GetTargetCameraComponent();


	// Helper function to decouple component functions. Should forward events to the components TriggerCameraHit
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "CameraAnimator")
	void TriggerCameraHit(FGameplayTag DamageTag, FName Direction, float Magnitude);


	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "CameraAnimator")
	void PlayCustomCameraAnimation(UCurveVector* VectorCurve);
};
