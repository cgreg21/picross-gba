#include <stdint.h>
#include <stdbool.h>
#include "picross_game.h"
#include "picross_butano.h"
#include "picross_game_style.h"

void PicrossGame::run() {
    bool redraw = true;
    bool update_game = false;
    picross::butano::init();
    picross::core::picross_campaign_profile_reset(&campaign_profile);
    picross::save::read(save_data);
    load();
    load_campaign();
    if(!picross::core::picross_stats_decode(save_data.stats, sizeof(save_data.stats), &player_stats))
        picross::core::picross_stats_reset(&player_stats);
    prepare_puzzle();

    while(1) {
        if(screen==SCREEN_PLAY) ++elapsed_frames;
        uint16_t keys=picross::butano::keys_down();
        Screen previous_screen=screen;
        update_game = false;

        switch(screen) {
        case SCREEN_TITLE:
            if(keys&KEY_UP)menu_index=(menu_index+6)%7;
            if(keys&KEY_DOWN)menu_index=(menu_index+1)%7;
            if(keys&KEY_A) {
                switch(menu_index) {
                case 0:
                    elapsed_frames=0;
                    clear_history();
                    grid_size=grid_sizes[size_index];
                    prepare_puzzle();
                    reset_board();
                    screen=SCREEN_PLAY;
                    break;
                case 1:
                    if(saved) {
                        elapsed_frames=0;
                        clear_history();
                        load();
                        prepare_puzzle();
                        screen=SCREEN_PLAY;
                    }
                    break;
                case 2: screen=SCREEN_CAMPAIGN; break;
                case 3: screen=SCREEN_STATS; break;
                case 4: screen=SCREEN_RULES; break;
                case 5: screen=SCREEN_OPTIONS; break;
                case 6: screen=SCREEN_CREDITS; break;
                default: break;
                }
            }
            if(keys&KEY_START) {
                elapsed_frames=0;
                menu_index=0;
                clear_history();
                grid_size=grid_sizes[size_index];
                prepare_puzzle();
                reset_board();
                screen=SCREEN_PLAY;
            }
            if(keys)redraw=true;
            break;
        case SCREEN_PLAY:
            if(keys) {
                input_game(keys);
                update_game = true;
            }
            break;
        case SCREEN_OPTIONS:
            if(keys&KEY_LEFT)size_index=(size_index+3)%4;
            if(keys&KEY_RIGHT)size_index=(size_index+1)%4;
            if(keys&KEY_UP) difficulty=static_cast<picross::core::Difficulty>((static_cast<uint8_t>(difficulty)+2)%3);
            if(keys&KEY_DOWN) difficulty=static_cast<picross::core::Difficulty>((static_cast<uint8_t>(difficulty)+1)%3);
            if(keys&(KEY_LEFT|KEY_RIGHT|KEY_UP|KEY_DOWN)) {
                grid_size=grid_sizes[size_index];
                prepare_puzzle();
            }
            if(keys&KEY_B)screen=SCREEN_TITLE;
            if(keys)redraw=true;
            break;
        case SCREEN_CREDITS:
            if(keys&KEY_B)screen=SCREEN_TITLE;
            if(keys)redraw=true;
            break;
        case SCREEN_STATS:
        case SCREEN_RULES:
            if(keys&KEY_B)screen=SCREEN_TITLE;
            if(keys)redraw=true;
            break;
        case SCREEN_CAMPAIGN:
            if(keys&KEY_LEFT || keys&KEY_RIGHT) {
                int selected = static_cast<int>(campaign_profile.selected_class);
                selected = (selected + ((keys&KEY_RIGHT) ? 1 : 2)) % 3;
                if(picross::core::picross_campaign_select_class(&campaign_profile, campaign_active,
                    static_cast<picross::core::CampaignClass>(selected))) save();
                redraw = true;
            }
            if(keys&KEY_A) {
                if(campaign_active) {
                    if(campaign_run.between_floors) start_campaign_floor();
                    else screen = SCREEN_PLAY;
                } else if(picross::core::picross_campaign_start(&campaign_profile, &campaign_run)) {
                    campaign_active = true;
                    start_campaign_floor();
                    save();
                }
                redraw = true;
            }
            if(keys&KEY_B) { screen=SCREEN_TITLE; save(); }
            if(keys)redraw=true;
            break;
        case SCREEN_PAUSE:
            if(keys&KEY_START)screen=SCREEN_PLAY;
            if(keys&KEY_B)screen=SCREEN_TITLE;
            break;
        case SCREEN_WIN:
            if(keys&(KEY_START|KEY_A))next_puzzle();
            if(keys&KEY_B)screen=SCREEN_TITLE;
            break;
        }

        if(screen!=previous_screen)redraw=true;
        if(update_game && screen==SCREEN_PLAY && !redraw) draw_game_updates();
        if(redraw) {
            switch(screen) {
            case SCREEN_TITLE: draw_title(); break;
            case SCREEN_OPTIONS: draw_options(); break;
            case SCREEN_CREDITS: draw_credits(); break;
            case SCREEN_CAMPAIGN: draw_campaign(); break;
            case SCREEN_STATS: draw_stats(); break;
            case SCREEN_RULES: draw_rules(); break;
            case SCREEN_PLAY:
                if(previous_screen==SCREEN_TITLE)clear(BG);
                draw_game();
                break;
            case SCREEN_PAUSE: draw_overlay("PAUSED","START RESUME"); break;
            case SCREEN_WIN:
                draw_overlay(campaign_active ? "FLOOR CLEARED" : "WELL DONE",
                    campaign_active ? "A DESCEND  B MENU" : "START NEXT FLOOR");
                if(campaign_active) {
                    number(105, 100, campaign_reward.gold, GOLD);
                    text(132, 100, "GOLD", TEXT, 1);
                }
                break;
            default: break;
            }
            redraw=false;
        }
        picross::butano::update();
    }
}
