// Fill out your copyright notice in the Description page of Project Settings.


#include "DronePawn.h"
#include "Components/BoxComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "DroneMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"


// Sets default values
ADronePawn::ADronePawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	RootComp = CreateDefaultSubobject<UBoxComponent>(TEXT("RootComponent"));
	SetRootComponent(RootComp);
	RootComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComponent"));
	SpringArmComp->SetupAttachment(RootComp);
	SpringArmComp->bUsePawnControlRotation = true;
	SpringArmComp->bInheritYaw = true;
	SpringArmComp->bInheritPitch = true;
	SpringArmComp->bDoCollisionTest = true;
	SpringArmComp->TargetArmLength = 1000.f;

	StaticMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMeshComponent"));
	StaticMeshComp->SetupAttachment(RootComp);
	StaticMeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComp->SetupAttachment(SpringArmComp, USpringArmComponent::SocketName);
	CameraComp->FirstPersonFieldOfView = 75;
	CameraComp->bUsePawnControlRotation = false;

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	DroneMoveComponent = CreateDefaultSubobject<UDroneMovementComponent>(TEXT("DroneMovementComponent"));

}

void ADronePawn::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
				LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (DefaultInputMappingContext)
				{
					Subsystem->AddMappingContext(DefaultInputMappingContext, 0);
				}
			}
		}
	}
}


void ADronePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);	
	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (VerticalMoveAction) {
			EnhancedInput->BindAction(VerticalMoveAction, ETriggerEvent::Triggered, this, &ADronePawn::HandleVeticalMoveAction);
			EnhancedInput->BindAction(VerticalMoveAction, ETriggerEvent::Completed, this, &ADronePawn::HandleVeticalMoveAction);
		}
		if (YawAction) {
			EnhancedInput->BindAction(YawAction, ETriggerEvent::Triggered, this, &ADronePawn::HandleYawAction);
			EnhancedInput->BindAction(YawAction, ETriggerEvent::Completed, this, &ADronePawn::HandleYawAction);
		}
		if (PitchAction) {
			EnhancedInput->BindAction(PitchAction, ETriggerEvent::Triggered, this, &ADronePawn::HandlePitchAction);
			EnhancedInput->BindAction(PitchAction, ETriggerEvent::Completed, this, &ADronePawn::HandlePitchAction);
		}
		if (RollAction) {
			EnhancedInput->BindAction(RollAction, ETriggerEvent::Triggered, this, &ADronePawn::HandleRollAction);
			EnhancedInput->BindAction(RollAction, ETriggerEvent::Completed, this, &ADronePawn::HandleRollAction);
		}
		if (ToggleHoverAction) {
			EnhancedInput->BindAction(ToggleHoverAction, ETriggerEvent::Triggered, this, &ADronePawn::HandleToggleHover);
		}
		if (LookAction) {
			EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ADronePawn::HandleLookAction);
		}
	}
}

void ADronePawn::HandleVeticalMoveAction(const FInputActionValue& value)
{
	float val = value.Get<float>();
	DroneMoveComponent->SetVerticalInput(val);
}

void ADronePawn::HandleYawAction(const FInputActionValue& value)
{
	float val = value.Get<float>();
	DroneMoveComponent->SetYawInput(val);
}

void ADronePawn::HandlePitchAction(const FInputActionValue& value)
{
	float val = value.Get<float>();
	DroneMoveComponent->SetPitchInput(val);
}

void ADronePawn::HandleRollAction(const FInputActionValue& value)
{
	float val = value.Get<float>();
	DroneMoveComponent->SetRollInput(val);
}

void ADronePawn::HandleToggleHover(const FInputActionValue& value)
{
	float val = value.Get<bool>();
	DroneMoveComponent->SetHoverEnabled(!DroneMoveComponent->IsHoverEnabled());
}

void ADronePawn::HandleLookAction(const FInputActionValue& value)
{
	const FVector2D LookValue = value.Get<FVector2D>();
	//GEngine->AddOnScreenDebugMessage(1, 1, FColor::White, FString::Printf(TEXT("Action Look called, : x:%f, y:%f"), LookValue.X, LookValue.Y));

	if (!Controller || LookValue.IsNearlyZero())
		return;
	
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


