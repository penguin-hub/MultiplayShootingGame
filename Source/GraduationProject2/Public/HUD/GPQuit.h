// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GPQuit.generated.h"

class AGP2PlayerController;
class UGPMultiPlaySubsystem;
class UButton;
/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API UGPQuit : public UUserWidget
{
	GENERATED_BODY()

public:
	void MenuSetup();
	void MenuTearDown();
protected:
	virtual bool Initialize() override;
	// GPMultiPlaySubsystem 의 FMultiPlayerOnDestroySessionComplete 델리게이트에 바인드 위한 함수
	UFUNCTION()
	void OnDestroySession(bool bWasSuccesful);
private:
	UPROPERTY(meta=(BindWidget))
	UButton* QuitButton;
	// QuitButton 에 바인딩 하기 위한 함수
	UFUNCTION()
	void QuitButtonPressed();

	// 캐릭터의 FOnQuitGame 델리게이트에 바인딩 하기 위한 함수
	UFUNCTION()
	void OnPlayerQuitGame();

	UPROPERTY()
	UGPMultiPlaySubsystem* GPMultiPlaySubsystem;
	UPROPERTY()
	APlayerController* PlayerController;
};
