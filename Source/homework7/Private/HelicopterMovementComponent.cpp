// Fill out your copyright notice in the Description page of Project Settings.


#include "HelicopterMovementComponent.h"
#include "DroneMovementComponent.h"

UHelicopterMovementComponent::UHelicopterMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHelicopterMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerPawn = Cast<APawn>(GetOwner());

	if (!UpdatedComponent && OwnerPawn)
	{
		SetUpdatedComponent(Cast<UPrimitiveComponent>(OwnerPawn->GetRootComponent()));
	}

	if (!GravityDirection.IsNearlyZero())
	{
		GravityDirection = GravityDirection.GetSafeNormal();
	}
	else
	{
		GravityDirection = FVector(0.f, 0.f, -1.f);
	}
}

#pragma region INPUT


void UHelicopterMovementComponent::SetVerticalInput(float value)
{
	VerticalInput = value;
}

void UHelicopterMovementComponent::SetPitchInput(float value)
{
	MoveInput = FVector2D{ MoveInput.X, value };
}

void UHelicopterMovementComponent::SetRollInput(float value)
{
	MoveInput = FVector2D{ value, MoveInput.Y };
}


void UHelicopterMovementComponent::SetYawInput(float value)
{
	YawInput = value;
}

#pragma endregion

void UHelicopterMovementComponent::TickComponent(
	float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction
)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (ShouldSkipUpdate(DeltaTime))
	{
		return;
	}

	if (!OwnerPawn || !UpdatedComponent)
	{
		return;
	}

	UpdateGravityDirection();

	const FVector DesiredMoveDirection = ComputeMoveDirection();

	UpdateLinearVelocity(DesiredMoveDirection, DeltaTime);
	ApplyArtificialGravity(DeltaTime);
	ApplyYawRotation(DeltaTime);
	AlignToGravity(DeltaTime);
	ApplyMovement(DeltaTime);
}

void UHelicopterMovementComponent::UpdateGravityDirection()
{
	// 최소 구현: 고정 중력 방향 사용
	if (GravityDirection.IsNearlyZero())
	{
		GravityDirection = FVector(0.f, 0.f, -1.f);
	}

	GravityDirection = GravityDirection.GetSafeNormal();
}

FVector UHelicopterMovementComponent::GetGravityUpVector() const
{
	return -GravityDirection;
}

FVector UHelicopterMovementComponent::ComputeMoveDirection() const
{
	if (!OwnerPawn)
	{
		return FVector::ZeroVector;
	}

	FRotator BasisRot = OwnerPawn->GetActorRotation();

	if (bUseCameraRelativeMovement)
	{
		if (const AController* Controller = GetController())
		{
			BasisRot = Controller->GetControlRotation();
		}
	}

	const FVector UpVector = GetGravityUpVector();

	// 카메라/기체 기준 forward를 중력 평면에 투영
	FVector Forward = FRotationMatrix(BasisRot).GetUnitAxis(EAxis::X);
	Forward = FVector::VectorPlaneProject(Forward, GravityDirection).GetSafeNormal();

	if (Forward.IsNearlyZero())
	{
		Forward = FVector::CrossProduct(FVector::RightVector, UpVector).GetSafeNormal();
	}

	FVector Right = FVector::CrossProduct(UpVector, Forward).GetSafeNormal();

	FVector DesiredMoveDirection =
		Forward * MoveInput.Y +
		Right * MoveInput.X;

	return DesiredMoveDirection.GetSafeNormal();
}

void UHelicopterMovementComponent::UpdateLinearVelocity(const FVector& DesiredMoveDirection, float DeltaTime)
{
	const FVector UpVector = GetGravityUpVector();

	// 현재 속도를 수평/수직 성분으로 분리
	const FVector VerticalVelocity = FVector::DotProduct(CurrentVelocity, UpVector) * UpVector;
	FVector HorizontalVelocity = CurrentVelocity - VerticalVelocity;

	// 수평 이동
	const FVector DesiredHorizontalVelocity = DesiredMoveDirection * MaxMoveSpeed;

	if (!DesiredMoveDirection.IsNearlyZero())
	{
		HorizontalVelocity = FMath::VInterpConstantTo(
			HorizontalVelocity,
			DesiredHorizontalVelocity,
			DeltaTime,
			MoveAcceleration
		);
	}
	else
	{
		HorizontalVelocity = FMath::VInterpConstantTo(
			HorizontalVelocity,
			FVector::ZeroVector,
			DeltaTime,
			MoveDeceleration
		);
	}
	if(VerticalInput==1)
	{
		VerticalInput = 1;
	}

	// 수직 이동
	float CurrentUpSpeed = FVector::DotProduct(CurrentVelocity, UpVector);
	const float DesiredUpSpeed = VerticalInput * MaxVerticalSpeed;
	const float VerticalInterpSpeed = (FMath::Abs(VerticalInput) > KINDA_SMALL_NUMBER)
		? VerticalAcceleration
		: VerticalDeceleration;

	CurrentUpSpeed = FMath::FInterpConstantTo(
		CurrentUpSpeed,
		DesiredUpSpeed,
		DeltaTime,
		VerticalInterpSpeed
	);

	CurrentVelocity = HorizontalVelocity + UpVector * CurrentUpSpeed;
}

void UHelicopterMovementComponent::ApplyArtificialGravity(float DeltaTime)
{
	// 최소 구현:
	// 수직 입력이 없을 때만 중력으로 아래쪽으로 당김
	if (FMath::Abs(VerticalInput) <= KINDA_SMALL_NUMBER)
	{
		CurrentVelocity += GravityDirection * GravityStrength * DeltaTime;
		GEngine->AddOnScreenDebugMessage(10, 1, FColor::White, FString::Printf(TEXT("CurrentVelocity : %f, %f, %f"), CurrentVelocity.X, CurrentVelocity.Y, CurrentVelocity.Z));
	}
}

void UHelicopterMovementComponent::ApplyYawRotation(float DeltaTime)
{
	if (!OwnerPawn || FMath::Abs(YawInput) <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const FVector UpVector = GetGravityUpVector();
	const float YawDeltaDegrees = YawInput * YawRotationSpeed * DeltaTime;

	const FQuat DeltaQuat(UpVector, FMath::DegreesToRadians(YawDeltaDegrees));
	const FQuat NewQuat = DeltaQuat * OwnerPawn->GetActorQuat();

	OwnerPawn->SetActorRotation(NewQuat);
}

void UHelicopterMovementComponent::AlignToGravity(float DeltaTime)
{
	if (!OwnerPawn || !bAlignToGravity)
	{
		return;
	}

	const FVector DesiredUp = GetGravityUpVector();
	const FVector CurrentForward = OwnerPawn->GetActorForwardVector();

	// 현재 forward를 새로운 up 평면에 투영하여 뒤집힘 방지
	FVector ProjectedForward = FVector::VectorPlaneProject(CurrentForward, DesiredUp).GetSafeNormal();
	if (ProjectedForward.IsNearlyZero())
	{
		ProjectedForward = FVector::VectorPlaneProject(OwnerPawn->GetActorRightVector(), DesiredUp).GetSafeNormal();
	}

	const auto TargetMatrix = FRotationMatrix::MakeFromXZ(ProjectedForward, DesiredUp);
	const FQuat CurrentQuat = OwnerPawn->GetActorQuat();
	const FQuat TargetQuat(TargetMatrix);

	const FQuat NewQuat = FQuat::Slerp(
		CurrentQuat,
		TargetQuat,
		FMath::Clamp(GravityAlignSpeed * DeltaTime, 0.f, 1.f)
	).GetNormalized();

	OwnerPawn->SetActorRotation(NewQuat);
}

void UHelicopterMovementComponent::ApplyMovement(float DeltaTime)
{
	if (!UpdatedComponent)
	{
		return;
	}

	const FVector Delta = CurrentVelocity * DeltaTime;
	if (Delta.IsNearlyZero())
	{
		return;
	}

	FHitResult Hit;
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);

	if (Hit.IsValidBlockingHit())
	{
		SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit, true);
	}
}