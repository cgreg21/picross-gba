#include <stdint.h>
#include <stdbool.h>
#include "picross_game.h"
#include "picross_butano.h"

void PicrossGame::save(void) {
    if(!picross::core::picross_save_encode(save_data.bytes, sizeof(save_data.bytes),
        (uint8_t)completed, (uint8_t)mistakes, grid_size, (uint8_t)difficulty,
        (const uint8_t *)board, MAX_GRID)) return;
    saved=true;
    save_campaign();
    picross::core::picross_stats_encode(&player_stats, save_data.stats, sizeof(save_data.stats));
    picross::save::write(save_data);
}
void PicrossGame::load(void) {
    uint8_t stored_size, stored_difficulty, stored_completed, stored_mistakes;
    if(!picross::core::picross_save_decode(save_data.bytes, sizeof(save_data.bytes),
        &stored_completed, &stored_mistakes, &stored_size, &stored_difficulty,
        (uint8_t *)board, MAX_GRID)) return;

    for(size_index=0;size_index<sizeof(grid_sizes);size_index++)
        if(grid_sizes[size_index]==stored_size)break;
    grid_size=stored_size;
    difficulty=(picross::core::Difficulty)stored_difficulty;
    saved=true;
    completed=stored_completed;
    mistakes=stored_mistakes;
    load_campaign();
}
void PicrossGame::save_campaign(void) {
    uint8_t *data = save_data.campaign;
    data[0] = 0xC7; data[1] = 1;
    data[2] = campaign_profile.gold & 0xFF;
    data[3] = campaign_profile.gold >> 8;
    data[4] = campaign_profile.best_floor;
    data[5] = campaign_profile.boss_sigils;
    data[6] = static_cast<uint8_t>(campaign_profile.selected_class);
    data[7] = campaign_profile.owned_relics;
    data[8] = static_cast<uint8_t>(campaign_profile.equipped_relic);
    data[9] = campaign_active ? 1 : 0;
    data[10] = campaign_run.floor; data[11] = campaign_run.hearts;
    data[12] = campaign_run.max_hearts; data[13] = campaign_run.free_hints;
    data[14] = campaign_run.ward_charges;
    data[15] = campaign_run.reward_multiplier_halves;
    data[16] = campaign_run.between_floors ? 1 : 0;
}

void PicrossGame::load_campaign(void) {
    const uint8_t *data = save_data.campaign;
    if(data[0] != 0xC7 || data[1] != 1 ||
       data[6] > static_cast<uint8_t>(picross::core::CampaignClass::runecaster) ||
       data[8] > static_cast<uint8_t>(picross::core::CampaignRelic::ember_heart) ||
       (data[7] & 0xF1) != 0 || data[9] > 1 || data[16] > 1) return;
    campaign_profile.gold = data[2] | (static_cast<uint16_t>(data[3]) << 8);
    campaign_profile.best_floor = data[4] ? data[4] : 1;
    campaign_profile.boss_sigils = data[5];
    campaign_profile.selected_class = static_cast<picross::core::CampaignClass>(data[6]);
    campaign_profile.owned_relics = data[7];
    campaign_profile.equipped_relic = static_cast<picross::core::CampaignRelic>(data[8]);
    if(campaign_profile.equipped_relic != picross::core::CampaignRelic::none &&
       !(campaign_profile.owned_relics & (1u << static_cast<uint8_t>(campaign_profile.equipped_relic))))
        campaign_profile.equipped_relic = picross::core::CampaignRelic::none;
    campaign_active = data[9] != 0;
    campaign_run.floor = data[10] ? data[10] : 1;
    campaign_run.hearts = data[11]; campaign_run.max_hearts = data[12];
    campaign_run.free_hints = data[13]; campaign_run.ward_charges = data[14];
    campaign_run.reward_multiplier_halves = data[15] ? data[15] : 2;
    campaign_run.between_floors = data[16] != 0;
    if(campaign_run.max_hearts == 0 || campaign_run.hearts > campaign_run.max_hearts ||
       campaign_run.max_hearts > 5) {
        campaign_active = false;
        campaign_run = {};
    }
}
