// Copyright Epic Games, Inc. All Rights Reserved.

#include "TPDonjonProcGameMode.h"
#include "TPDonjonProcCharacter.h"
#include "UObject/ConstructorHelpers.h"

ATPDonjonProcGameMode::ATPDonjonProcGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
