// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InformTextWidget.generated.h"

class UTextBlock;
class UHorizontalBox;
/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API UInformTextWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void SetElimInformText(FString Kill, FString Death);

	UPROPERTY(meta=(BindWidget))
	UHorizontalBox* InformBox;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* InformText;
};
