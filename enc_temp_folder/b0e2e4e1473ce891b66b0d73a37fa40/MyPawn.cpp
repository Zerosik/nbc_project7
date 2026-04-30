// Fill out your copyright notice in the Description page of Project Settings.

#include "MyPawn.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "MyPlayerController.h"
#include "MyMoveComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"

AMyPawn::AMyPawn()
{
 	PrimaryActorTick.bCanEverTick = false;

	MoveSpeed = 600.f;
	YawSpeed = 1.f;
	PitchSpeed = 1.f;
	
	RootComp = CreateDefaultSubobject<UCapsuleComponent>(TEXT("RootCapsuleComponent"));
	SetRootComponent(RootComp);
	RootComp->SetCapsuleHalfHeight(90);
	RootComp->SetCapsuleRadius(25);

	SkeletalMeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMeshComponent"));
	SkeletalMeshComp->SetupAttachment(RootComp);

	MoveComponent = CreateDefaultSubobject<UMyMoveComponent>(TEXT("MoveComponent"));
	//에셋 가져오는방법 암기할것.
	//ConstructorHelpers::FObjectFinder<UType>
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(TEXT("/Game/Resources/Characters/Meshes/SKM_Quinn.SKM_Quinn"));
	if (MeshAsset.Succeeded()) {
		SkeletalMeshComp->SetSkeletalMesh(MeshAsset.Object);
		SkeletalMeshComp->SetWorldRotation(FRotator(0, -90, 0));
		SkeletalMeshComp->SetRelativeLocation(FVector(0, 0, -90));
		SkeletalMeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComp"));
	SpringArmComp->SetupAttachment(RootComp);
	SpringArmComp->TargetArmLength = 400.f;
	SpringArmComp->bUsePawnControlRotation = true;
	SpringArmComp->bInheritYaw = true;
	SpringArmComp->bInheritPitch = true;
	SpringArmComp->bDoCollisionTest = true;
	SpringArmComp->SetRelativeLocation(FVector(0, 0, 60));

	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComp"));
	CameraComp->SetupAttachment(SpringArmComp, USpringArmComponent::SocketName);
	CameraComp->bUsePawnControlRotation = false;

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
}

// Called when the game starts or when spawned
void AMyPawn::BeginPlay()
{
	Super::BeginPlay();
}





// Called to bind functionality to input
void AMyPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	check(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		if (AMyPlayerController* playerController = Cast<AMyPlayerController>(GetController())) {
			if (playerController->MoveAction) {
				EnhancedInput->BindAction(
					playerController->MoveAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Move
				);
				//complete시 이벤트가 fvector2d(0,0)을 반환하여 이동 정지를 알려줌.
				EnhancedInput->BindAction(
					playerController->MoveAction,
					ETriggerEvent::Completed,
					this,
					&AMyPawn::Move
				);
				EnhancedInput->BindAction(
					playerController->LookAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Look
				);
			}
		}
	}
}

void AMyPawn::Move(const FInputActionValue& value) {
	//Move는 값만 받아오고 저장함. 이동은 Tick에서.
	if (MoveComponent) {
		MoveComponent->SetMoveInput(value.Get<FVector2D>());
	}
	//MoveInput = value.Get<FVector2D>();
	GEngine->AddOnScreenDebugMessage(0, 1, FColor::White, FString::Printf(TEXT("Action Move called, : x:%f, y:%f"), MoveInput.X, MoveInput.Y));
}

void AMyPawn::Tick(float DeltaTime)
{
	//MoveComponent사용후 비활성화
	//값은 move에서 받고 실행은 Tick에서.
	Super::Tick(DeltaTime);
	//미입력 또는 0입력 시 return;
	if (!Controller || MoveInput.IsNearlyZero())
		return;

	//현재 컨트롤러(카메라)가 보는 방향중 Yaw값을 가져옴
	const FRotator ControlRot = Controller->GetControlRotation();
	const FRotator YawOnlyRot(0.f, ControlRot.Yaw, 0.f);

	//바라보는 방향을 기준으로 방향 단위벡터를 가져오는함수라고함, 각각 정면, 우측기준,
	const FVector Forward = FRotationMatrix(YawOnlyRot).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawOnlyRot).GetUnitAxis(EAxis::Y);

	//단위 벡터에 입력값을 곱함(-1,0,1)
	FVector MoveDirection =
		Forward * MoveInput.X +
		Right * MoveInput.Y;

	//안전장치, 0을 방지함.
	if (MoveDirection.IsNearlyZero())
		return;
	//이미 위의 GetUnitAxis 로 단위벡터를 얻었지만, 안전장치 한번더
	MoveDirection = MoveDirection.GetSafeNormal();

	////방향 벡터의 Yaw값으로 Pawn이 회전하도록 함, 액션게임에 어울리는방식?
	const FRotator TargetRotation = MoveDirection.Rotation();
	SetActorRotation(FRotator(0.f, TargetRotation.Yaw, 0.f));

	//방향*시간*속도를 곱해 실제 이번 프레임에 움직일 량을 계산하고, 현재 위치에 더함
	const FVector DeltaMove = MoveDirection * MoveSpeed * DeltaTime;
	const FVector NewLocation = GetActorLocation() + DeltaMove;

	//Pawn이 실제로 움직이는 부분.
	FHitResult Hit;
	SetActorLocation(NewLocation, false, &Hit);
}

void AMyPawn::Look(const FInputActionValue& value)
{
	const FVector2D LookValue = value.Get<FVector2D>();
	if (!Controller || LookValue.IsNearlyZero())
		return;
	GEngine->AddOnScreenDebugMessage(1, 1, FColor::White, FString::Printf(TEXT("Action Look called, : x:%f, y:%f"), LookValue.X, LookValue.Y));

	//컨트롤러의 Rotation은 플레이어가 바라보고 있는 방향
	FRotator ControlRot = Controller->GetControlRotation();

	//마우스 이동값을 더함
	ControlRot.Yaw += LookValue.X * YawSpeed;
	ControlRot.Pitch += LookValue.Y * PitchSpeed;

	// 상하 회전각도의 제한을 두려면 ClampAngle을 이용하여 제한한다.(값, 최소, 최대)
	ControlRot.Pitch = FMath::ClampAngle(
		ControlRot.Pitch + LookValue.Y * PitchSpeed,
		-80.f,
		80.f
	);
	
	//컨트롤러의 회전 = 스프링암 회전

	Controller->SetControlRotation(ControlRot);

	//컨트롤러와 동일한 회전값을 Pawn에게 Set
	//카메라 보는방향과 캐릭터 보는 방향이 같아짐.
	//슈터게임에 어울리는 방식
	///SetActorRotation(FRotator(0.f, ControlRot.Yaw, 0.f));
}