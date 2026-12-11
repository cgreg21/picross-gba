#include "test_common.h"

void test_campaign(void) {
    using namespace picross::core;
    CampaignProfile profile{};
    CampaignRun run{};
    CampaignReward reward{};
    bool defeated = false;

    picross_campaign_profile_reset(&profile);
    assert(profile.gold == 80 && profile.best_floor == 1);
    assert(profile.selected_class == CampaignClass::prospector);
    assert(!picross_campaign_select_class(&profile, true, CampaignClass::warden));
    assert(picross_campaign_select_class(&profile, false, CampaignClass::warden));
    assert(picross_campaign_select_class(&profile, false, CampaignClass::prospector));
    assert(picross_campaign_start(&profile, &run));
    assert(run.floor == 1 && run.hearts == 3 && run.max_hearts == 3);
    assert(!run.between_floors);

    profile.gold = 120;
    assert(picross_campaign_buy_relic(&profile, NULL, CampaignRelic::mithril_pickaxe));
    assert(profile.gold == 0 && profile.equipped_relic == CampaignRelic::mithril_pickaxe);
    assert(!picross_campaign_buy_relic(&profile, NULL, CampaignRelic::mithril_pickaxe));
    assert(!picross_campaign_buy_boost(&profile, &run, CampaignBoost::rune_hint));

    profile.gold = 200;
    profile.equipped_relic = CampaignRelic::none;
    assert(picross_campaign_complete_floor(&profile, &run, 10, Difficulty::hard, &reward));
    assert(reward.floor == 1 && !reward.boss);
    assert(reward.gold == 36); // (10 + 10 + 2 + 8) * 1.2, rounded
    assert(profile.gold == 236 && run.floor == 2 && run.between_floors);
    assert(run.hearts == 3);

    assert(picross_campaign_buy_boost(&profile, &run, CampaignBoost::rune_hint));
    assert(run.free_hints == 1 && profile.gold == 211);
    assert(picross_campaign_buy_boost(&profile, &run, CampaignBoost::iron_ward));
    assert(run.ward_charges == 1 && profile.gold == 176);
    assert(picross_campaign_apply_mistakes(&run, 2, &defeated));
    assert(run.ward_charges == 0 && run.hearts == 2 && !defeated);

    profile.selected_class = CampaignClass::warden;
    profile.equipped_relic = CampaignRelic::ember_heart;
    profile.owned_relics |= 1u << static_cast<uint8_t>(CampaignRelic::ember_heart);
    assert(picross_campaign_start(&profile, &run));
    assert(run.hearts == 5 && run.max_hearts == 5);

    profile.selected_class = CampaignClass::runecaster;
    assert(picross_campaign_start(&profile, &run));
    assert(run.free_hints == 1);
    assert(picross_campaign_apply_mistakes(&run, 5, &defeated));
    assert(run.hearts == 0 && defeated);
    assert(!picross_campaign_apply_mistakes(&run, 1, &defeated));

    profile.selected_class = CampaignClass::prospector;
    profile.equipped_relic = CampaignRelic::none;
    profile.gold = 1000;
    run = {5, 2, 3, 0, 0, 2, false};
    assert(picross_campaign_complete_floor(&profile, &run, 15, Difficulty::easy, &reward));
    assert(reward.boss && reward.boss_sigils == 1 && reward.floor == 5);
    assert(profile.boss_sigils == 1 && profile.best_floor == 6);
    assert(run.floor == 6 && run.hearts == 3 && run.reward_multiplier_halves == 2);
    assert(picross_campaign_buy_relic(&profile, &run, CampaignRelic::rune_compass));
    assert(profile.equipped_relic == CampaignRelic::rune_compass);
    assert(picross_campaign_equip_relic(&profile, &run, CampaignRelic::mithril_pickaxe));
    assert(profile.equipped_relic == CampaignRelic::mithril_pickaxe);
    assert(picross_campaign_buy_boost(&profile, &run, CampaignBoost::lucky_ore));
}

void test_campaign_floor_config(void) {
    using namespace picross::core;
    uint8_t size = 0;
    Difficulty difficulty = Difficulty::medium;
    picross_campaign_floor_config(1, &size, &difficulty);
    assert(size == 5 && difficulty == Difficulty::easy);
    picross_campaign_floor_config(4, &size, &difficulty);
    assert(size == 5 && difficulty == Difficulty::medium);
    picross_campaign_floor_config(5, &size, &difficulty);
    assert(size == 10 && difficulty == Difficulty::hard);
    picross_campaign_floor_config(14, &size, &difficulty);
    assert(size == 15 && difficulty == Difficulty::medium);
    picross_campaign_floor_config(21, &size, &difficulty);
    assert(size == 20 && difficulty == Difficulty::medium);
    picross_campaign_floor_config(2, NULL, NULL);

    uint32_t a = picross_campaign_seed(1, 1, 5, Difficulty::easy);
    assert(a == picross_campaign_seed(1, 1, 5, Difficulty::easy));
    assert(a != picross_campaign_seed(2, 1, 5, Difficulty::easy));
    assert(a != picross_campaign_seed(1, 2, 5, Difficulty::easy));
}
