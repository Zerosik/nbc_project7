// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PawnMovementComponent.h"
#include "HelicopterMovementComponent.generated.h"

struct FInputActionValue;


UCLASS()
class HOMEWORK7_API UHelicopterMovementComponent : public UPawnMovementComponent
{
	GENERATED_BODY()
public:
	UHelicopterMovementComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(
		float DeltaTime,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction
	) override;

public:
	void SetVerticalInput(float InMoveInput);
	void SetYawInput(float InYawInput);
	void SetPitchInput(float InVerticalInput);
	void SetRollInput(float InVerticalInput);

protected:
	void UpdateGravityDirection();
	FVector GetGravityUpVector() const;
	FVector ComputeMoveDirection() const;
	void UpdateLinearVelocity(const FVector& DesiredMoveDirection, float DeltaTime);
	void ApplyArtificialGravity(float DeltaTime);
	void ApplyYawRotation(float DeltaTime);
	void AlignToGravity(float DeltaTime);
	void ApplyMovement(float DeltaTime);

private:
	UPROPERTY()
	TObjectPtr<APawn> OwnerPawn;



private:
	FVector2D MoveInput = FVector2D::ZeroVector;
	float VerticalInput = 0.f;
	float YawInput = 0.f;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gravity")
	FVector GravityDirection = FVector(0.f, 0.f, -1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gravity")
	float GravityStrength = 980.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	float MaxMoveSpeed = 1600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	float MoveAcceleration = 3200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	float MoveDeceleration = 2400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	float MaxVerticalSpeed = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	float VerticalAcceleration = 2200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Move")
	float VerticalDeceleration = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotate")
	float YawRotationSpeed = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotate")
	bool bAlignToGravity = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotate")
	float GravityAlignSpeed = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotate")
	bool bUseCameraRelativeMovement = true;

private:
	FVector CurrentVelocity = FVector::ZeroVector;
};