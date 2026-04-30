// Fill out your copyright notice in the Description page of Project Settings.

#include "DroneMovementComponent.h"
#include "Components/PrimitiveComponent.h"

UDroneMovementComponent::UDroneMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

float UDroneMovementComponent::GetMaxSpeed() const
{
	return FMath::Max(MaxHorizontalSpeed, MaxRiseSpeed);
}

void UDroneMovementComponent::SetVerticalInput(float Value)
{
	ThrottleInput = FMath::Clamp(Value, -1.f, 1.f);
}

void UDroneMovementComponent::SetYawInput(float Value)
{
	YawInput = FMath::Clamp(Value, -1.f, 1.f);
}

void UDroneMovementComponent::SetPitchInput(float Value)
{
	PitchInput = FMath::Clamp(Value, -1.f, 1.f);
}

void UDroneMovementComponent::SetRollInput(float Value)
{
	RollInput = FMath::Clamp(Value, -1.f, 1.f);
}

void UDroneMovementComponent::SetHoverEnabled(bool bEnabled)
{
	bHoverEnabled = bEnabled;

	if (UpdatedComponent)
	{
		HoverTargetZ = UpdatedComponent->GetComponentLocation().Z;
	}
}

bool UDroneMovementComponent::CanUseFlightControl() const
{
	// 바닥에서는 상승 입력이 있을 때만 비행 조작 허용
	return !bIsGrounded || ThrottleInput > KINDA_SMALL_NUMBER;
}

void UDroneMovementComponent::TickComponent(
	float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!PawnOwner || !UpdatedComponent)
	{
		return;
	}

	UpdateGroundState();

	if (!CanUseFlightControl())
	{
		ResetFlightControl(DeltaTime);
	}
	else
	{
		UpdateYaw(DeltaTime);
		UpdateTilt(DeltaTime);
		UpdateHorizontalMovement(DeltaTime);
	}

	UpdateVerticalMovement(DeltaTime);
	ApplyMovement(DeltaTime);
	UpdateGroundState();
}

void UDroneMovementComponent::UpdateGroundState()
{
	if (!UpdatedComponent || !GetWorld())
	{
		bIsGrounded = false;
		return;
	}

	const FVector Start = UpdatedComponent->GetComponentLocation();
	const FVector End = Start - FVector(0.f, 0.f, GroundCheckDistance);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(PawnOwner);

	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECC_Visibility,
		Params
	);

	bIsGrounded = false;

	if (bHit && Hit.bBlockingHit)
	{
		const float Dist = (Start.Z - Hit.ImpactPoint.Z);
		if (Dist <= GroundCheckDistance + GroundStickTolerance)
		{
			bIsGrounded = true;
		}
	}

	// 착지 중 아래 방향 속도 제거
	if (bIsGrounded && VerticalSpeed < 0.f)
	{
		VerticalSpeed = 0.f;
	}
}

void UDroneMovementComponent::UpdateYaw(float DeltaTime)
{
	if (!UpdatedComponent)
	{
		return;
	}

	const float YawDelta = YawInput * MaxYawRate * DeltaTime;
	if (FMath::IsNearlyZero(YawDelta))
	{
		return;
	}

	const FRotator CurrentRot = UpdatedComponent->GetComponentRotation();
	const FRotator NewRot(
		0.f,
		CurrentRot.Yaw + YawDelta,
		0.f
	);

	UpdatedComponent->SetWorldRotation(NewRot);
}

void UDroneMovementComponent::UpdateTilt(float DeltaTime)
{
	TargetPitchAngle = PitchInput * MaxPitchAngle;
	TargetRollAngle = RollInput * MaxRollAngle;

	CurrentPitchAngle = FMath::FInterpTo(
		CurrentPitchAngle,
		TargetPitchAngle,
		DeltaTime,
		PitchInterpSpeed
	);

	CurrentRollAngle = FMath::FInterpTo(
		CurrentRollAngle,
		TargetRollAngle,
		DeltaTime,
		RollInterpSpeed
	);
	const FRotator CurrentRot = UpdatedComponent->GetComponentRotation();
	const FRotator NewRot(
		-CurrentPitchAngle,
		CurrentRot.Yaw,
		CurrentRollAngle
	);

	UpdatedComponent->SetWorldRotation(NewRot);

}

void UDroneMovementComponent::UpdateHorizontalMovement(float DeltaTime)
{
	if (!UpdatedComponent)
	{
		return;
	}

	const FVector Forward = UpdatedComponent->GetForwardVector();
	const FVector Right = UpdatedComponent->GetRightVector();

	const float ForwardRatio = MaxPitchAngle > 0.f ? (CurrentPitchAngle / MaxPitchAngle) : 0.f;
	const float RightRatio = MaxRollAngle > 0.f ? (CurrentRollAngle / MaxRollAngle) : 0.f;

	FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.f);

	// Pitch -> 전후 이동
	// Roll  -> 좌우 이동
	const FVector Accel =
		Forward * (ForwardRatio * HorizontalAccel) +
		Right * (RightRatio * HorizontalAccel);

	HorizontalVelocity += Accel * DeltaTime;

	// 입력이 거의 없으면 감속
	if (FMath::IsNearlyZero(PitchInput, 0.05f) && FMath::IsNearlyZero(RollInput, 0.05f))
	{
		HorizontalVelocity = FMath::VInterpConstantTo(
			HorizontalVelocity,
			FVector::ZeroVector,
			DeltaTime,
			HorizontalDecel
		);
	}

	HorizontalVelocity = HorizontalVelocity.GetClampedToMaxSize(MaxHorizontalSpeed);

	Velocity.X = HorizontalVelocity.X;
	Velocity.Y = HorizontalVelocity.Y;
}

void UDroneMovementComponent::UpdateVerticalMovement(float DeltaTime)
{
	if (!UpdatedComponent)
	{
		return;
	}

	const float CurrentZ = UpdatedComponent->GetComponentLocation().Z;

	// 바닥에 닿아 있고 상승 입력이 없다면 아래로 내려갈 수 없음
	if (bIsGrounded && ThrottleInput <= KINDA_SMALL_NUMBER)
	{
		VerticalSpeed = 0.f;

		if (bHoverEnabled)
		{
			HoverTargetZ = CurrentZ;
		}

		Velocity.Z = 0.f;
		return;
	}

	if (bHoverEnabled)
	{
		if (!FMath::IsNearlyZero(ThrottleInput, 0.05f))
		{
			// 조종 중
			VerticalSpeed += ThrottleInput * VerticalAccel * DeltaTime;
			VerticalSpeed = FMath::Clamp(VerticalSpeed, -MaxFallSpeed, MaxRiseSpeed);

			// 입력을 놓았을 때 그 위치를 유지하도록 현재 고도를 계속 따라감
			HoverTargetZ = CurrentZ;
		}
		else
		{
			// 고도 유지
			const float HeightError = HoverTargetZ - CurrentZ;
			const float TargetVerticalSpeed = HeightError * HoverStrength;

			VerticalSpeed = FMath::FInterpTo(
				VerticalSpeed,
				TargetVerticalSpeed,
				DeltaTime,
				HoverDampingInterp
			);

			VerticalSpeed = FMath::Clamp(VerticalSpeed, -MaxFallSpeed, MaxRiseSpeed);
		}
	}
	else
	{
		// 일반 모드: 상승/하강 + 중력
		VerticalSpeed += ThrottleInput * VerticalAccel * DeltaTime;
		VerticalSpeed -= Gravity * DeltaTime;
		VerticalSpeed = FMath::Clamp(VerticalSpeed, -MaxFallSpeed, MaxRiseSpeed);
	}

	Velocity.Z = VerticalSpeed;
}

void UDroneMovementComponent::ApplyMovement(float DeltaTime)
{
	if (!UpdatedComponent)
	{
		return;
	}

	const FVector Delta = Velocity * DeltaTime;
	if (Delta.IsNearlyZero())
	{
		return;
	}

	FHitResult Hit;
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);

	if (Hit.IsValidBlockingHit())
	{
		SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit);

		// 바닥 충돌이면 수직 하강 속도 제거
		if (Hit.Normal.Z > 0.6f && VerticalSpeed < 0.f)
		{
			VerticalSpeed = 0.f;
			Velocity.Z = 0.f;
		}
	}
}

void UDroneMovementComponent::ResetFlightControl(float DeltaTime)
{
	YawInput = 0.f;
	PitchInput = 0.f;
	RollInput = 0.f;

	CurrentPitchAngle = FMath::FInterpTo(
		CurrentPitchAngle, 0.f, DeltaTime, PitchInterpSpeed);

	CurrentRollAngle = FMath::FInterpTo(
		CurrentRollAngle, 0.f, DeltaTime, RollInterpSpeed);

	FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.f);

	HorizontalVelocity = FMath::VInterpConstantTo(
		HorizontalVelocity,
		FVector::ZeroVector,
		DeltaTime,
		HorizontalDecel
	);

	Velocity.X = HorizontalVelocity.X;
	Velocity.Y = HorizontalVelocity.Y;


	//pitch roll 초기화
	const FRotator CurrentRot = UpdatedComponent->GetComponentRotation();
	const FRotator NewRot(
		0.f,
		CurrentRot.Yaw,
		0.f
	);
	UpdatedComponent->SetWorldRotation(NewRot);
}