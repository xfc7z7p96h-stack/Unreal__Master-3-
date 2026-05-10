// Copyright Epic Games, Inc. All Rights Reserved.

#include "Unreal_HomeWorkGameMode.h"
#include "Unreal_HomeWorkCharacter.h"
#include "UObject/ConstructorHelpers.h"

AUnreal_HomeWorkGameMode::AUnreal_HomeWorkGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
