# AzerothCore Challenge Modes
Challenge Modes Module for AzerothCore

This module adds the following challenge modes:

- **Hardcore** - Players gain one extra life every ten levels. On death, if at least one life is available, it is
  decremented and the character can return through the normal resurrection flow; otherwise death is permanent.
  Hardcore characters also gain one bonus talent point at level 10 and every three levels afterwards.
- **Semi-Hardcore** - Players who die lose all worn equipment and carried gold.
- **Self Crafted** - Players can only wear equipment that they have crafted.
- **Crafted Equipment Only** - Players can only wear armor and weapons crafted by a player, whether themselves or another player. Their starting equipment is allowed. Unlike **Self Crafted**, the crafter does not have to be the character wearing the item.
- **Item Quality Level** - Players can only wear equipment that is of Normal or Poor quality
- **Slow XP Gain** - Players receive 0.5x the normal amount of XP.
- **Very Slow XP Gain** - Players receive 0.25x the normal amount of XP.
- **Quest XP Only** - Players can receive XP only from quests
- **Iron Man Mode** - Enforces the [Iron Man Ruleset](https://wowchallenges.com/challangeinfo/iron-man/)
- **Survival** - Applies the `mod-hunger-thirst` survival parameters to the character: hunger, thirst, cold and heat

Challenges can be activated per-character by interacting with the Shrine of Challenge added near the graveyard of each starting area.
Challenges can only be enabled on characters at level 1 (or level 55 for Death Knights).

## Hunger & Thirst compatibility

The **Survival** option is the bridge to [`mod-hunger-thirst`](https://github.com/Phanty78/mod-hunger-thirst). It opts one character into that module and removes its state and auras from characters that did not opt in.

Hunger, thirst, cold and heat remain owned by `mod-hunger-thirst` and follow its configuration:

- `HungerThirst.Mode = survival` enables the hunger/thirst alerts and effects;
- `HungerThirst.ExposureEnable = 1` enables cold and heat;
- cold zones, hot zones, campfires and multipliers stay in `mod_hunger_thirst.conf`;
- the bridge reuses the module's state and persistence, so no aura or state row is duplicated.

Without `mod-hunger-thirst`, the Survival option is inert. Disable it with `SurvivalChallenge.Enable = 0`.

Multiple challenges can be activated on a single character as long as they do not conflict, such as Hardcore and Semi-Hardcore.

Rewards for reaching level thresholds for each challenge can be added using the Config file, and can include:
- Items
- Titles
- Talent Points
- Increased XP Rate

Please note that this module uses Player Settings to store enabled challenges and the Hardcore extra-life counter, so
please ensure EnablePlayerSettings is set to 1 in your worldserver.conf. The counter starts at 0, becomes 1 at level
10 and gains one per 10-level tier. Any available life can be spent, so the first save is possible at level 10. When
the counter reaches 0, the next tier grants a new life.

Hardcore bonus talent points are granted at level 10 and then every three levels (13, 16, 19, ...). They can be
tuned or disabled with `Hardcore.ExtraTalentPoints.Enable` and `Hardcore.ExtraTalentPoints.Interval` in
`challenge_modes.conf`. Disabling the option keeps points already earned and does not catch up missed tiers when it
is enabled again. Death Knights who activate Hardcore at level 55 only earn points for milestones reached after
activation.
