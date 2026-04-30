// Fill out your copyright notice in the Description page of Project Settings.


#include "MyMoveComponent.h"

// Sets default values for this component's properties
UMyMoveComponent::UMyMoveComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
}

void UMyMoveComponent::BeginPlay()
{
	Super::BeginPlay();
	OwnerPawn = Cast<APawn>(GetOwner());
}

inline void UMyMoveComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (OwnerPawn == nullptr)
		return;
	AController* Controller = OwnerPawn->GetController();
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

	if (bOrientRotationToMovement) {
		const FRotator OwnerCurrentRot = OwnerPawn->GetActorRotation();
		//FVector.Rotation()으로 방향벡터를 FRotator로 변환이 됨, world기준 rotation값. 단위백터일때 가장 명확함.
		const FRotator TargetRot(0.f, MoveDirection.Rotation().Yaw, 0.f);

		const FRotator TargetRotation = FMath::RInterpTo(
			OwnerCurrentRot,
			TargetRot,
			DeltaTime,
			RotationSpeed
		);
		////방향 벡터의 Yaw값으로 Pawn이 회전하도록 함, 액션게임에 어울리는방식?
		//아래는 보간 사용하지않고 바로 움직이는 방식이었음.
		//const FRotator TargetRotation = MoveDirection.Rotation();
		OwnerPawn->SetActorRotation(FRotator(0.f, TargetRotation.Yaw, 0.f));
	}
	//방향*시간*속도를 곱해 실제 이번 프레임에 움직일 량을 계산하고, 현재 위치에 더함
	const FVector DeltaMove = MoveDirection * moveSpeed * DeltaTime;
	const FVector NewLocation = OwnerPawn->GetActorLocation() + DeltaMove;

	//Pawn이 실제로 움직이는 부분.
	FHitResult Hit;
	OwnerPawn->SetActorLocation(NewLocation, bSweep, &Hit);
}

void UMyMoveComponent::SetMoveInput(const FVector2D& InMoveInput)
{
	MoveInput = InMoveInput;
}

void UMyMoveComponent::ClearMoveInput()
{
	MoveInput = FVector2d::ZeroVector;
}


