// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "HelicopterPawn.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UHelicopterMovementComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class HOMEWORK7_API AHelicopterPawn : public APawn
{
	GENERATED_BODY()

public:
	AHelicopterPawn();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:

	void HandleVerticalMove(const FInputActionValue& value);
	void HandleHorizontalMove(const FInputActionValue& value);
	void HandleYawTilt(const FInputActionValue& value);
	void HandlePitchTilt(const FInputActionValue& value);
	void HandleRollTilt(const FInputActionValue& value);
	void HandleCameraMove(const FInputActionValue& value);





public:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* RootBoxComponent;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components")
	USkeletalMeshComponent* HelicopterMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UHelicopterMovementComponent* HelicopterMoveComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	USpringArmComponent* HelicopterSpringArm;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UCameraComponent* HelicopterCamera;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraYawSpeed = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraPtichSpeed = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraMinPitch = -80.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraMaxPitch = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputMappingContext* IMC;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* AscendAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* YawAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* PitchAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* RollAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* LookAction;



};
