#include <string.h>
#include "picross_game.h"

namespace core = picross::core;
namespace save = picross::save;

namespace {

constexpr uint8_t CAMPAIGN_MAGIC = 0xC7;
constexpr uint8_t CAMPAIGN_VERSION = 1;

uint8_t* slot_bytes(save::Data& data, bool free_play)
{
    return free_play ? data.bytes : data.run_board;
}

const uint8_t* slot_bytes(const save::Data& data, bool free_play)
{
    return free_play ? data.bytes : data.run_board;
}

uint16_t read16(const uint8_t* data)
{
    return static_cast<uint16_t>(data[0] | (data[1] << 8));
}

void write16(uint8_t* data, uint16_t value)
{
    data[0] = static_cast<uint8_t>(value);
    data[1] = static_cast<uint8_t>(value >> 8);
}

}

void PicrossGame::load_all()
{
    save::read(save_data);
    if(! core::picross_stats_decode(save_data.stats, sizeof(save_data.stats), &stats))
    {
        core::picross_stats_reset(&stats);
    }

    load_campaign();
    load_extra();
}

void PicrossGame::save()
{
    if(puzzle_active)
    {
        store_slot();
    }

    store_campaign();
    core::picross_stats_encode(&stats, save_data.stats, sizeof(save_data.stats));
    store_extra();
    save::write(save_data);
}

bool PicrossGame::slot_valid(Mode slot_mode, uint8_t* index) const
{
    const uint8_t* data = slot_bytes(save_data, slot_mode == FREE);
    uint8_t slot_size = data[3];
    bool valid = data[0] == PICROSS_SAVE_MAGIC &&
            (slot_size == 5 || slot_size == 10 || slot_size == 15 || slot_size == 20) &&
            data[4] <= static_cast<uint8_t>(core::Difficulty::hard);
    if(valid && index)
    {
        *index = data[1];
    }

    return valid;
}

void PicrossGame::clear_slot(Mode slot_mode)
{
    slot_bytes(save_data, slot_mode == FREE)[0] = 0;
}

void PicrossGame::queue_next_free()
{
    // The next free play puzzle waits in the slot with an empty board
    // (unknown cells encode as zero bits).
    static constexpr uint8_t sizes[4] = {5, 10, 15, 20};
    uint8_t* data = save_data.bytes;
    memset(data, 0, PICROSS_SAVE_DATA_SIZE);
    data[0] = PICROSS_SAVE_MAGIC;
    data[1] = static_cast<uint8_t>(puzzle_index + 1);
    data[3] = sizes[option_size];
    data[4] = option_difficulty;

    uint8_t* extra = save_data.extra;
    write16(extra + save::EXTRA_SECONDS, 0);
    extra[save::EXTRA_HINTS] = 0;
    extra[save::EXTRA_CURSOR] = 0;
    extra[save::EXTRA_CURSOR + 1] = 0;
}

void PicrossGame::erase_all()
{
    memset(&save_data, 0xFF, sizeof(save_data));
    core::picross_stats_reset(&stats);
    core::picross_campaign_profile_reset(&profile);
    expedition = {};
    expedition_active = false;
    puzzle_active = false;
    nonce = 0;
    option_size = 0;
    option_difficulty = 0;
    load_extra();
    save();
}

void PicrossGame::load_campaign()
{
    core::picross_campaign_profile_reset(&profile);
    expedition = {};
    expedition_active = false;

    const uint8_t* data = save_data.campaign;
    if(data[0] != CAMPAIGN_MAGIC || data[1] != CAMPAIGN_VERSION ||
            data[6] > static_cast<uint8_t>(core::CampaignClass::runecaster) ||
            data[8] > static_cast<uint8_t>(core::CampaignRelic::ember_heart) ||
            (data[7] & 0xF1) != 0 || data[9] > 1 || data[16] > 1)
    {
        return;
    }

    profile.gold = read16(data + 2);
    profile.best_floor = data[4] ? data[4] : 1;
    profile.boss_sigils = data[5];
    profile.selected_class = static_cast<core::CampaignClass>(data[6]);
    profile.owned_relics = data[7];
    profile.equipped_relic = static_cast<core::CampaignRelic>(data[8]);
    if(! (profile.owned_relics & (1u << data[8])))
    {
        profile.equipped_relic = core::CampaignRelic::none;
    }

    expedition_active = data[9] != 0;
    expedition.floor = data[10] ? data[10] : 1;
    expedition.hearts = data[11];
    expedition.max_hearts = data[12];
    expedition.free_hints = data[13];
    expedition.ward_charges = data[14];
    expedition.reward_multiplier_halves = data[15] ? data[15] : 2;
    expedition.between_floors = data[16] != 0;
    if(expedition.max_hearts == 0 || expedition.max_hearts > 5 || expedition.hearts == 0 ||
            expedition.hearts > expedition.max_hearts)
    {
        expedition_active = false;
        expedition = {};
    }
}

void PicrossGame::store_campaign()
{
    uint8_t* data = save_data.campaign;
    data[0] = CAMPAIGN_MAGIC;
    data[1] = CAMPAIGN_VERSION;
    write16(data + 2, profile.gold);
    data[4] = profile.best_floor;
    data[5] = profile.boss_sigils;
    data[6] = static_cast<uint8_t>(profile.selected_class);
    data[7] = profile.owned_relics;
    data[8] = static_cast<uint8_t>(profile.equipped_relic);
    data[9] = expedition_active ? 1 : 0;
    data[10] = expedition.floor;
    data[11] = expedition.hearts;
    data[12] = expedition.max_hearts;
    data[13] = expedition.free_hints;
    data[14] = expedition.ward_charges;
    data[15] = expedition.reward_multiplier_halves;
    data[16] = expedition.between_floors ? 1 : 0;
}

void PicrossGame::load_extra()
{
    uint8_t* extra = save_data.extra;
    if(extra[save::EXTRA_MAGIC] != save::EXTRA_MAGIC_VALUE ||
            extra[save::EXTRA_VERSION] != save::EXTRA_VERSION_VALUE)
    {
        // Older or blank save: per-puzzle extras start from zero.
        memset(extra, 0, sizeof(save_data.extra));
        extra[save::EXTRA_MAGIC] = save::EXTRA_MAGIC_VALUE;
        extra[save::EXTRA_VERSION] = save::EXTRA_VERSION_VALUE;
    }

    nonce = static_cast<uint32_t>(read16(extra + save::EXTRA_NONCE)) |
            (static_cast<uint32_t>(read16(extra + save::EXTRA_NONCE + 2)) << 16);
    option_size = extra[save::EXTRA_OPTION_SIZE] <= 3 ? extra[save::EXTRA_OPTION_SIZE] : 0;
    option_difficulty = extra[save::EXTRA_OPTION_DIFFICULTY] <= 2 ? extra[save::EXTRA_OPTION_DIFFICULTY] : 0;
    audio_mute = extra[save::EXTRA_OPTION_AUDIO] & (save::AUDIO_MUTE_MUSIC | save::AUDIO_MUTE_SOUNDS);
    apply_audio();
}

void PicrossGame::store_extra()
{
    uint8_t* extra = save_data.extra;
    extra[save::EXTRA_MAGIC] = save::EXTRA_MAGIC_VALUE;
    extra[save::EXTRA_VERSION] = save::EXTRA_VERSION_VALUE;
    write16(extra + save::EXTRA_NONCE, static_cast<uint16_t>(nonce));
    write16(extra + save::EXTRA_NONCE + 2, static_cast<uint16_t>(nonce >> 16));
    extra[save::EXTRA_OPTION_SIZE] = option_size;
    extra[save::EXTRA_OPTION_DIFFICULTY] = option_difficulty;
    extra[save::EXTRA_OPTION_AUDIO] = audio_mute;
}

bool PicrossGame::load_slot()
{
    uint8_t index = 0;
    uint8_t stored_mistakes = 0;
    uint8_t stored_size = 0;
    uint8_t stored_difficulty = 0;
    if(! core::picross_save_decode(slot_bytes(save_data, mode == FREE), PICROSS_SAVE_DATA_SIZE,
            &index, &stored_mistakes, &stored_size, &stored_difficulty, &board[0][0], MAX))
    {
        return false;
    }

    int m = mode == FREE ? 0 : 1;
    const uint8_t* extra = save_data.extra;
    puzzle_index = index;
    mistakes = stored_mistakes;
    grid_size = stored_size;
    difficulty = static_cast<core::Difficulty>(stored_difficulty);
    frames = static_cast<uint32_t>(read16(extra + save::EXTRA_SECONDS + m * 2)) * 60;
    hints = extra[save::EXTRA_HINTS + m];
    cursor_x = extra[save::EXTRA_CURSOR + m * 2];
    cursor_y = extra[save::EXTRA_CURSOR + m * 2 + 1];
    if(cursor_x >= grid_size || cursor_y >= grid_size)
    {
        cursor_x = 0;
        cursor_y = 0;
    }

    return true;
}

void PicrossGame::store_slot()
{
    int m = mode == FREE ? 0 : 1;
    uint8_t* extra = save_data.extra;
    core::picross_save_encode(slot_bytes(save_data, mode == FREE), PICROSS_SAVE_DATA_SIZE, puzzle_index,
            mistakes, grid_size, static_cast<uint8_t>(difficulty), &board[0][0], MAX);
    write16(extra + save::EXTRA_SECONDS + m * 2, static_cast<uint16_t>(elapsed_seconds()));
    extra[save::EXTRA_HINTS + m] = hints;
    extra[save::EXTRA_CURSOR + m * 2] = cursor_x;
    extra[save::EXTRA_CURSOR + m * 2 + 1] = cursor_y;
}
