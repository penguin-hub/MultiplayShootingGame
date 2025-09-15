// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/InformTextWidget.h"
#include "Components/TextBlock.h"

void UInformTextWidget::SetElimInformText(FString Kill, FString Death)
{
	FString ElimInformText = FString::Printf(TEXT("%s elimmed %s!"), *Kill, *Death);
	if(InformText)
	{
		InformText->SetText(FText::FromString(ElimInformText));
	}
}
