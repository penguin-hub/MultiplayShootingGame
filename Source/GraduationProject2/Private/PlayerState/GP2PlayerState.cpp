// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerState/GP2PlayerState.h"

#include "GP2PlayerController.h"
#include "Character/GP2Character.h"
#include "Net/UnrealNetwork.h"

//Client
void AGP2PlayerState::OnRep_Score()
{
	Super::OnRep_Score();

	GP2Character = GP2Character == nullptr ? Cast<AGP2Character>(GetPawn()) : GP2Character;
	if(GP2Character)
	{
		GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;
		if(GP2PlayerController)
		{
			GP2PlayerController->SetHUDScore(GetScore());
		}
	}
	
}

//Server
void AGP2PlayerState::AddScore(float forAddScore)
{
	SetScore(GetScore() + forAddScore);

	GP2Character = GP2Character == nullptr ? Cast<AGP2Character>(GetPawn()) : GP2Character;
	if(GP2Character)
	{
		GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;
		if(GP2PlayerController)
		{
			GP2PlayerController->SetHUDScore(GetScore());
		}
	}
}

void AGP2PlayerState::AddDeath(int32 DeathAmount)
{
	Death += DeathAmount; // Replicated

	GP2Character = GP2Character == nullptr ? Cast<AGP2Character>(GetPawn()) : GP2Character;
	if(GP2Character)
	{
		GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;
		if(GP2PlayerController)
		{
			GP2PlayerController->SetHUDDeath(Death);
		}
	}
}

void AGP2PlayerState::OnRep_Death()
{
	GP2Character = GP2Character == nullptr ? Cast<AGP2Character>(GetPawn()) : GP2Character;
	if(GP2Character)
	{
		GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;
		if(GP2PlayerController)
		{
			GP2PlayerController->SetHUDDeath(Death);
		}
	}
}

void AGP2PlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGP2PlayerState, Death);
}
