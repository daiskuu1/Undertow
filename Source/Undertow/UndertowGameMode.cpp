#include "UndertowGameMode.h"
#include "UndertowCharacter.h"

AUndertowGameMode::AUndertowGameMode()
{
	DefaultPawnClass = AUndertowCharacter::StaticClass();
}
