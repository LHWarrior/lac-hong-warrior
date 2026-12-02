#pragma once
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
inline bool TVInteractionPressed(APlayerController* PC){return PC && !PC->IsPaused() && (PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top));}
