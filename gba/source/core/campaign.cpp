#include "picross.h"

namespace picross::core {

void picross_campaign_profile_reset(CampaignProfile *profile) {
    if (!profile) return;
    *profile = {80, 1, 0, CampaignClass::prospector, 0, CampaignRelic::none};
}

bool picross_campaign_start(const CampaignProfile *profile, CampaignRun *run) {
    if (!profile || !run) return false;
    uint8_t max_hearts = 3;
    if (profile->selected_class == CampaignClass::warden) max_hearts++;
    if (profile->equipped_relic == CampaignRelic::ember_heart) max_hearts++;
    *run = {1, max_hearts, max_hearts,
            static_cast<uint8_t>(profile->selected_class == CampaignClass::runecaster),
            0, 2, false};
    return true;
}

bool picross_campaign_buy_boost(CampaignProfile *profile, CampaignRun *run,
                                CampaignBoost boost) {
    if (!profile || !run || !run->between_floors) return false;
    static const uint8_t costs[] = {25, 35, 30};
    uint8_t index = static_cast<uint8_t>(boost);
    if (index >= sizeof(costs)) return false;
    uint8_t cost = costs[index];
    if (profile->equipped_relic == CampaignRelic::rune_compass)
        cost = static_cast<uint8_t>((cost * 4 + 4) / 5);
    if (profile->gold < cost) return false;
    profile->gold -= cost;
    if (boost == CampaignBoost::rune_hint) run->free_hints++;
    else if (boost == CampaignBoost::iron_ward) run->ward_charges++;
    else run->reward_multiplier_halves++;
    return true;
}

bool picross_campaign_buy_relic(CampaignProfile *profile, CampaignRun *run,
                                CampaignRelic relic) {
    if (!profile || relic < CampaignRelic::mithril_pickaxe ||
        relic > CampaignRelic::ember_heart ||
        (run && !run->between_floors)) return false;
    uint8_t index = static_cast<uint8_t>(relic) - 1;
    static const uint16_t costs[] = {120, 150, 180};
    uint8_t bit = 1u << static_cast<uint8_t>(relic);
    if (profile->owned_relics & bit || profile->gold < costs[index]) return false;
    profile->gold -= costs[index];
    profile->owned_relics |= bit;
    profile->equipped_relic = relic;
    return true;
}

bool picross_campaign_select_class(CampaignProfile *profile, bool run_active, CampaignClass selected_class) {
    if (!profile || run_active || selected_class > CampaignClass::runecaster) return false;
    profile->selected_class = selected_class;
    return true;
}

bool picross_campaign_equip_relic(CampaignProfile *profile, const CampaignRun *run,
                                  CampaignRelic relic) {
    if (!profile || relic < CampaignRelic::mithril_pickaxe ||
        relic > CampaignRelic::ember_heart ||
        (run && !run->between_floors)) return false;
    if (!(profile->owned_relics & (1u << static_cast<uint8_t>(relic)))) return false;
    profile->equipped_relic = relic;
    return true;
}

bool picross_campaign_apply_mistakes(CampaignRun *run, uint8_t mistakes, bool *defeated) {
    if (!run || !defeated || run->hearts == 0) return false;
    uint8_t absorbed = run->ward_charges < mistakes ? run->ward_charges : mistakes;
    run->ward_charges -= absorbed;
    uint8_t lost = mistakes - absorbed;
    run->hearts = lost >= run->hearts ? 0 : run->hearts - lost;
    *defeated = run->hearts == 0;
    return true;
}

bool picross_campaign_complete_floor(CampaignProfile *profile, CampaignRun *run,
                                     uint8_t size, Difficulty difficulty,
                                     CampaignReward *reward) {
    if (!profile || !run || !reward || run->between_floors ||
        (size != 5 && size != 10 && size != 15 && size != 20) ||
        difficulty > Difficulty::hard || run->floor == 0) return false;
    bool boss = run->floor % 5 == 0;
    uint16_t base = 10 + size + run->floor * 2 +
                    (difficulty == Difficulty::hard ? 8 : 0) + (boss ? 25 : 0);
    uint32_t class_bonus = profile->selected_class == CampaignClass::prospector ? 1200 : 1000;
    uint32_t relic_bonus = profile->equipped_relic == CampaignRelic::mithril_pickaxe ? 1200 : 1000;
    uint32_t gold = (base * class_bonus * relic_bonus * run->reward_multiplier_halves + 1000000u) / 2000000u;
    uint8_t cleared_floor = run->floor;
    reward->gold = gold;
    reward->boss_sigils = boss ? 1 : 0;
    reward->floor = cleared_floor;
    reward->boss = boss;
    profile->gold += gold;
    if (boss) profile->boss_sigils++;
    if (profile->best_floor < cleared_floor + 1) profile->best_floor = cleared_floor + 1;
    run->floor++;
    if (run->hearts < run->max_hearts) run->hearts++;
    if (profile->selected_class == CampaignClass::runecaster && run->free_hints == 0)
        run->free_hints = 1;
    run->reward_multiplier_halves = 2;
    run->between_floors = true;
    return true;
}

void picross_campaign_floor_config(uint8_t floor, uint8_t *size, Difficulty *difficulty) {
    if (size) *size = floor < 5 ? 5 : floor < 10 ? 10 : floor < 15 ? 15 : 20;
    if (difficulty)
        *difficulty = floor % 5 == 0 ? Difficulty::hard
                    : floor < 4 ? Difficulty::easy : Difficulty::medium;
}

uint32_t picross_campaign_seed(uint32_t nonce, uint8_t floor, uint8_t size,
                               Difficulty difficulty) {
    return picross_puzzle_seed(nonce * 2654435761u + floor, size, difficulty);
}

} // namespace picross::core
