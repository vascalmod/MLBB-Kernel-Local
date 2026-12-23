#ifndef NAZG_FEATURES_H
#define NAZG_FEATURES_H

#include <string>

namespace Features {
    namespace ESP {
        bool esp_line = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Line"));
        bool esp_box = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Box"));
        bool esp_heroName = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Hero Name"));
        bool esp_cooldown = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Cooldown"));
        bool esp_health = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Health"));
        bool esp_360_alert = g_Preferences.get<bool>(AY_OBFUSCATE("ESP 360 Alert"));
        bool esp_recall = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Recall Alert"));
        bool esp_self_visible = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Self Visible"));
        bool selena_trap_map = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Selena Trap Map"));
        bool selena_trap_minimap = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Selena Trap Minimap"));
        bool selena_arrow_map = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Selena Arrow Map"));
        bool selena_arrow_minimap = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Selena Arrow Minimap"));
        bool diggie_alarm_bomb_alert = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Diggie Alarm Bomb Alert"));
        bool moskov_ultimate_map = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Moskov Ultimate Map"));
        bool moskov_ultimate_minimap = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Moskov Ultimate Minimap"));
        bool novaria_skill2_map = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Novaria Skill 2 Map"));
        bool novaria_skill2_minimap = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Novaria Skill 2 Minimap"));

        bool esp_minions = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Minions"));
        bool esp_creepName = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Creep Name"));
        bool esp_creepHealth = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Creep HP"));
        bool esp_creepHPText = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Creep HP Text"));
        bool esp_creep_alert = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Turtle/Lord Alert"));
        // Lord/Turtle warning scale: 1.0 = stock size (menu "Alert Size" slider).
        float creep_alert_size = g_Preferences.get<float>(AY_OBFUSCATE("Turtle/Lord Alert Size")) != 0.0f ? g_Preferences.get<float>(AY_OBFUSCATE("Turtle/Lord Alert Size")) : 1.0f;

    }
    namespace FOV {
        bool active = false;
        float origin = 0.0f;
        int target = g_Preferences.get<int>(AY_OBFUSCATE("DroneSlider"));
    }
    namespace Minimap {
        bool enable = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Icon"));
        bool monsters = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Monsters"));
        bool minions_dot = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Minions Dot"));
        bool show_ids = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Show IDs"));
        bool recall = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Recall"));
        float id_text_size = g_Preferences.get<float>(AY_OBFUSCATE("Minimap ID Text Size")) != 0.0f ? g_Preferences.get<float>(AY_OBFUSCATE("Minimap ID Text Size")) : 11.0f;
        bool hide_border = g_Preferences.get<bool>(AY_OBFUSCATE("Hide Border"));
        int size = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_size"));
        int icon_size = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_icon_size"));
        int monster_dot = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_monster_dot"));
        int mon_x = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_mon_x"));
        int mon_y = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_mon_y"));
        int resp_x = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_resp_x"));
        int resp_y = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_resp_y"));
        int serp_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Serp_x"));
        int serp_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Serp_y"));
        int fiend_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Fiend_x"));
        int fiend_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Fiend_y"));
        int rock_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Rock_x"));
        int rock_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Rock_y"));
        int cram_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Cram_x"));
        int cram_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Cram_y"));
        int liz_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Liz_x"));
        int liz_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Liz_y"));
        int crab_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Crab_x"));
        int crab_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Crab_y"));
        int position = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_position"));
        int pos_x = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_pos_x"));
        int pos_y = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_pos_y"));
        // Per-monster respawn-time filter. Default OFF on fresh installs.
        bool resp_lord = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Lord"));
        bool resp_turtle = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Turtle"));
        bool resp_lithowanderer = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Lithowanderer"));
        bool resp_fiend = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Fiend"));
        bool resp_serpent = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Serpent"));
        bool resp_crab = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Crab"));
        bool resp_rockursa = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Rockursa"));
        bool resp_lizard = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Lizard"));
        bool resp_crammer = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Crammer"));
    }

    namespace Skill {
        bool auto_retri = g_Preferences.get<bool>(AY_OBFUSCATE("Auto Retri"));
        bool retri_switch = g_Preferences.get<bool>(AY_OBFUSCATE("Retri Switch"));
        bool retri_near_enemy = g_Preferences.get<bool>(AY_OBFUSCATE("Retri Near Enemy"));
        float retri_enemy_distance = g_Preferences.get<float>(AY_OBFUSCATE("Retri Enemy Distance")) != 0.0f ? g_Preferences.get<float>(AY_OBFUSCATE("Retri Enemy Distance")) : 9.0f;
        bool retri_switch_active;
        int btn_alpha = g_Preferences.has(AY_OBFUSCATE("Retri Button Alpha")) ? g_Preferences.get<int>(AY_OBFUSCATE("Retri Button Alpha")) : 255;
        bool trigger_lord = g_Preferences.get<bool>(AY_OBFUSCATE("Lord"));
        bool trigger_turtle = g_Preferences.get<bool>(AY_OBFUSCATE("Turtle"));
        bool trigger_fiend = g_Preferences.get<bool>(AY_OBFUSCATE("Fiend(Red Buff)"));
        bool trigger_serpent = g_Preferences.get<bool>(AY_OBFUSCATE("Serpent(Blue Buff)"));
        bool trigger_lizard = g_Preferences.get<bool>(AY_OBFUSCATE("Lizard"));
        bool trigger_crammer = g_Preferences.get<bool>(AY_OBFUSCATE("Crammer"));
        bool trigger_rockursa = g_Preferences.get<bool>(AY_OBFUSCATE("Rockursa"));
        bool trigger_crab = g_Preferences.get<bool>(AY_OBFUSCATE("Crab"));
        bool trigger_lithowanderer = g_Preferences.get<bool>(AY_OBFUSCATE("Lithowanderer"));
    }

    // Esp Panel tracker (ultimate + battle spell).
    namespace Item {
        bool enable = g_Preferences.get<bool>(AY_OBFUSCATE("Item ESP"));
        bool ult = g_Preferences.get<bool>(AY_OBFUSCATE("Item Ult"));
        bool spell = g_Preferences.get<bool>(AY_OBFUSCATE("Item Spell"));
        float intel_icon_size = g_Preferences.get<float>(AY_OBFUSCATE("Intel Icon Size")) != 0.0f ? g_Preferences.get<float>(AY_OBFUSCATE("Intel Icon Size")) : 40.0f;
        // Top-right row offsets (dp; scaled at draw time). 0 = default anchor.
        float intel_offset_x = g_Preferences.get<float>(AY_OBFUSCATE("Intel Offset X"));
        float intel_offset_y = g_Preferences.get<float>(AY_OBFUSCATE("Intel Offset Y"));
    }

    // Re-read every persisted toggle. Namespace globals freeze at static-init
    // (pre-main, pre-SetFile) — call once from main after SetFile so the menu
    // obeys the file instead of defaults.
    inline void Load() {
        ESP::esp_line = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Line"));
        ESP::esp_box = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Box"));
        ESP::esp_heroName = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Hero Name"));
        ESP::esp_cooldown = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Cooldown"));
        ESP::esp_health = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Health"));
        ESP::esp_360_alert = g_Preferences.get<bool>(AY_OBFUSCATE("ESP 360 Alert"));
        ESP::esp_recall = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Recall Alert"));
        ESP::esp_self_visible = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Self Visible"));
        ESP::selena_trap_map = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Selena Trap Map"));
        ESP::selena_trap_minimap = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Selena Trap Minimap"));
        ESP::selena_arrow_map = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Selena Arrow Map"));
        ESP::selena_arrow_minimap = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Selena Arrow Minimap"));
        ESP::diggie_alarm_bomb_alert = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Diggie Alarm Bomb Alert"));
        ESP::moskov_ultimate_map = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Moskov Ultimate Map"));
        ESP::moskov_ultimate_minimap = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Moskov Ultimate Minimap"));
        ESP::novaria_skill2_map = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Novaria Skill 2 Map"));
        ESP::novaria_skill2_minimap = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Novaria Skill 2 Minimap"));
        ESP::esp_minions = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Minions"));
        ESP::esp_creepName = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Creep Name"));
        ESP::esp_creepHealth = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Creep HP"));
        ESP::esp_creepHPText = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Creep HP Text"));
        ESP::esp_creep_alert = g_Preferences.get<bool>(AY_OBFUSCATE("ESP Turtle/Lord Alert"));
        {
            float cas = g_Preferences.get<float>(AY_OBFUSCATE("Turtle/Lord Alert Size"));
            ESP::creep_alert_size = cas != 0.0f ? cas : 1.0f;
        }
        FOV::target = g_Preferences.get<int>(AY_OBFUSCATE("DroneSlider"));
        FOV::active = FOV::target > 0;
        Minimap::enable = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Icon"));
        Minimap::monsters = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Monsters"));
        Minimap::minions_dot = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Minions Dot"));
        Minimap::show_ids = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Show IDs"));
        Minimap::recall = g_Preferences.get<bool>(AY_OBFUSCATE("Minimap Recall"));
        {
            float its = g_Preferences.get<float>(AY_OBFUSCATE("Minimap ID Text Size"));
            Minimap::id_text_size = its != 0.0f ? its : 11.0f;
        }
        Minimap::hide_border = g_Preferences.get<bool>(AY_OBFUSCATE("Hide Border"));
        Minimap::size = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_size"));
        Minimap::icon_size = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_icon_size"));
        Minimap::monster_dot = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_monster_dot"));
        Minimap::mon_x = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_mon_x"));
        Minimap::mon_y = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_mon_y"));
        Minimap::resp_x = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_resp_x"));
        Minimap::resp_y = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_resp_y"));
        Minimap::serp_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Serp_x"));
        Minimap::serp_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Serp_y"));
        Minimap::fiend_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Fiend_x"));
        Minimap::fiend_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Fiend_y"));
        Minimap::rock_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Rock_x"));
        Minimap::rock_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Rock_y"));
        Minimap::cram_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Cram_x"));
        Minimap::cram_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Cram_y"));
        Minimap::liz_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Liz_x"));
        Minimap::liz_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Liz_y"));
        Minimap::crab_x = g_Preferences.get<int>(AY_OBFUSCATE("MM_Crab_x"));
        Minimap::crab_y = g_Preferences.get<int>(AY_OBFUSCATE("MM_Crab_y"));
        Minimap::position = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_position"));
        Minimap::pos_x = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_pos_x"));
        Minimap::pos_y = g_Preferences.get<int>(AY_OBFUSCATE("Minimap_pos_y"));
        Minimap::resp_lord = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Lord"));
        Minimap::resp_turtle = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Turtle"));
        Minimap::resp_lithowanderer = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Lithowanderer"));
        Minimap::resp_fiend = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Fiend"));
        Minimap::resp_serpent = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Serpent"));
        Minimap::resp_crab = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Crab"));
        Minimap::resp_rockursa = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Rockursa"));
        Minimap::resp_lizard = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Lizard"));
        Minimap::resp_crammer = g_Preferences.get<bool>(AY_OBFUSCATE("MM Respawn Crammer"));
        Skill::auto_retri = g_Preferences.get<bool>(AY_OBFUSCATE("Auto Retri"));
        Skill::retri_switch = g_Preferences.get<bool>(AY_OBFUSCATE("Retri Switch"));
        Skill::retri_near_enemy = g_Preferences.get<bool>(AY_OBFUSCATE("Retri Near Enemy"));
        {
            float d = g_Preferences.get<float>(AY_OBFUSCATE("Retri Enemy Distance"));
            Skill::retri_enemy_distance = d != 0.0f ? d : 9.0f;
        }
        Skill::btn_alpha = g_Preferences.has(AY_OBFUSCATE("Retri Button Alpha")) ? g_Preferences.get<int>(AY_OBFUSCATE("Retri Button Alpha")) : 255;
        Skill::trigger_lord = g_Preferences.get<bool>(AY_OBFUSCATE("Lord"));
        Skill::trigger_turtle = g_Preferences.get<bool>(AY_OBFUSCATE("Turtle"));
        Skill::trigger_fiend = g_Preferences.get<bool>(AY_OBFUSCATE("Fiend(Red Buff)"));
        Skill::trigger_serpent = g_Preferences.get<bool>(AY_OBFUSCATE("Serpent(Blue Buff)"));
        Skill::trigger_lizard = g_Preferences.get<bool>(AY_OBFUSCATE("Lizard"));
        Skill::trigger_crammer = g_Preferences.get<bool>(AY_OBFUSCATE("Crammer"));
        Skill::trigger_rockursa = g_Preferences.get<bool>(AY_OBFUSCATE("Rockursa"));
        Skill::trigger_crab = g_Preferences.get<bool>(AY_OBFUSCATE("Crab"));
        Skill::trigger_lithowanderer = g_Preferences.get<bool>(AY_OBFUSCATE("Lithowanderer"));
        Item::enable = g_Preferences.get<bool>(AY_OBFUSCATE("Item ESP"));
        Item::ult = g_Preferences.get<bool>(AY_OBFUSCATE("Item Ult"));
        Item::spell = g_Preferences.get<bool>(AY_OBFUSCATE("Item Spell"));
        {
            float iis = g_Preferences.get<float>(AY_OBFUSCATE("Intel Icon Size"));
            Item::intel_icon_size = iis != 0.0f ? iis : 40.0f;
        }
        Item::intel_offset_x = g_Preferences.get<float>(AY_OBFUSCATE("Intel Offset X"));
        Item::intel_offset_y = g_Preferences.get<float>(AY_OBFUSCATE("Intel Offset Y"));
    }
}

#endif
