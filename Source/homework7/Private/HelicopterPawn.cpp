// Fill out your copyright notice in the Description page of Project Settings.

#include "HelicopterPawn.h"
#include "HelicopterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"


inline AHelicopterPawn::AHelicopterPawn()
{
	PrimaryActorTick.bCanEverTick = false;
	RootBoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("RootBoxComponent"));
	SetRootComponent(RootBoxComponent);
	RootBoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	RootBoxComponent->SetCollisionObjectType(ECC_Pawn);
	RootBoxComponent->SetCollisionResponseToAllChannels(ECR_Block);

	HelicopterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HelicopterMesh"));
	HelicopterMesh->SetupAttachment(RootBoxComponent);
	HelicopterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HelicopterSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("HelicopterSpringArm"));
	HelicopterSpringArm->SetupAttachment(RootBoxComponent);
	HelicopterSpringArm->TargetArmLength = 1400.f;
	HelicopterSpringArm->bUsePawnControlRotation = true;
	HelicopterSpringArm->bInheritYaw = true;
	HelicopterSpringArm->bInheritPitch = true;
	HelicopterSpringArm->bDoCollisionTest = true;
	HelicopterSpringArm->SetRelativeLocation(FVector(0, 0, 60));

	HelicopterCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("HelicopterCamera"));
	HelicopterCamera->SetupAttachment(HelicopterSpringArm, USpringArmComponent::SocketName);
	HelicopterCamera->bUsePawnControlRotation = false;

	HelicopterMoveComponent = CreateDefaultSubobject<UHelicopterMovementComponent>(TEXT("HelicopterMoveComponent"));


	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
}

// Called when the game starts or when spawned
void AHelicopterPawn::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
				LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (IMC)
				{
					Subsystem->AddMappingContext(IMC, 0);
				}
			}
		}
	}
	
}


// Called to bind functionality to input
void AHelicopterPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	check(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (AscendAction) {
			EnhancedInput->BindAction(AscendAction, ETriggerEvent::Triggered, this, &AHelicopterPawn::HandleVerticalMove);
			EnhancedInput->BindAction(AscendAction, ETriggerEvent::Completed, this, &AHelicopterPawn::HandleVerticalMove);
		}
		if (YawAction) {
			EnhancedInput->BindAction(YawAction, ETriggerEvent::Triggered, this, &AHelicopterPawn::HandleYawTilt);
			EnhancedInput->BindAction(YawAction, ETriggerEvent::Completed, this, &AHelicopterPawn::HandleYawTilt);
		}
		if (PitchAction) {
			EnhancedInput->BindAction(PitchAction, ETriggerEvent::Triggered, this, &AHelicopterPawn::HandlePitchTilt);
			EnhancedInput->BindAction(PitchAction, ETriggerEvent::Completed, this, &AHelicopterPawn::HandlePitchTilt);
		}
		if (RollAction) {
			EnhancedInput->BindAction(RollAction, ETriggerEvent::Triggered, this, &AHelicopterPawn::HandleRollTilt);
			EnhancedInput->BindAction(RollAction, ETriggerEvent::Completed, this, &AHelicopterPawn::HandleRollTilt);
		}
		if (LookAction) {
			EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AHelicopterPawn::HandleCameraMove);

		}


	}

}



void AHelicopterPawn::HandleVerticalMove(const FInputActionValue& value)
{
	float inputVal = value.Get<float>();
	//비행 고도 조절
	if (HelicopterMoveComponent) {
		HelicopterMoveComponent->SetVerticalInput(inputVal);
		GEngine->AddOnScreenDebugMessage(0, 1, FColor::White, FString::Printf(TEXT("VerticalMove called, : val:%f"), inputVal));
	}
}

void AHelicopterPawn::HandleHorizontalMove(const FInputActionValue& value)
{
	float inputVal = value.Get<float>();
	//수평이동(약 10'정도 기울임?)

}

void AHelicopterPawn::HandleYawTilt(const FInputActionValue& value)
{
	float inputVal = value.Get<float>();
	//회전
	if (HelicopterMoveComponent) {
		HelicopterMoveComponent->SetYawInput(inputVal);
		GEngine->AddOnScreenDebugMessage(1, 1, FColor::White, FString::Printf(TEXT("YawTilt called, : val:%f"), inputVal));
	}
}

void AHelicopterPawn::HandlePitchTilt(const FInputActionValue& value)
{
	float inputVal = value.Get<float>();
	//앞뒤 기울임, 전후진

	if (HelicopterMoveComponent) {
		HelicopterMoveComponent->SetPitchInput(inputVal);
		GEngine->AddOnScreenDebugMessage(2, 1, FColor::White, FString::Printf(TEXT("PitchTilt called, : val:%f"), inputVal));
	}
}

void AHelicopterPawn::HandleRollTilt(const FInputActionValue& value)
{
	float inputVal = value.Get<float>();
	//좌우 기울임 

	if (HelicopterMoveComponent) {
		HelicopterMoveComponent->SetRollInput(inputVal);
		GEngine->AddOnScreenDebugMessage(3, 1, FColor::White, FString::Printf(TEXT("RollTilt called, : val:%f"), inputVal));
	}
}

void AHelicopterPawn::HandleCameraMove(const FInputActionValue& value)
{
	const FVector2D LookValue = value.Get<FVector2D>();
	if (!Controller || LookValue.IsNearlyZero())
		return;
	//GEngine->AddOnScreenDebugMessage(1, 1, FColor::White, FString::Printf(TEXT("Action Look called, : x:%f, y:%f"), LookValue.X, LookValue.Y));

	//컨트롤러의 Rotation은 플레이어가 바라보고 있는 방향
	FRotator ControlRot = Controller->GetControlRotation();

	//마우스 이동값을 더함
	ControlRot.Yaw += LookValue.X * CameraYawSpeed;
	ControlRot.Pitch += LookValue.Y * CameraPtichSpeed;

	// 상하 회전각도의 제한을 두려면 ClampAngle을 이용하여 제한한다.(값, 최소, 최대)
	ControlRot.Pitch = FMath::ClampAngle(
		ControlRot.Pitch + LookValue.Y * CameraPtichSpeed,
		CameraMinPitch,
		CameraMaxPitch
	);

	Controller->SetControlRotation(ControlRot);
}
