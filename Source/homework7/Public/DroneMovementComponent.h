// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PawnMovementComponent.h"
#include "DroneMovementComponent.generated.h"

/**
 * 
 */
UCLASS()
class HOMEWORK7_API UDroneMovementComponent : public UPawnMovementComponent
{
	GENERATED_BODY()

public:
	UDroneMovementComponent();

	virtual void TickComponent(
		float DeltaTime,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	virtual float GetMaxSpeed() const override;

	void SetVerticalInput(float Value);
	void SetYawInput(float Value);
	void SetPitchInput(float Value);
	void SetRollInput(float Value);

	void SetHoverEnabled(bool bEnabled);
	bool IsHoverEnabled() const { return bHoverEnabled; }

	bool IsGrounded() const { return bIsGrounded; }

	float GetCurrentPitchAngle() const { return CurrentPitchAngle; }
	float GetCurrentRollAngle() const { return CurrentRollAngle; }

protected:
	// ===== input state =====
	float ThrottleInput = 0.f;
	float YawInput = 0.f;
	float PitchInput = 0.f;
	float RollInput = 0.f;

	// ===== movement state =====
	FVector Velocity = FVector::ZeroVector;
	float VerticalSpeed = 0.f;

	// ===== attitude =====
	float CurrentPitchAngle = 0.f;
	float CurrentRollAngle = 0.f;
	float TargetPitchAngle = 0.f;
	float TargetRollAngle = 0.f;

	// ===== options =====
	bool bHoverEnabled = false;
	bool bIsGrounded = false;
	float HoverTargetZ = 0.f;

	// ===== tuning =====
	UPROPERTY(EditAnywhere, Category = "Drone|Gravity")
	float Gravity = 980.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Vertical")
	float MaxRiseSpeed = 700.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Vertical")
	float MaxFallSpeed = 1200.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Vertical")
	float VerticalAccel = 2200.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Horizontal")
	float MaxHorizontalSpeed = 1200.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Horizontal")
	float HorizontalAccel = 2400.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Horizontal")
	float HorizontalDecel = 1800.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Yaw")
	float MaxYawRate = 120.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Tilt")
	float MaxPitchAngle = 25.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Tilt")
	float MaxRollAngle = 25.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Tilt")
	float PitchInterpSpeed = 5.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Tilt")
	float RollInterpSpeed = 5.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Hover")
	float HoverStrength = 6.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Hover")
	float HoverDampingInterp = 4.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Ground")
	float GroundCheckDistance = 15.f;

	UPROPERTY(EditAnywhere, Category = "Drone|Ground")
	float GroundStickTolerance = 5.f;

protected:
	void UpdateGroundState();
	bool CanUseFlightControl() const;

	void UpdateYaw(float DeltaTime);
	void UpdateTilt(float DeltaTime);
	void UpdateHorizontalMovement(float DeltaTime);
	void UpdateVerticalMovement(float DeltaTime);
	void ApplyMovement(float DeltaTime);

	void ResetFlightControl(float DeltaTime);
};