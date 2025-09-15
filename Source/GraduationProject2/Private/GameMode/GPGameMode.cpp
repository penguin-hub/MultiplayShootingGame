// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/GPGameMode.h"

#include "GP2PlayerController.h"
#include "Character/GP2Character.h"
#include "GameFramework/PlayerStart.h"
#include "GameState/GPGameState.h"
#include "Kismet/GameplayStatics.h"
#include "PlayerState/GP2PlayerState.h"

namespace MatchState
{
	const FName Cooldown = FName("Cooldown");
}

AGPGameMode::AGPGameMode()
{
	//game mode stay in waiting to start
	bDelayedStart = true;
}

void AGPGameMode::BeginPlay()
{
	Super::BeginPlay();
	
	
	LevelStartingTime = GetWorld()->GetTimeSeconds();
	
}

//오버라이드한 한 함수, MatchState 바뀔 때 실행
void AGPGameMode::OnMatchStateSet()
{
	Super::OnMatchStateSet();
	
	
	//플레이어들에게 매치 스테이트 말해줘야 한다.
	// 게임의 모든 플레이어 컨트롤러 루프
	for(FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGP2PlayerController* GP2Player = Cast<AGP2PlayerController>(*It);
		if(GP2Player)
		{
			
			GP2Player->OnMatchStateSet(MatchState);
		}
	}
	
}

void AGPGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if(MatchState == MatchState::WaitingToStart)
	{
		// WarmupTime 만큼 지난 후에 0이 된다. 그 후에 StartMatch
		CountdownTime = WarmupTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if(CountdownTime <= 0.f)
		{
			StartMatch();
		}
	}
	else if(MatchState == MatchState::InProgress)
	{
		CountdownTime = WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if(CountdownTime <= 0.f)
		{
			SetMatchState(MatchState::Cooldown);
		}
	}
	else if(MatchState == MatchState::Cooldown)
	{
		CountdownTime = CooldownTime + WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if(CountdownTime <= 0.f)
		{
			RestartGame();
		}
	}
}

void AGPGameMode::PlayerEliminated(AGP2Character* ElimmedCharacter, AGP2PlayerController* VictimController,
                                   AGP2PlayerController* AttackerController)
{

	AGP2PlayerState* AttackerPlayerState = AttackerController ? Cast<AGP2PlayerState>(AttackerController->PlayerState) : nullptr;
	AGP2PlayerState* VictimPlayerState = VictimController ? Cast<AGP2PlayerState>(VictimController->PlayerState) : nullptr;
	AGPGameState* GPGameState = GetGameState<AGPGameState>();
	if(AttackerPlayerState && AttackerPlayerState != VictimPlayerState && GPGameState)
	{
		TArray<AGP2PlayerState*> PlayersCurrentLead;
		for(auto LeadPlayer : GPGameState->TopScoringPlayers)
		{
			PlayersCurrentLead.Add(LeadPlayer);
		}
		
		AttackerPlayerState->AddScore(1.f);
		GPGameState->UpdateTopScore(AttackerPlayerState);
		if(GPGameState->TopScoringPlayers.Contains(AttackerPlayerState))
		{
			AGP2Character* Leader = Cast<AGP2Character>(AttackerPlayerState->GetPawn());
			if(Leader)
			{
				Leader->MulticastLeader();
			}
		}

		for(int i = 0; i < PlayersCurrentLead.Num(); i++)
		{
			if(!GPGameState->TopScoringPlayers.Contains(PlayersCurrentLead[i]))
			{
				AGP2Character* NotLeader = Cast<AGP2Character>(PlayersCurrentLead[i]->GetPawn());
				if(NotLeader)
				{
					NotLeader->MulticastNotLeader();
				}
			}
		}
		
	}
	if(VictimPlayerState)
	{
		VictimPlayerState->AddDeath(1);
	}
	
	if(ElimmedCharacter)
	{
		ElimmedCharacter->Elim(false);
	}

	for(FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGP2PlayerController* GP2PlayerController = Cast<AGP2PlayerController>(*It);
		if(GP2PlayerController && AttackerPlayerState && VictimPlayerState)
		{
			GP2PlayerController->BroadcastElim(AttackerPlayerState, VictimPlayerState);
		}
		
	}
}

//캐릭터의 ElimTimerFinish 에서 실행
void AGPGameMode::RequestRespawn(ACharacter* ElimmedCharacter, AController* ElimmedController)
{

	if(ElimmedCharacter)
	{
		ElimmedCharacter->Reset(); //컨트롤러와 Detach
		ElimmedCharacter->Destroy();
	}
	if(ElimmedController)
	{
		//PlayerStarts 중에 랜덤으로 하나를 정하여 리스폰
		TArray<AActor*> PlayerStarts;
		UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), PlayerStarts);
		int32 Selection = FMath::RandRange(0, PlayerStarts.Num() - 1);
		RestartPlayerAtPlayerStart(ElimmedController, PlayerStarts[Selection]);
	}
}

void AGPGameMode::PlayerQuitGame(AGP2PlayerState* QuitPlayer)
{
	if(QuitPlayer)
	{
		// Quit 플레이어가 TopScore 이라면 명단에서 제외
		AGPGameState* GPGameState = GetGameState<AGPGameState>();
		if(GPGameState && GPGameState->TopScoringPlayers.Contains(QuitPlayer))
		{
			GPGameState->TopScoringPlayers.Remove(QuitPlayer);
		}
		AGP2Character* QuitCharacter = Cast<AGP2Character>(QuitPlayer->GetPawn());
		if(QuitCharacter)
		{
			// Quit 하여 Elim
			QuitCharacter->Elim(true);
		}
	}
	
	
}


