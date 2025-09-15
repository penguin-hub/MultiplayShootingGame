// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/GPQuit.h"

#include "GPMultiPlaySubsystem.h"
#include "Character/GP2Character.h"
#include "Components/Button.h"
#include "GameFramework/GameModeBase.h"


bool UGPQuit::Initialize()
{
	if(!Super::Initialize())
	{
		return false;
	}
	
	return true;
}

void UGPQuit::MenuSetup()
{
	AddToViewport();
	SetVisibility(ESlateVisibility::Visible);
	SetIsFocusable(true);

	UWorld* World = GetWorld();
	if(World)
	{
		PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
		if(PlayerController)
		{
			FInputModeGameAndUI InputModeData;
			InputModeData.SetWidgetToFocus(TakeWidget());
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(true);
		}
	}

	if(QuitButton && !QuitButton->OnClicked.IsBound())
	{
		QuitButton->OnClicked.AddDynamic(this, &UGPQuit::QuitButtonPressed);
	}

	UGameInstance* GameInstance = GetGameInstance();
	if(GameInstance)
	{
		GPMultiPlaySubsystem = GameInstance->GetSubsystem<UGPMultiPlaySubsystem>();
		if(GPMultiPlaySubsystem)
		{
			GPMultiPlaySubsystem->MultiPlayerOnDestroySessionComplete.AddDynamic(this, &UGPQuit::OnDestroySession);
		}
	}
	
}

void UGPQuit::OnDestroySession(bool bWasSuccesful)
{
	if(!bWasSuccesful)
	{
		QuitButton->SetIsEnabled(true);
		return;
	}
	UWorld* World = GetWorld();
	if(World)
	{
		AGameModeBase* GameModeBase = World->GetAuthGameMode<AGameModeBase>();
		if(GameModeBase) // Server
		{
			GameModeBase->ReturnToMainMenuHost();
		}
		else // Client
		{
			PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
			if(PlayerController)
			{
				PlayerController->ClientReturnToMainMenuWithTextReason(FText());
			}
		}
	}
}

void UGPQuit::MenuTearDown()
{
	RemoveFromParent();
	UWorld* World = GetWorld();
	if(World)
	{
		PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
		if(PlayerController)
		{
			FInputModeGameOnly InputModeData;
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(false);
		}
	}
	if(QuitButton && QuitButton->OnClicked.IsBound())
	{
		QuitButton->OnClicked.RemoveDynamic(this, &UGPQuit::QuitButtonPressed);
	}
	if(GPMultiPlaySubsystem && GPMultiPlaySubsystem->MultiPlayerOnDestroySessionComplete.IsBound())
	{
		GPMultiPlaySubsystem->MultiPlayerOnDestroySessionComplete.RemoveDynamic(this, &UGPQuit::OnDestroySession);
	}
}

// Quit Button 클릭 시에 실행
void UGPQuit::QuitButtonPressed()
{
	QuitButton->SetIsEnabled(false);

	UWorld* World = GetWorld();
	if(World)
	{
		PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
		if(PlayerController)
		{
			AGP2Character* GP2Character = Cast<AGP2Character>(PlayerController->GetPawn());
			if(GP2Character)
			{
				GP2Character->ServerQuitGame();
				GP2Character->OnQuitGame.AddDynamic(this, &UGPQuit::OnPlayerQuitGame);
			}
			else
			{
				QuitButton->SetIsEnabled(true);
			}
		}
	}
	
}

// Quit 하기 전에 해야 하는 작업 후에 델리게이트 BroadCast
// ElimTimerFinish 에서 BroadCast
void UGPQuit::OnPlayerQuitGame()
{
	if(GPMultiPlaySubsystem)
	{
		GPMultiPlaySubsystem->DestroySession();
		// Destroy Session 이 끝나면 델리게이트를 통해 OnDestroySession 함수가 발동될 것
	}
}
