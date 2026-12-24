#include "Net/SocietyGameState.h"
#include "Net/UnrealNetwork.h"

ASocietyGameState::ASocietyGameState()
{
	bReplicates = true;
}

void ASocietyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ASocietyGameState, RulesetVersion);
	DOREPLIFETIME(ASocietyGameState, RulesetHash);
	DOREPLIFETIME(ASocietyGameState, CurrentTurn);
	DOREPLIFETIME(ASocietyGameState, AuthoritativeRevision);
	DOREPLIFETIME(ASocietyGameState, TurnMode);
	DOREPLIFETIME(ASocietyGameState, TurnTimerRemaining);
	DOREPLIFETIME(ASocietyGameState, PlayerSummaries);
}

void ASocietyGameState::OnRep_MatchMeta()
{
	OnMatchSummaryUpdated.Broadcast();
}
