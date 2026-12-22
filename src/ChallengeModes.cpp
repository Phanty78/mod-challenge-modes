/*
 * Copyright (C) 2016+ AzerothCore <www.azerothcore.org>, released under GNU AGPL v3 license: https://github.com/azerothcore/azerothcore-wotlk/blob/master/LICENSE-AGPL3
 */

#include "ChallengeModes.h"
#include "AccountMgr.h"
#include "CommandScript.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "GameTime.h"
#include "ObjectMgr.h"
#include "StringFormat.h"
#include "WorldSession.h"
#include "WorldSessionMgr.h"
#include <mutex>
#include <unordered_map>

// Public API of mod-hunger-thirst. Its header is not on this module's include
// path, so the two entry points used by the bridge are declared here instead.
namespace HungerThirst
{
    bool LoadState(Player* player);
    void RemoveState(Player* player);
}

ChallengeModes* ChallengeModes::instance()
{
    static ChallengeModes instance;
    return &instance;
}

bool ChallengeModes::challengeEnabledForPlayer(ChallengeModeSettings setting, Player* player) const
{
    if (!enabled() || !challengeEnabled(setting))
    {
        return false;
    }

    // Playerbots run headless sessions: no challenge may apply to them, so
    // their deaths and gear must follow the baseline rules only.
    WorldSession* session = player->GetSession();
    if (!session || session->IsHeadless())
    {
        return false;
    }

    return player->GetPlayerSetting("mod-challenge-modes", setting).value;
}

bool ChallengeModes::challengeEnabled(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return hardcoreEnable;
        case SETTING_SEMI_HARDCORE:
            return semiHardcoreEnable;
        case SETTING_SELF_CRAFTED:
            return selfCraftedEnable;
        case SETTING_ITEM_QUALITY_LEVEL:
            return itemQualityLevelEnable;
        case SETTING_SLOW_XP_GAIN:
            return slowXpGainEnable;
        case SETTING_VERY_SLOW_XP_GAIN:
            return verySlowXpGainEnable;
        case SETTING_QUEST_XP_ONLY:
            return questXpOnlyEnable;
        case SETTING_IRON_MAN:
            return ironManEnable;
        case SETTING_CRAFTED_EQUIPMENT_ONLY:
            return craftedEquipmentOnlyEnable;
        case SETTING_SURVIVAL:
            return survivalEnable;
        case HARDCORE_DEAD:
            return true;
    }
    return false;
}

uint32 ChallengeModes::getDisableLevel(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return hardcoreDisableLevel;
        case SETTING_SEMI_HARDCORE:
            return semiHardcoreDisableLevel;
        case SETTING_SELF_CRAFTED:
            return selfCraftedDisableLevel;
        case SETTING_ITEM_QUALITY_LEVEL:
            return itemQualityLevelDisableLevel;
        case SETTING_SLOW_XP_GAIN:
            return slowXpGainDisableLevel;
        case SETTING_VERY_SLOW_XP_GAIN:
            return verySlowXpGainDisableLevel;
        case SETTING_QUEST_XP_ONLY:
            return questXpOnlyDisableLevel;
        case SETTING_IRON_MAN:
            return ironManDisableLevel;
        case SETTING_CRAFTED_EQUIPMENT_ONLY:
            return craftedEquipmentOnlyDisableLevel;
        case SETTING_SURVIVAL:
            return 0;
        case HARDCORE_DEAD:
            break;
    }
    return 0;
}

float ChallengeModes::getXpBonusForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return hardcoreXpBonus;
        case SETTING_SEMI_HARDCORE:
            return semiHardcoreXpBonus;
        case SETTING_SELF_CRAFTED:
            return selfCraftedXpBonus;
        case SETTING_ITEM_QUALITY_LEVEL:
            return itemQualityLevelXpBonus;
        case SETTING_SLOW_XP_GAIN:
            return slowXpGainBonus;
        case SETTING_VERY_SLOW_XP_GAIN:
            return verySlowXpGainBonus;
        case SETTING_QUEST_XP_ONLY:
            return questXpOnlyXpBonus;
        case SETTING_IRON_MAN:
            return ironManXpBonus;
        case SETTING_CRAFTED_EQUIPMENT_ONLY:
            return craftedEquipmentOnlyXpBonus;
        case SETTING_SURVIVAL:
            return 1.0f;
        case HARDCORE_DEAD:
            break;
    }
    return 1;
}

const std::unordered_map<uint8, uint32> *ChallengeModes::getTitleMapForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return &hardcoreTitleRewards;
        case SETTING_SEMI_HARDCORE:
            return &semiHardcoreTitleRewards;
        case SETTING_SELF_CRAFTED:
            return &selfCraftedTitleRewards;
        case SETTING_ITEM_QUALITY_LEVEL:
            return &itemQualityLevelTitleRewards;
        case SETTING_SLOW_XP_GAIN:
            return &slowXpGainTitleRewards;
        case SETTING_VERY_SLOW_XP_GAIN:
            return &verySlowXpGainTitleRewards;
        case SETTING_QUEST_XP_ONLY:
            return &questXpOnlyTitleRewards;
        case SETTING_IRON_MAN:
            return &ironManTitleRewards;
        case SETTING_CRAFTED_EQUIPMENT_ONLY:
            return &craftedEquipmentOnlyTitleRewards;
        case SETTING_SURVIVAL:
            return nullptr;
        case HARDCORE_DEAD:
            break;
    }
    return {};
}

const std::unordered_map<uint8, uint32> *ChallengeModes::getTalentMapForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return &hardcoreTalentRewards;
        case SETTING_SEMI_HARDCORE:
            return &semiHardcoreTalentRewards;
        case SETTING_SELF_CRAFTED:
            return &selfCraftedTalentRewards;
        case SETTING_ITEM_QUALITY_LEVEL:
            return &itemQualityLevelTalentRewards;
        case SETTING_SLOW_XP_GAIN:
            return &slowXpGainTalentRewards;
        case SETTING_VERY_SLOW_XP_GAIN:
            return &verySlowXpGainTalentRewards;
        case SETTING_QUEST_XP_ONLY:
            return &questXpOnlyTalentRewards;
        case SETTING_IRON_MAN:
            return &ironManTalentRewards;
        case SETTING_CRAFTED_EQUIPMENT_ONLY:
            return &craftedEquipmentOnlyTalentRewards;
        case SETTING_SURVIVAL:
            return nullptr;
        case HARDCORE_DEAD:
            break;
    }
    return {};
}

const std::unordered_map<uint8, uint32> *ChallengeModes::getItemMapForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return &hardcoreItemRewards;
        case SETTING_SEMI_HARDCORE:
            return &semiHardcoreItemRewards;
        case SETTING_SELF_CRAFTED:
            return &selfCraftedItemRewards;
        case SETTING_ITEM_QUALITY_LEVEL:
            return &itemQualityLevelItemRewards;
        case SETTING_SLOW_XP_GAIN:
            return &slowXpGainItemRewards;
        case SETTING_VERY_SLOW_XP_GAIN:
            return &verySlowXpGainItemRewards;
        case SETTING_QUEST_XP_ONLY:
            return &questXpOnlyItemRewards;
        case SETTING_IRON_MAN:
            return &ironManItemRewards;
        case SETTING_CRAFTED_EQUIPMENT_ONLY:
            return &craftedEquipmentOnlyItemRewards;
        case SETTING_SURVIVAL:
            return nullptr;
        case HARDCORE_DEAD:
            break;
    }
    return {};
}

uint32 ChallengeModes::getItemRewardAmount(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return hardcoreItemRewardAmount;
        case SETTING_SEMI_HARDCORE:
            return semiHardcoreItemRewardAmount;
        case SETTING_SELF_CRAFTED:
            return selfCraftedItemRewardAmount;
        case SETTING_ITEM_QUALITY_LEVEL:
            return itemQualityLevelItemRewardAmount;
        case SETTING_SLOW_XP_GAIN:
            return slowXpGainItemRewardAmount;
        case SETTING_VERY_SLOW_XP_GAIN:
            return verySlowXpGainItemRewardAmount;
        case SETTING_QUEST_XP_ONLY:
            return questXpOnlyItemRewardAmount;
        case SETTING_IRON_MAN:
            return ironManItemRewardAmount;
        case SETTING_CRAFTED_EQUIPMENT_ONLY:
            return craftedEquipmentOnlyItemRewardAmount;
        case SETTING_SURVIVAL:
            return 1;
        case HARDCORE_DEAD:
            break;
    }
    return 0;
}

const std::unordered_map<uint8, uint32> *ChallengeModes::getAchievementMapForChallenge(ChallengeModeSettings setting) const
{
    switch (setting)
    {
        case SETTING_HARDCORE:
            return &hardcoreAchievementReward;
        case SETTING_SEMI_HARDCORE:
            return &semiHardcoreAchievementReward;
        case SETTING_SELF_CRAFTED:
            return &selfCraftedAchievementReward;
        case SETTING_ITEM_QUALITY_LEVEL:
            return &itemQualityLevelAchievementReward;
        case SETTING_SLOW_XP_GAIN:
            return &slowXpGainAchievementReward;
        case SETTING_VERY_SLOW_XP_GAIN:
            return &verySlowXpGainAchievementReward;
        case SETTING_QUEST_XP_ONLY:
            return &questXpOnlyAchievementReward;
        case SETTING_IRON_MAN:
            return &ironManAchievementReward;
        case SETTING_CRAFTED_EQUIPMENT_ONLY:
            return &craftedEquipmentOnlyAchievementReward;
        case SETTING_SURVIVAL:
            return nullptr;
        case HARDCORE_DEAD:
            break;
    }
    return {};
}

class ChallengeModes_WorldScript : public WorldScript
{
public:
    ChallengeModes_WorldScript()
        : WorldScript("ChallengeModes_WorldScript")
    {}

    void OnBeforeConfigLoad(bool /*reload*/) override
    {
        LoadConfig();
    }

    void OnStartup() override
    {
        CharacterDatabase.DirectExecute(R"SQL(CREATE TABLE IF NOT EXISTS `hardcore_deaths` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `guid` INT UNSIGNED NOT NULL,
  `name` VARCHAR(12) NOT NULL,
  `level` TINYINT UNSIGNED NOT NULL,
  `map` INT UNSIGNED NOT NULL,
  `zone` INT UNSIGNED NOT NULL,
  `ts` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_hardcore_deaths_guid` (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;)SQL");
    }

private:
    static void LoadStringToMap(std::unordered_map<uint8, uint32> &mapToLoad, const std::string &configString)
    {
        std::string delimitedValue;
        std::stringstream configIdStream;

        configIdStream.str(configString);
        // Process each config ID in the string, delimited by the comma - "," and then space " "
        while (std::getline(configIdStream, delimitedValue, ','))
        {
            std::string pairOne, pairTwo;
            std::stringstream configPairStream(delimitedValue);
            configPairStream>>pairOne>>pairTwo;
            auto configLevel = atoi(pairOne.c_str());
            auto rewardValue = atoi(pairTwo.c_str());
            mapToLoad[configLevel] = rewardValue;
        }
    }

    static void LoadConfig()
    {
        sChallengeModes->challengesEnabled = sConfigMgr->GetOption<bool>("ChallengeModes.Enable", false);
        if (sChallengeModes->enabled())
        {
            for (auto& [confName, rewardMap] : sChallengeModes->rewardConfigMap)
            {
                rewardMap->clear();
                LoadStringToMap(*rewardMap, sConfigMgr->GetOption<std::string>(confName, ""));
            }

            sChallengeModes->hardcoreEnable          = sConfigMgr->GetOption<bool>("Hardcore.Enable", true);
            sChallengeModes->hardcoreAnnounceDeaths  = sConfigMgr->GetOption<bool>("Hardcore.AnnounceDeaths", true);
            sChallengeModes->hardcoreLogDeaths       = sConfigMgr->GetOption<bool>("Hardcore.LogDeaths", true);
            sChallengeModes->hardcoreExtraTalentPointsEnable = sConfigMgr->GetOption<bool>("Hardcore.ExtraTalentPoints.Enable", true);
            sChallengeModes->hardcoreExtraTalentPointsInterval = sConfigMgr->GetOption<uint32>("Hardcore.ExtraTalentPoints.Interval", HARDCORE_EXTRA_TALENT_DEFAULT_INTERVAL);
            sChallengeModes->semiHardcoreEnable      = sConfigMgr->GetOption<bool>("SemiHardcore.Enable", true);
            sChallengeModes->selfCraftedEnable       = sConfigMgr->GetOption<bool>("SelfCrafted.Enable", true);
            sChallengeModes->craftedEquipmentOnlyEnable = sConfigMgr->GetOption<bool>("CraftedEquipmentOnly.Enable", true);
            sChallengeModes->itemQualityLevelEnable  = sConfigMgr->GetOption<bool>("ItemQualityLevel.Enable", true);
            sChallengeModes->slowXpGainEnable        = sConfigMgr->GetOption<bool>("SlowXpGain.Enable", true);
            sChallengeModes->verySlowXpGainEnable    = sConfigMgr->GetOption<bool>("VerySlowXpGain.Enable", true);
            sChallengeModes->questXpOnlyEnable       = sConfigMgr->GetOption<bool>("QuestXpOnly.Enable", true);
            sChallengeModes->ironManEnable           = sConfigMgr->GetOption<bool>("IronMan.Enable", true);
            sChallengeModes->survivalEnable          = sConfigMgr->GetOption<bool>("SurvivalChallenge.Enable", true);

            sChallengeModes->hardcoreDisableLevel          = sConfigMgr->GetOption<uint32>("Hardcore.DisableLevel", 0);
            sChallengeModes->semiHardcoreDisableLevel      = sConfigMgr->GetOption<uint32>("SemiHardcore.DisableLevel", 0);
            sChallengeModes->selfCraftedDisableLevel       = sConfigMgr->GetOption<uint32>("SelfCrafted.DisableLevel", 0);
            sChallengeModes->craftedEquipmentOnlyDisableLevel = sConfigMgr->GetOption<uint32>("CraftedEquipmentOnly.DisableLevel", 0);
            sChallengeModes->itemQualityLevelDisableLevel  = sConfigMgr->GetOption<uint32>("ItemQualityLevel.DisableLevel", 0);
            sChallengeModes->slowXpGainDisableLevel        = sConfigMgr->GetOption<uint32>("SlowXpGain.DisableLevel", 0);
            sChallengeModes->verySlowXpGainDisableLevel    = sConfigMgr->GetOption<uint32>("VerySlowXpGain.DisableLevel", 0);
            sChallengeModes->questXpOnlyDisableLevel       = sConfigMgr->GetOption<uint32>("QuestXpOnly.DisableLevel", 0);
            sChallengeModes->ironManDisableLevel           = sConfigMgr->GetOption<uint32>("IronMan.DisableLevel", 0);

            sChallengeModes->hardcoreXpBonus         = sConfigMgr->GetOption<float>("Hardcore.XPMultiplier", 1.0f);
            sChallengeModes->semiHardcoreXpBonus     = sConfigMgr->GetOption<float>("SemiHardcore.XPMultiplier", 1.0f);
            sChallengeModes->selfCraftedXpBonus      = sConfigMgr->GetOption<float>("SelfCrafted.XPMultiplier", 1.0f);
            sChallengeModes->craftedEquipmentOnlyXpBonus = sConfigMgr->GetOption<float>("CraftedEquipmentOnly.XPMultiplier", 1.0f);
            sChallengeModes->itemQualityLevelXpBonus = sConfigMgr->GetOption<float>("ItemQualityLevel.XPMultiplier", 1.0f);
            sChallengeModes->questXpOnlyXpBonus      = sConfigMgr->GetOption<float>("QuestXpOnly.XPMultiplier", 1.0f);
            sChallengeModes->slowXpGainBonus         = sConfigMgr->GetOption<float>("SlowXpGain.XPMultiplier", 0.50f);
            sChallengeModes->verySlowXpGainBonus     = sConfigMgr->GetOption<float>("VerySlowXpGain.XPMultiplier", 0.25f);
            sChallengeModes->ironManXpBonus          = sConfigMgr->GetOption<float>("IronMan.XPMultiplier", 1.0f);

            sChallengeModes->hardcoreItemRewardAmount         = sConfigMgr->GetOption<uint32>("Hardcore.ItemRewardAmount", 1);
            sChallengeModes->semiHardcoreItemRewardAmount     = sConfigMgr->GetOption<uint32>("SemiHardcore.ItemRewardAmount", 1);
            sChallengeModes->selfCraftedItemRewardAmount      = sConfigMgr->GetOption<uint32>("SelfCrafted.ItemRewardAmount", 1);
            sChallengeModes->craftedEquipmentOnlyItemRewardAmount = sConfigMgr->GetOption<uint32>("CraftedEquipmentOnly.ItemRewardAmount", 1);
            sChallengeModes->itemQualityLevelItemRewardAmount = sConfigMgr->GetOption<uint32>("ItemQualityLevel.ItemRewardAmount", 1);
            sChallengeModes->slowXpGainItemRewardAmount       = sConfigMgr->GetOption<uint32>("SlowXpGain.ItemRewardAmount", 1);
            sChallengeModes->verySlowXpGainItemRewardAmount   = sConfigMgr->GetOption<uint32>("VerySlowXpGain.ItemRewardAmount", 1);
            sChallengeModes->questXpOnlyItemRewardAmount      = sConfigMgr->GetOption<uint32>("QuestXpOnly.ItemRewardAmount", 1);
            sChallengeModes->ironManItemRewardAmount          = sConfigMgr->GetOption<uint32>("IronMan.ItemRewardAmount", 1);

            LoadStringToMap(sChallengeModes->hardcoreAchievementReward, sConfigMgr->GetOption<std::string>("Hardcore.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->semiHardcoreAchievementReward, sConfigMgr->GetOption<std::string>("SemiHardcore.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->selfCraftedAchievementReward, sConfigMgr->GetOption<std::string>("SelfCrafted.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->craftedEquipmentOnlyAchievementReward, sConfigMgr->GetOption<std::string>("CraftedEquipmentOnly.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->itemQualityLevelAchievementReward, sConfigMgr->GetOption<std::string>("ItemQualityLevel.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->slowXpGainAchievementReward, sConfigMgr->GetOption<std::string>("SlowXpGain.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->verySlowXpGainAchievementReward, sConfigMgr->GetOption<std::string>("VerySlowXpGain.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->questXpOnlyAchievementReward, sConfigMgr->GetOption<std::string>("QuestXpOnly.AchievementReward", ""));
            LoadStringToMap(sChallengeModes->ironManAchievementReward, sConfigMgr->GetOption<std::string>("IronMan.AchievementReward", ""));
        }
    }
};

class ChallengeMode : public PlayerScript
{
public:
    explicit ChallengeMode(const char *scriptName,
                           ChallengeModeSettings settingName)
            : PlayerScript(scriptName), settingName(settingName)
    { }

    static bool mapContainsKey(const std::unordered_map<uint8, uint32>* mapToCheck, uint8 key)
    {
        return (mapToCheck->find(key) != mapToCheck->end());
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* /*victim*/, uint8 /*xpSource*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(settingName, player))
        {
            return;
        }
        amount *= sChallengeModes->getXpBonusForChallenge(settingName);
    }

    // Titles are cumulative: every configured tier at or below the current
    // level is known, so a character that predates the configuration (or
    // enables a challenge late) still unlocks its titles.
    static void GrantTitleRewards(Player* player, ChallengeModeSettings settingName)
    {
        auto const* titleRewardMap = sChallengeModes->getTitleMapForChallenge(settingName);
        uint8 const level = player->GetLevel();

        for (auto const& [rewardLevel, titleId] : *titleRewardMap)
        {
            if (rewardLevel > level)
            {
                continue;
            }

            CharTitlesEntry const* titleInfo = sCharTitlesStore.LookupEntry(titleId);
            if (!titleInfo)
            {
                LOG_ERROR("mod-challenge-modes", "Invalid title ID {}!", titleId);
                continue;
            }

            player->SetTitle(titleInfo);
        }
    }

    void OnPlayerLogin(Player* player) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(settingName, player))
        {
            return;
        }

        GrantTitleRewards(player, settingName);
    }

void OnPlayerLevelChanged(Player* player, uint8 /*oldlevel*/) override
{
    if (!sChallengeModes->challengeEnabledForPlayer(settingName, player))
    {
        return;
    }

    const std::unordered_map<uint8, uint32>* talentRewardMap = sChallengeModes->getTalentMapForChallenge(settingName);
    const std::unordered_map<uint8, uint32>* itemRewardMap = sChallengeModes->getItemMapForChallenge(settingName);
    const std::unordered_map<uint8, uint32>* achievementRewardMap = sChallengeModes->getAchievementMapForChallenge(settingName);
    uint8 level = player->GetLevel();

    GrantTitleRewards(player, settingName);

    if (mapContainsKey(talentRewardMap, level))
    {
        player->RewardExtraBonusTalentPoints(talentRewardMap->at(level));
    }

    if (mapContainsKey(achievementRewardMap, level))
    {
        AchievementEntry const* achievementInfo = sAchievementStore.LookupEntry(achievementRewardMap->at(level));
        if (!achievementInfo)
        {
            LOG_ERROR("mod-challenge-modes", "Invalid Achievement ID {}!", achievementRewardMap->at(level));
            return;
        }

        player->CompletedAchievement(achievementInfo);
    }

    if (mapContainsKey(itemRewardMap, level))
    {
        uint32 itemEntry = itemRewardMap->at(level);
        uint32 itemAmount = sChallengeModes->getItemRewardAmount(settingName); // Fetch item amount from config
        player->SendItemRetrievalMail({ { itemEntry, itemAmount } });
    }

    if (sChallengeModes->getDisableLevel(settingName) && sChallengeModes->getDisableLevel(settingName) <= level)
    {
        player->UpdatePlayerSetting("mod-challenge-modes", settingName, 0);
    }
}

private:
    ChallengeModeSettings settingName;
};

static uint32 GetHardcoreExtraLives(Player* player)
{
    return player->GetPlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_LIVES).value;
}

static uint32 GetHardcoreExtraLivesTier(Player* player)
{
    return player->GetPlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_LIVES_TIER).value;
}

// Grant every 10-level milestone once, including tiers missed while the
// feature was not installed yet. The high-water tier prevents spent lives from
// being refunded on login.
static void SyncHardcoreExtraLives(Player* player, bool notify)
{
    uint32 const currentTier = player->GetLevel() / 10;
    uint32 const grantedTier = GetHardcoreExtraLivesTier(player);

    if (currentTier <= grantedTier)
    {
        return;
    }

    uint32 const gained = currentTier - grantedTier;
    uint32 const lives = GetHardcoreExtraLives(player) + gained;

    player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_LIVES, lives);
    player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_LIVES_TIER, currentTier);

    if (!notify)
    {
        return;
    }

    if (gained == 1)
    {
        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cffffd700[Hardcore]|r Vous gagnez une vie supplémentaire. Compteur : {}.", lives);
    }
    else
    {
        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cffffd700[Hardcore]|r Vous gagnez {} vies supplémentaires. Compteur : {}.", gained, lives);
    }
}

// Starting the challenge must not retroactively grant tiers reached before
// activation. Existing Hardcore characters are handled by the login sync.
static void InitializeHardcoreExtraLives(Player* player)
{
    uint32 const currentTier = player->GetLevel() / 10;

    if (GetHardcoreExtraLivesTier(player) < currentTier)
    {
        player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_LIVES_TIER, currentTier);
    }
}

static uint32 GetHardcoreExtraTalentLevel(Player* player)
{
    return player->GetPlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_TALENT_LEVEL).value;
}

static uint32 GetHardcoreExtraTalentTierForLevel(uint32 level, uint32 interval)
{
    if (level < HARDCORE_EXTRA_TALENT_START_LEVEL)
    {
        return 0;
    }

    return (level - HARDCORE_EXTRA_TALENT_START_LEVEL) / interval + 1;
}

// Grant every milestone reached since the last sync. The highest accounted
// level is stored in player settings so a relog or a delevel/relevel cannot
// grant the same point twice.
static void SyncHardcoreExtraTalentPoints(Player* player, bool notify)
{
    uint32 const level = player->GetLevel();
    uint32 const accountedLevel = GetHardcoreExtraTalentLevel(player);

    if (level <= accountedLevel)
    {
        return;
    }

    uint32 const interval = sChallengeModes->hardcoreExtraTalentPointsInterval;

    // Keep the high-water mark current while disabled so re-enabling the
    // feature does not grant points for levels gained in the meantime.
    if (!sChallengeModes->hardcoreExtraTalentPointsEnable || !interval)
    {
        player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_TALENT_LEVEL, level);
        return;
    }

    uint32 const currentTier = GetHardcoreExtraTalentTierForLevel(level, interval);
    uint32 const accountedTier = GetHardcoreExtraTalentTierForLevel(accountedLevel, interval);

    player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_TALENT_LEVEL, level);

    if (currentTier <= accountedTier)
    {
        return;
    }

    uint32 const gained = currentTier - accountedTier;

    player->RewardExtraBonusTalentPoints(gained);
    player->InitTalentForLevel();

    if (!notify)
    {
        return;
    }

    if (gained == 1)
    {
        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cffffd700[Hardcore]|r Vous gagnez un point de talent supplémentaire.");
    }
    else
    {
        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cffffd700[Hardcore]|r Vous gagnez {} points de talent supplémentaires.", gained);
    }
}

// Starting the challenge must not retroactively grant milestones reached
// before activation. Existing Hardcore characters are handled by the login
// sync.
static void InitializeHardcoreExtraTalentPoints(Player* player)
{
    uint32 const level = player->GetLevel();

    if (GetHardcoreExtraTalentLevel(player) < level)
    {
        player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_TALENT_LEVEL, level);
    }
}

// Any available life can be spent. The counter may reach zero; the next
// 10-level milestone grants a new life. The normal resurrection flow (corpse,
// spirit healer, player spell) is then allowed to proceed.
static bool TryConsumeHardcoreExtraLife(Player* player)
{
    if (player->GetPlayerSetting("mod-challenge-modes", HARDCORE_DEAD).value)
    {
        return false;
    }

    uint32 const lives = GetHardcoreExtraLives(player);

    if (lives == 0)
    {
        return false;
    }

    uint32 const remaining = lives - 1;
    player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_EXTRA_LIVES, remaining);
    player->SaveToDB(false, false);

    ChatHandler(player->GetSession()).PSendSysMessage(
        "|cffffd700[Hardcore]|r Une vie supplémentaire vous évite la mort définitive. "
        "Vous pouvez revenir à la vie normalement. Compteur : {}.", remaining);

    return true;
}

static void HandleHardcoreDeath(Player* player)
{
    if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, player))
    {
        return;
    }
    if (player->GetPlayerSetting("mod-challenge-modes", HARDCORE_DEAD).value)
    {
        return; // already recorded (KillPlayer can re-fire via resurrect/login)
    }

    player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_DEAD, 1);

    if (sChallengeModes->hardcoreLogDeaths)
    {
        CharacterDatabase.Execute(
            "INSERT INTO `hardcore_deaths` (`guid`, `name`, `level`, `map`, `zone`, `ts`) "
            "VALUES ({}, '{}', {}, {}, {}, {})",
            player->GetGUID().GetCounter(), player->GetName(), uint32(player->GetLevel()),
            player->GetMapId(), player->GetZoneId(), uint32(GameTime::GetGameTime().count()));
    }

    ChatHandler(player->GetSession())
        .SendSysMessage("|cffff0000[Hardcore]|r Ce personnage Hardcore est tombé et ne peut plus être joué.");

    if (sChallengeModes->hardcoreAnnounceDeaths)
    {
        sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING,
            Acore::StringFormat("|cffff0000[Hardcore]|r {} (niveau {}) est tombé et ne se relèvera jamais.",
                player->GetName(), player->GetLevel()));
    }
}

class ChallengeMode_Hardcore : public ChallengeMode
{
public:
    ChallengeMode_Hardcore() : ChallengeMode("ChallengeMode_Hardcore", SETTING_HARDCORE) {}

    void OnPlayerLogin(Player* player) override
    {
        ChallengeMode::OnPlayerLogin(player);

        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, player))
        {
            return;
        }

        if (sChallengeModes->challengeEnabledForPlayer(HARDCORE_DEAD, player))
        {
            player->KillPlayer();
            player->GetSession()->KickPlayer(std::string("Personnage Hardcore définitivement mort."));
            return;
        }

        SyncHardcoreExtraLives(player, false);
        SyncHardcoreExtraTalentPoints(player, false);
    }

    void OnPlayerJustDied(Player* player) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, player))
        {
            return;
        }

        if (TryConsumeHardcoreExtraLife(player))
        {
            return;
        }

        HandleHardcoreDeath(player);
    }

    void OnPlayerReleasedGhost(Player* player) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, player))
        {
            return;
        }

        // A death survived with an extra life leaves HARDCORE_DEAD unset: let
        // the normal ghost/resurrection flow continue without kicking.
        if (!sChallengeModes->challengeEnabledForPlayer(HARDCORE_DEAD, player))
        {
            return;
        }

        HandleHardcoreDeath(player);
        player->GetSession()->KickPlayer(std::string("Personnage Hardcore définitivement mort."));
    }

    void OnPlayerResurrect(Player* player, float /*restore_percent*/, bool& /*applySickness*/) override
    {
        // ResurrectPlayer is also called by the GM revive command: only lock out
        // characters that already fell, otherwise a revive instantly re-kills them.
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, player) ||
            !player->GetPlayerSetting("mod-challenge-modes", HARDCORE_DEAD).value)
        {
            return;
        }
        // A better implementation is to not allow the resurrect but this will need a new hook added first
        player->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_DEAD, 1);
        player->KillPlayer();
        player->GetSession()->KickPlayer(std::string("Personnage Hardcore définitivement mort."));
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);

        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_HARDCORE, player))
        {
            return;
        }

        uint8 level = player->GetLevel();
        SyncHardcoreExtraLives(player, true);
        SyncHardcoreExtraTalentPoints(player, true);

        if (level > 0 && level % 10 == 0)
        {
            sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                "|cffffd700[Hardcore]|r {} a atteint le niveau {} sans mourir. Respect et félicitations !",
                player->GetName(), level));
        }
    }
};

class ChallengeMode_SemiHardcore : public ChallengeMode
{
public:
    ChallengeMode_SemiHardcore() : ChallengeMode("ChallengeMode_SemiHardcore", SETTING_SEMI_HARDCORE) {}

    void OnPlayerJustDied(Player* player) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_SEMI_HARDCORE, player))
        {
            return;
        }
        sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
            "|cffff0000[Semi-Hardcore]|r {} (niveau {}) est tombé. La voie du Semi-Hardcore est impitoyable.",
            player->GetName(), player->GetLevel()));
    }

    void OnPlayerKilledByCreature(Creature* /*killer*/, Player* player) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_SEMI_HARDCORE, player))
        {
            return;
        }
        for (uint8 i = 0; i < EQUIPMENT_SLOT_END; ++i)
        {
            if (Item* pItem = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            {
                if (pItem->GetTemplate() && !pItem->IsEquipped())
                    continue;
                uint8 slot = pItem->GetSlot();
                ChatHandler(player->GetSession()).PSendSysMessage("|cffDA70D6%s |cffffffff|Hitem:%d:0:0:0:0:0:0:0:0|h[%s]|h|r", "Vous avez perdu votre", pItem->GetEntry(), pItem->GetTemplate()->Name1.c_str());
                player->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            }
        }
        player->SetMoney(0);
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_SelfCrafted : public ChallengeMode
{
public:
    ChallengeMode_SelfCrafted() : ChallengeMode("ChallengeMode_SelfCrafted", SETTING_SELF_CRAFTED) {}

    bool OnPlayerCanEquipItem(Player* player, uint8 /*slot*/, uint16& /*dest*/, Item* pItem, bool /*swap*/, bool /*not_loading*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_SELF_CRAFTED, player))
        {
            return true;
        }
        if (!pItem->GetTemplate()->HasSignature())
        {
            return false;
        }
        return pItem->GetGuidValue(ITEM_FIELD_CREATOR) == player->GetGUID();
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_CraftedEquipmentOnly : public ChallengeMode
{
public:
    ChallengeMode_CraftedEquipmentOnly() : ChallengeMode("ChallengeMode_CraftedEquipmentOnly", SETTING_CRAFTED_EQUIPMENT_ONLY) {}

    bool OnPlayerCanEquipItem(Player* player, uint8 /*slot*/, uint16& /*dest*/, Item* pItem, bool /*swap*/, bool /*not_loading*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_CRAFTED_EQUIPMENT_ONLY, player))
        {
            return true;
        }

        ItemTemplate const* itemTemplate = pItem->GetTemplate();
        if (!itemTemplate)
        {
            return true;
        }

        // Only armor and weapons are restricted: consumables, ammo, containers
        // and the other item classes remain unaffected.
        if (itemTemplate->Class != ITEM_CLASS_ARMOR && itemTemplate->Class != ITEM_CLASS_WEAPON)
        {
            return true;
        }

        if (IsStartingEquipment(player, itemTemplate->ItemId))
        {
            return true;
        }

        if (!itemTemplate->HasSignature())
        {
            return false;
        }

        // Any player may have crafted the item: no account or reroll restriction.
        ObjectGuid creator = pItem->GetGuidValue(ITEM_FIELD_CREATOR);
        return creator.IsPlayer();
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }

private:
    static bool IsStartingEquipment(Player* player, uint32 itemEntry)
    {
        if (CharStartOutfitEntry const* outfit = GetCharStartOutfitEntry(player->getRace(), player->getClass(), player->getGender()))
        {
            for (uint8 i = 0; i < MAX_OUTFIT_ITEMS; ++i)
            {
                if (outfit->ItemId[i] > 0 && uint32(outfit->ItemId[i]) == itemEntry)
                {
                    return true;
                }
            }
        }

        if (PlayerInfo const* playerInfo = sObjectMgr->GetPlayerInfo(player->getRace(), player->getClass()))
        {
            for (PlayerCreateInfoItem const& createItem : playerInfo->item)
            {
                if (createItem.item_id == itemEntry)
                {
                    return true;
                }
            }
        }

        return false;
    }
};

class ChallengeMode_ItemQualityLevel : public ChallengeMode
{
public:
    ChallengeMode_ItemQualityLevel() : ChallengeMode("ChallengeMode_ItemQualityLevel", SETTING_ITEM_QUALITY_LEVEL) {}

    bool OnPlayerCanEquipItem(Player* player, uint8 /*slot*/, uint16& /*dest*/, Item* pItem, bool /*swap*/, bool /*not_loading*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_ITEM_QUALITY_LEVEL, player))
        {
            return true;
        }
        return pItem->GetTemplate()->Quality <= ITEM_QUALITY_NORMAL;
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_SlowXpGain : public ChallengeMode
{
public:
    ChallengeMode_SlowXpGain() : ChallengeMode("ChallengeMode_SlowXpGain", SETTING_SLOW_XP_GAIN) {}

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_VerySlowXpGain : public ChallengeMode
{
public:
    ChallengeMode_VerySlowXpGain() : ChallengeMode("ChallengeMode_VerySlowXpGain", SETTING_VERY_SLOW_XP_GAIN) {}

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_QuestXpOnly : public ChallengeMode
{
public:
    ChallengeMode_QuestXpOnly() : ChallengeMode("ChallengeMode_QuestXpOnly", SETTING_QUEST_XP_ONLY) {}

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_QUEST_XP_ONLY, player))
        {
            return;
        }
        if (victim)
        {
            // Still award XP to pets - they won't be able to pass the player's level
            Pet* pet = player->GetPet();
            if (pet && xpSource == XPSOURCE_KILL)
                pet->GivePetXP(player->GetGroup() ? amount / 2 : amount);
            amount = 0;
        }
        else
        {
            ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
        }
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }
};

class ChallengeMode_IronMan : public ChallengeMode
{
public:
    ChallengeMode_IronMan() : ChallengeMode("ChallengeMode_IronMan", SETTING_IRON_MAN) {}

    void OnPlayerResurrect(Player* player, float /*restore_percent*/, bool& /*applySickness*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return;
        }
        // A better implementation is to not allow the resurrect but this will need a new hook added first
        player->KillPlayer();
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        ChallengeMode::OnPlayerGiveXP(player, amount, victim, xpSource);
    }

    void OnPlayerLevelChanged(Player* player, uint8 oldlevel) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return;
        }
        player->SetFreeTalentPoints(0); // Remove all talent points
        ChallengeMode::OnPlayerLevelChanged(player, oldlevel);
    }

    void OnPlayerTalentsReset(Player* player, bool /*noCost*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return;
        }
        player->SetFreeTalentPoints(0); // Remove all talent points
    }

    bool OnPlayerCanEquipItem(Player* player, uint8 /*slot*/, uint16& /*dest*/, Item* pItem, bool /*swap*/, bool /*not_loading*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        return pItem->GetTemplate()->Quality <= ITEM_QUALITY_NORMAL;
    }

    bool OnPlayerCanApplyEnchantment(Player* player, Item* /*item*/, EnchantmentSlot /*slot*/, bool /*apply*/, bool /*apply_dur*/, bool /*ignore_condition*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        // Are there any exceptions in WotLK? If so need to be added here
        return false;
    }

    void OnPlayerLearnSpell(Player* player, uint32 spellID) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return;
        }
        // These professions are class skills so they are always acceptable
        switch (spellID)
        {
            case RUNEFORGING:
            case POISONS:
            case BEAST_TRAINING:
                return;
            default:
                break;
        }
        // Do not allow learning any trade skills
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellID);
        if (!spellInfo)
            return;
        bool shouldForget = false;
        for (uint8 i = 0; i < 3; i++)
        {
            if (spellInfo->Effects[i].Effect == SPELL_EFFECT_TRADE_SKILL)
            {
                shouldForget = true;
            }
        }
        if (shouldForget)
        {
            player->removeSpell(spellID, SPEC_MASK_ALL, false);
        }
    }

    bool OnPlayerCanUseItem(Player* player, ItemTemplate const* proto, InventoryResult& /*result*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        // Do not allow using elixir, potion, or flask
        if (proto->Class == ITEM_CLASS_CONSUMABLE &&
                (proto->SubClass == ITEM_SUBCLASS_POTION ||
                proto->SubClass == ITEM_SUBCLASS_ELIXIR ||
                proto->SubClass == ITEM_SUBCLASS_FLASK))
        {
            return false;
        }
        // Do not allow food that gives food buffs
        if (proto->Class == ITEM_CLASS_CONSUMABLE && proto->SubClass == ITEM_SUBCLASS_FOOD)
        {
            for (const auto & Spell : proto->Spells)
            {
                SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(Spell.SpellId);
                if (!spellInfo)
                    continue;

                for (uint8 i = 0; i < 3; i++)
                {
                    if (spellInfo->Effects[i].ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL)
                    {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    bool OnPlayerCanGroupInvite(Player* player, std::string& /*membername*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        return false;
    }

    bool OnPlayerCanGroupAccept(Player* player, Group* /*group*/) override
    {
        if (!sChallengeModes->challengeEnabledForPlayer(SETTING_IRON_MAN, player))
        {
            return true;
        }
        return false;
    }

};

// Local adaptation: applies the mod-hunger-thirst survival parameters
// (hunger, thirst, cold and heat) to characters who selected the Survival
// challenge. The challenge module is registered before mod-hunger-thirst, so
// these hooks run before Hunger's own player hooks. Cold and heat are gated
// by HungerThirst.ExposureEnable, while the four parameters themselves follow
// HungerThirst.Mode.
class ChallengeMode_Survival : public PlayerScript
{
public:
    ChallengeMode_Survival() : PlayerScript("ChallengeMode_Survival",
        { PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_UPDATE, PLAYERHOOK_ON_LOGOUT })
    { }

    void OnPlayerLogin(Player* player) override
    {
        Sync(player);
    }

    void OnPlayerUpdate(Player* player, uint32 /*diff*/) override
    {
        Sync(player);
    }

    void OnPlayerLogout(Player* player) override
    {
        std::lock_guard<std::mutex> lock(_stateMutex);
        _lastEnabled.erase(player->GetGUID().GetCounter());
    }

private:
    void Sync(Player* player)
    {
        if (!player)
        {
            return;
        }

        uint32 const guid = player->GetGUID().GetCounter();
        bool const enabled = sChallengeModes->challengeEnabledForPlayer(SETTING_SURVIVAL, player);

        bool wasEnabled = false;
        {
            std::lock_guard<std::mutex> lock(_stateMutex);
            auto const it = _lastEnabled.find(guid);
            wasEnabled = it != _lastEnabled.end() && it->second;
            _lastEnabled[guid] = enabled;
        }

        if (!enabled)
        {
            // RemoveState() drops the cached state and removes the player's own
            // cold and positive auras, but not the negative hunger/thirst
            // auras that are already applied. These are the spell IDs used by
            // mod-hunger-thirst (52749/55316 hunger, 25696/5909 thirst,
            // 46812/29006 positive states, 43155/46583/14869/14870 legacy).
            // 14870 is retired: its stock client effect is a stun, which
            // desynced the client animation (sliding walk), so characters may
            // still carry it from older builds and must lose it here. The
            // module exposes no public aura-removal helper, so clear them
            // here. These calls are idempotent, so this runs every tick and
            // also cleans up a state created by a GM command.
            player->RemoveAurasDueToSpell(52749);
            player->RemoveAurasDueToSpell(55316);
            player->RemoveAurasDueToSpell(25696);
            player->RemoveAurasDueToSpell(5909);
            player->RemoveAurasDueToSpell(46812);
            player->RemoveAurasDueToSpell(29006);
            player->RemoveAurasDueToSpell(43155);
            player->RemoveAurasDueToSpell(46583);
            player->RemoveAurasDueToSpell(14869);
            player->RemoveAurasDueToSpell(14870);
            HungerThirst::RemoveState(player);
            return;
        }

        if (!wasEnabled)
        {
            // Idempotent: Hunger's OnPlayerLoadFromDB already loaded the state
            // at login, so this only matters when the option is selected while
            // online or after a configuration reload.
            HungerThirst::LoadState(player);
        }
    }

    std::mutex _stateMutex;
    std::unordered_map<uint32, bool> _lastEnabled;
};

class gobject_challenge_modes : public GameObjectScript
{
private:
    static bool playerSettingEnabled(Player* player, uint8 settingIndex)
    {
        return player->GetPlayerSetting("mod-challenge-modes", settingIndex).value;
    }

public:
    gobject_challenge_modes() : GameObjectScript("gobject_challenge_modes") { }

    struct gobject_challenge_modesAI: GameObjectAI
    {
        explicit gobject_challenge_modesAI(GameObject* object) : GameObjectAI(object) { };

        bool CanBeSeen(Player const* player) override
        {
            if ((player->GetLevel() > 1 && player->getClass() != CLASS_DEATH_KNIGHT) || (player->GetLevel() > 55))
            {
                return false;
            }
            return sChallengeModes->enabled();
        }
    };

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (sChallengeModes->challengeEnabled(SETTING_HARDCORE) && !playerSettingEnabled(player, SETTING_HARDCORE) && !playerSettingEnabled(player, SETTING_SEMI_HARDCORE))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer le mode Hardcore", 0, SETTING_HARDCORE);
        }
        if (sChallengeModes->challengeEnabled(SETTING_SEMI_HARDCORE) && !playerSettingEnabled(player, SETTING_HARDCORE) && !playerSettingEnabled(player, SETTING_SEMI_HARDCORE))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer le mode Semi-Hardcore", 0, SETTING_SEMI_HARDCORE);
        }
        if (sChallengeModes->challengeEnabled(SETTING_SELF_CRAFTED) && !playerSettingEnabled(player, SETTING_SELF_CRAFTED) && !playerSettingEnabled(player, SETTING_IRON_MAN))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer le mode Équipement auto-fabriqué", 0, SETTING_SELF_CRAFTED);
        }
        if (sChallengeModes->challengeEnabled(SETTING_CRAFTED_EQUIPMENT_ONLY) && !playerSettingEnabled(player, SETTING_CRAFTED_EQUIPMENT_ONLY))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer le mode Équipement fabriqué uniquement", 0, SETTING_CRAFTED_EQUIPMENT_ONLY);
        }
        if (sChallengeModes->challengeEnabled(SETTING_ITEM_QUALITY_LEVEL) && !playerSettingEnabled(player, SETTING_ITEM_QUALITY_LEVEL))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer le mode Bas qualité", 0, SETTING_ITEM_QUALITY_LEVEL);
        }
        if (sChallengeModes->challengeEnabled(SETTING_SLOW_XP_GAIN) && !playerSettingEnabled(player, SETTING_SLOW_XP_GAIN) && !playerSettingEnabled(player, SETTING_VERY_SLOW_XP_GAIN))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer le mode XP lente", 0, SETTING_SLOW_XP_GAIN);
        }
        if (sChallengeModes->challengeEnabled(SETTING_VERY_SLOW_XP_GAIN) && !playerSettingEnabled(player, SETTING_SLOW_XP_GAIN) && !playerSettingEnabled(player, SETTING_VERY_SLOW_XP_GAIN))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer le mode XP très lente", 0, SETTING_VERY_SLOW_XP_GAIN);
        }
        if (sChallengeModes->challengeEnabled(SETTING_QUEST_XP_ONLY) && !playerSettingEnabled(player, SETTING_QUEST_XP_ONLY))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer le mode XP quêtes", 0, SETTING_QUEST_XP_ONLY);
        }
        if (sChallengeModes->challengeEnabled(SETTING_IRON_MAN) && !playerSettingEnabled(player, SETTING_IRON_MAN) && !playerSettingEnabled(player, SETTING_SELF_CRAFTED))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer le mode Iron Man", 0, SETTING_IRON_MAN);
        }
        if (sChallengeModes->challengeEnabled(SETTING_SURVIVAL) && !playerSettingEnabled(player, SETTING_SURVIVAL))
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Activer la survie (faim, soif, chaud, froid)", 0, SETTING_SURVIVAL);
        }
        SendGossipMenuFor(player, 1266900, go->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* /*go*/, uint32 /*sender*/, uint32 action) override
    {
        player->UpdatePlayerSetting("mod-challenge-modes", action, 1);
        ChatHandler(player->GetSession()).PSendSysMessage("Le mode de défi est activé.");

        switch (action)
        {
            case SETTING_HARDCORE:
                InitializeHardcoreExtraLives(player);
                InitializeHardcoreExtraTalentPoints(player);
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi la voie du Hardcore. Quelle insolence ! La mort veille désormais sur ses pas...",
                    player->GetName()));
                break;
            case SETTING_SEMI_HARDCORE:
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi la voie du Semi-Hardcore. Insolent, et pourtant... chaque chute lui coûtera son équipement.",
                    player->GetName()));
                break;
            case SETTING_SELF_CRAFTED:
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi la voie de l'artisan. Il ne portera que son propre ouvrage. Quel défi !",
                    player->GetName()));
                break;
            case SETTING_CRAFTED_EQUIPMENT_ONLY:
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi la voie des créations. Seul l'équipement façonné par des joueurs l'habillera.",
                    player->GetName()));
                break;
            case SETTING_ITEM_QUALITY_LEVEL:
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi la voie de la modestie. Point d'équipement au-dessus de la qualité Normale !",
                    player->GetName()));
                break;
            case SETTING_SLOW_XP_GAIN:
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi la voie de la patience. L'expérience viendra goutte à goutte...",
                    player->GetName()));
                break;
            case SETTING_VERY_SLOW_XP_GAIN:
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi la voie de l'ascèse. Des saisons entières avant chaque niveau !",
                    player->GetName()));
                break;
            case SETTING_QUEST_XP_ONLY:
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi la voie du héros de quêtes. Seules les missions le feront grandir.",
                    player->GetName()));
                break;
            case SETTING_IRON_MAN:
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi la voie du Iron Man. Quelle audace ! Ni talents, ni groupe, ni potion.",
                    player->GetName()));
                break;
            case SETTING_SURVIVAL:
                sWorldSessionMgr->SendServerMessage(SERVER_MSG_STRING, Acore::StringFormat(
                    "|cffffa500[Défi]|r {} a choisi de subir les paramètres de survie : faim, soif, chaud et froid. Chaque repas, chaque feu et chaque abri compteront désormais.",
                    player->GetName()));
                break;
            default:
                break;
        }

        CloseGossipMenuFor(player);
        return true;
    }

    GameObjectAI* GetAI(GameObject* object) const override
    {
        return new gobject_challenge_modesAI(object);
    }
};

using namespace Acore::ChatCommands;

class hardcore_commandscript : public CommandScript
{
public:
    hardcore_commandscript() : CommandScript("hardcore_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable hardcoreTable =
        {
            { "revive", HandleHardcoreReviveCommand, SEC_GAMEMASTER, Console::No },
            { "status", HandleHardcoreStatusCommand, SEC_PLAYER,     Console::No }
        };

        static ChatCommandTable commandTable =
        {
            { "hardcore", hardcoreTable }
        };

        return commandTable;
    }

    static bool HandleHardcoreStatusCommand(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
        {
            return false;
        }

        if (player->GetPlayerSetting("mod-challenge-modes", HARDCORE_DEAD).value)
        {
            handler->SendSysMessage("Hardcore : TOMBÉ — ce personnage est définitivement mort.");
        }
        else if (player->GetPlayerSetting("mod-challenge-modes", SETTING_HARDCORE).value)
        {
            handler->PSendSysMessage("Hardcore : ACTIVÉ — compteur de vies supplémentaires : {}.",
                GetHardcoreExtraLives(player));
        }
        else
        {
            handler->SendSysMessage("Hardcore : désactivé pour ce personnage.");
        }

        return true;
    }

    static bool HandleHardcoreReviveCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        if (!target)
        {
            target = PlayerIdentifier::FromTargetOrSelf(handler);
        }

        if (!target)
        {
            return false;
        }

        uint32 guid = target->GetGUID().GetCounter();

        QueryResult result = CharacterDatabase.Query("SELECT `data` FROM `character_settings` WHERE `guid` = {} AND `source` = 'mod-challenge-modes'", guid);
        if (!result)
        {
            handler->PSendSysMessage("{} n'est pas tombé.", target->GetName());
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string data = result->Fetch()[0].Get<std::string>();
        std::vector<std::string> tokens;
        std::stringstream stream(data);
        for (std::string token; stream >> token;)
        {
            tokens.push_back(token);
        }

        if (tokens.size() < 9 || tokens[8] != "1")
        {
            handler->PSendSysMessage("{} n'est pas tombé.", target->GetName());
            handler->SetSentErrorMessage(true);
            return false;
        }

        tokens[8] = "0";

        std::string newData;
        for (std::string const& token : tokens)
        {
            newData += token + ' ';
        }

        // `data` only ever holds space-separated digits, so direct interpolation is safe.
        CharacterDatabase.Execute("UPDATE `character_settings` SET `data` = '{}' WHERE `guid` = {} AND `source` = 'mod-challenge-modes'", newData, guid);

        if (target->IsConnected())
        {
            Player* targetPlayer = target->GetConnectedPlayer();
            targetPlayer->UpdatePlayerSetting("mod-challenge-modes", HARDCORE_DEAD, 0);
            targetPlayer->RemoveAurasDueToSpell(27827); // Spirit of Redemption
            targetPlayer->ResurrectPlayer(!AccountMgr::IsPlayerAccount(targetPlayer->GetSession()->GetSecurity()) ? 1.0f : 0.5f);
            targetPlayer->SpawnCorpseBones();
            targetPlayer->SaveToDB(false, false);
        }
        else
        {
            CharacterDatabaseTransaction trans(nullptr);
            Player::OfflineResurrect(target->GetGUID(), trans);
        }

        handler->PSendSysMessage("{} réanimé. Le compteur de vies supplémentaires est conservé.", target->GetName());
        return true;
    }
};

// Add all scripts in one
void AddSC_mod_challenge_modes()
{
    new ChallengeModes_WorldScript();
    new gobject_challenge_modes();
    new ChallengeMode_Hardcore();
    new ChallengeMode_SemiHardcore();
    new ChallengeMode_SelfCrafted();
    new ChallengeMode_CraftedEquipmentOnly();
    new ChallengeMode_ItemQualityLevel();
    new ChallengeMode_SlowXpGain();
    new ChallengeMode_VerySlowXpGain();
    new ChallengeMode_QuestXpOnly();
    new ChallengeMode_IronMan();
    new ChallengeMode_Survival();
    new hardcore_commandscript();
}
