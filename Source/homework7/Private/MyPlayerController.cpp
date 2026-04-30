// Fill out your copyright notice in the Description page of Project Settings.

#include "MyPlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "EnhancedInputSubsystems.h"

AMyPlayerController::AMyPlayerController():
	InputMappingContext(nullptr),
	MoveAction(nullptr),
	LookAction(nullptr)
{

}

void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (ULocalPlayer* localPlayer = GetLocalPlayer()) 
	{
		if (UEnhancedInputLocalPlayerSubsystem* subSystem =
			localPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()) 
		{
			if (InputMappingContext)
			{
				subSystem->AddMappingContext(InputMappingContext, 0);
			}
		}
	}

}
