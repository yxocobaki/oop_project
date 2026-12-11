#pragma once

enum class PlayerActionType {
    Invalid,
    Move,
    Skip,
    Quit,
    UseAbility,
    UseItem,
    SwitchDisplay,
    LearnAbility,
    UpgradeAbility,
    SaveGame,
    LoadGame
};