#pragma once

enum class ActionResult {
    Moved,
    HitByWall,
    OutOfBounds,
    NotEnoughEnergy,
    NotEnoughSpeed,
    MovementBlocked,
    Attacked,
    FactoryAttacked,
    FactoryDestroyed,
    Healed,
    TargetDestroyed,
    Skipped,
    AbilityUsed,
    AbilityBlocked,
    AbilityFailed,
    ItemUsed,
    InventoryEmpty,
    InvalidCommand,
    AbilityLearned,
    AbilityUpgraded,
    AbilityLimitReached
};