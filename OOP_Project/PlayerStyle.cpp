#define NOMINMAX
#include "PlayerStyle.h"
#include <windows.h>
#include <commdlg.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <numeric>
#include <ctime>
#include <cstdlib>
#pragma comment(lib, "Comdlg32.lib")

namespace
{
bool readRow(std::istream &in, std::array<std::string, 10> &fields)
{
    fields = {};
    bool quoted = false;
    size_t col = 0;
    char c;
    while (in.get(c))
    {
        if (c == '"')
        {
            if (quoted && in.peek() == '"')
            {
                in.get();
                fields[col] += '"';
            }
            else
                quoted = !quoted;
        }
        else if (!quoted && c == ',')
        {
            if (++col >= fields.size())
                return false;
        }
        else if (!quoted && (c == '\n' || c == '\r'))
        {
            if (c == '\r' && in.peek() == '\n')
                in.get();
            return col == 9;
        }
        else
        {
            if (fields[col].size() > 8192)
                return false;
            fields[col] += c;
        }
    }
    return col == 9 && !quoted;
}
void writeRow(std::ostream &out, const std::array<std::string, 10> &r)
{
    for (size_t i = 0; i < r.size(); ++i)
    {
        if (i)
            out << ',';
        if (r[i].find_first_of(",\"\n\r") == std::string::npos)
            out << r[i];
        else
        {
            out << '"';
            for (char c : r[i])
            {
                if (c == '"')
                    out << '"';
                out << c;
            }
            out << '"';
        }
    }
    out << '\n';
}
} // namespace

std::filesystem::path PlayerStyle::dataDirectory()
{
    wchar_t dir[32768]{};
    const auto size = GetEnvironmentVariableW(L"LOCALAPPDATA", dir, 32768);
    auto p = (size > 0 && size < 32768 ? std::filesystem::path(dir) : std::filesystem::temp_directory_path()) /
             "OOP_Project";
    std::error_code ec;
    std::filesystem::create_directories(p, ec);
    return p;
}

bool PlayerStyle::load(const std::filesystem::path &path)
{
    std::ifstream in(path);
    std::vector<Row> table;
    Row r;
    const Row header = {"parameter_id", "category", "parameter_name", "value",     "weight",
                        "min_val",      "max_val",  "unit",           "data_type", "description"};
    if (!readRow(in, r) || r != header)
        return false;
    table.push_back(r);
    int oldSessions = 0;
    double oldMinutes = 0;
    std::map<std::string, std::pair<double, long>> learned;
    while (in.peek() != EOF)
    {
        if (!readRow(in, r) || r[0].rfind("PSP_", 0) != 0 || r[2].empty() || table.size() > 1024)
            return false;
        try
        {
            double w = std::stod(r[4]);
            if (!std::isfinite(w) || w < 0 || w > 1)
                return false;
            if (r[2] == "session_count" && w > 0)
                oldSessions = std::clamp(int(std::stod(r[3])), 0, 100000);
            if (r[2] == "total_playtime_minutes" && w > 0)
                oldMinutes = std::max(0., std::stod(r[3]));
            if (r[1] != "METADATA" && w > 0)
            {
                double v = std::stod(r[3]);
                if (!std::isfinite(v))
                    return false;
                long n = std::clamp(long(w * 600), 1L, 600L);
                learned[r[2]] = {v * n, n};
            }
        }
        catch (...)
        {
            return false;
        }
        table.push_back(r);
    }
    if (table.size() < 2 || (!rows.empty() && rows.size() != table.size()))
        return false;
    if (!rows.empty())
        for (size_t i = 1; i < table.size(); ++i)
            if (rows[i][0] != table[i][0] || rows[i][2] != table[i][2])
                return false;
    rows.swap(table);
    samples.swap(learned);
    sessions = oldSessions;
    playedMinutes = oldMinutes;
    ticks = 0;
    return true;
}
bool PlayerStyle::save(const std::filesystem::path &path) const
{
    if (rows.empty())
        return false;
    auto tmp = path;
    tmp += ".tmp";
    std::ofstream out(tmp, std::ios::trunc);
    if (!out)
        return false;
    for (auto row : rows)
    {
        if (auto it = samples.find(row[2]); it != samples.end() && it->second.second > 0)
        {
            row[3] = std::to_string(it->second.first / it->second.second);
            row[4] = std::to_string(std::min(1., double(it->second.second) / 600.));
        }
        else if (row[2] == "player_alias")
        {
            row[3] = "Player";
            row[4] = "1";
        }
        else if (row[2] == "session_count")
        {
            row[3] = std::to_string(sessions);
            row[4] = "1";
        }
        else if (row[2] == "total_playtime_minutes")
        {
            row[3] = std::to_string(playedMinutes + ticks / 3600.);
            row[4] = "1";
        }
        else if (row[2] == "capture_timestamp")
        {
            row[3] = std::to_string(std::time(nullptr));
            row[4] = "1";
        }
        else if (row[2] == "game_version")
        {
            row[3] = "OOP-SFML-2";
            row[4] = "1";
        }
        else if (row[2] == "sample_quality_score")
        {
            row[3] = std::to_string(std::min(1., ticks / 3600.));
            row[4] = "1";
        }
        else if (row[2] == "profile_checksum")
        {
            unsigned hash = 2166136261u;
            for (const auto &[k, v] : samples)
            {
                for (unsigned char c : k)
                    hash = (hash ^ c) * 16777619u;
                hash = (hash ^ unsigned(std::abs(v.first) * 100)) * 16777619u;
            }
            std::ostringstream hex;
            hex << "0x" << std::hex << hash;
            row[3] = hex.str();
            row[4] = "1";
        }
        else if (row[2] == "profile_version")
        {
            row[3] = "1.0";
            row[4] = "1";
        }
        writeRow(out, row);
    }
    out.close();
    return out && MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
void PlayerStyle::record(const char *key, double v)
{
    auto &[sum, n] = samples[key];
    sum += v;
    ++n;
}
double PlayerStyle::value(const char *key, double def) const
{
    auto it = samples.find(key);
    if (it == samples.end() || !it->second.second)
        return def;
    double confidence = std::min(1., it->second.second / 120.);
    return def + (it->second.first / it->second.second - def) * confidence;
}
void PlayerStyle::observe(const StyleInput &a)
{
    record("base_walk_speed_ratio", std::abs(a.movement));
    record("right_side_advance_bias", a.movement > 0);
    record("backpedal_tendency", a.movement < 0);
    record("direction_change_rate", previousMove * a.movement < 0);
    previousMove = a.movement;
    record("jump_frequency", a.jump);
    record("trigger_hold_ratio", a.shoot);
    record("melee_frequency", a.knife);
    record("grenade_throw_frequency", a.grenade);
    record("shot_angle_diagonal_ratio", a.aim > 15 && a.aim < 75);
    record("shot_angle_upward_ratio", a.aim >= 75);
    record("weapon_switch_frequency", a.swap);
    record("cover_usage_ratio", a.cover);
    record("water_section_combat_ratio", a.biome == 2 && a.shoot);
    record("terrain_hug_tendency", !a.jump);
    record("move_attack_blend_ratio", a.movement != 0 && a.shoot);
    record("overall_aggression_index", a.shoot || a.knife || a.grenade);
    record("vehicle_board_eagerness", a.mounted);
    record("forward_lean_aggression", a.movement > 0 && a.shoot);
    record("input_overlap_ratio", int(a.jump) + a.shoot + (a.movement != 0) + a.knife > 1);
    if (a.threat)
        record("jump_evade_frequency", a.jump);
    if (a.shoot)
    {
        record("jump_attack_ratio", a.jump);
        record("melee_range_threshold_px", std::min(a.enemyDistance, 100.f));
    }
    ++ticks;
    const bool attack = a.shoot || a.knife || a.grenade;
    const bool engaged = a.enemyType >= 0;
    const bool retreat = a.movement < 0;
    const int actions = int(a.movement != 0) + a.jump + a.shoot + a.knife + a.grenade + a.swap;
    if (a.shoot)
    {
        ++burstTicks;
        if (!previous.shoot)
        {
            record("burst_interval_avg_ms", gapTicks * 1000. / 60);
            gapTicks = 0;
        }
    }
    else
    {
        ++gapTicks;
        if (burstTicks)
        {
            record("continuous_fire_duration_avg_ms", burstTicks * 1000. / 60);
            record("shot_burst_length_avg", std::max(1., burstTicks / 15.));
            burstTicks = 0;
        }
    }
    if (!actions)
        ++idleTicks;
    else if (idleTicks)
    {
        record("idle_duration_avg_ms", idleTicks * 1000. / 60);
        record("rest_interval_avg_ms", idleTicks * 1000. / 60);
        idleTicks = 0;
    }
    if (!a.ground)
        ++airTicks;
    else if (airTicks)
    {
        record("air_time_per_jump_ms", airTicks * 1000. / 60);
        airTicks = 0;
    }
    if (a.mounted)
        ++mountTicks;
    else if (mountTicks)
    {
        record("vehicle_use_duration_avg_ms", mountTicks * 1000. / 60);
        mountTicks = 0;
    }
    record("center_screen_affinity", 1 - std::min(1.f, std::abs(a.screenX - .5f) * 2));
    record("screen_edge_avoidance", a.screenX > .15f && a.screenX < .85f);
    record("vertical_layer_preference", a.altitude);
    record("high_ground_preference", a.altitude > .55f);
    record("turn_around_frequency", a.movement * previous.movement < 0);
    record("double_back_tendency", retreat && previous.movement > 0);
    record("diagonal_movement_ratio", a.movement != 0 && !a.ground);
    record("input_hold_vs_tap_ratio", a.shoot && previous.shoot);
    record("preemptive_shot_ratio", a.shoot && !engaged);
    record("off_center_fight_ratio", attack && std::abs(a.screenX - .5f) > .2);
    record("aerial_combat_ratio", attack && !a.ground);
    record("ceiling_fire_ratio", a.shoot && a.aim > 82);
    if (attack)
    {
        record("action_chain_avg_length", actions);
        record("grenade_vs_gun_preference", a.grenade);
        record("jump_shoot_land_combo_ratio", a.jump && a.shoot);
        record("hip_fire_ratio", a.aim < 8);
        record("stop_before_shoot_ratio", a.movement == 0);
        record("melee_followup_shot_ratio", previous.knife && a.shoot);
        record("grenade_gun_combo_ratio", previous.grenade && a.shoot);
        record("area_denial_shot_ratio", a.weapon == 2 || a.weapon == 3 || a.grenade);
        record("y_axis_combat_centroid", a.altitude);
    }
    if (a.threat)
    {
        record("ground_dodge_preference", a.ground && a.movement != 0);
        record("vertical_evasion_ratio", a.jump);
        record("attack_during_evasion_ratio", attack && a.movement != 0);
        record("panic_fire_tendency", a.shoot);
        record("vehicle_used_as_shield_ratio", a.mounted);
        record("dismount_under_fire_ratio", previous.mounted && !a.mounted);
    }
    if (engaged)
    {
        record("aggressive_pursuit_ratio", a.movement > 0 && attack);
        record("skip_minor_enemy_ratio", a.enemyType == 25 && !attack);
        record("short_range_weapon_bias", a.enemyDistance < 130 && a.knife);
        record("nearest_enemy_targeting", a.shoot);
        record("safe_zone_retreat_ratio", retreat && !a.threat);
        record("retreat_trigger_health_pct", retreat ? a.health : previous.health);
    }
    if (a.mounted)
    {
        record("slug_cannon_fire_rate", a.shoot);
        record("vehicle_retreat_tendency", retreat);
        record("submarine_slug_comfort", a.biome == 2);
    }
    if (a.health < .5f)
    {
        record("low_health_play_change_ratio", retreat);
        record("life_risk_for_items_ratio", a.supply);
        record("risky_pickup_ratio", a.supply && a.threat);
    }
    if (a.boss)
    {
        record("boss_distance_preference_px", a.enemyDistance);
        record("boss_retreat_frequency", retreat);
        record("boss_dps_over_safety_ratio", attack && !retreat);
        record("boss_grenade_reservation_ratio", !a.grenade && a.grenadeStock > 0);
    }
    if (a.weapon >= 0 && a.weapon < 5)
    {
        ++weaponUse[a.weapon];
        if (ticks % 60 == 0)
        {
            double entropy = 0;
            for (auto count : weaponUse)
                if (count)
                {
                    double prob = double(count) / ticks;
                    entropy -= prob * std::log2(prob);
                }
            record("weapon_type_entropy", entropy);
        }
    }
    record("incendiary_preference", a.weapon == 3);
    record("explosive_preference", a.weapon == 2 || a.grenade);
    record("spray_weapon_preference", a.weapon == 1);
    record("precision_weapon_preference", a.weapon == 4);
    if (a.nearby > 1)
        record("group_clear_tendency", a.grenade || a.weapon == 2);
    if (a.prisoner)
        record("hostage_clear_first_ratio", !engaged);
    if (a.supply)
        record("ammo_pickup_priority", a.ammo >= 0 && a.ammo < 10);
    if (a.lifeCount == 1)
        record("last_life_behavior_change", retreat || !attack);
    if (a.biome == 2)
        record("underwater_enemy_comfort", attack);
    if (a.cover)
        record("wall_hugging_tendency", a.movement == 0);
    previous = a;
    const char *weapons[] = {"pistol_usage_ratio", "heavy_machine_gun_preference", "rocket_launcher_preference",
                             "flame_shot_preference", "laser_gun_preference"};
    for (int i = 0; i < 5; ++i)
        record(weapons[i], a.weapon == i);
}
StyleInput PlayerStyle::imitate(float enemyX, bool threat)
{
    auto chance = [&](double p) { return std::generate_canonical<double, 24>(random) < std::clamp(p, 0., 1.); };
    StyleInput a;
    int dir = enemyX < 0 ? -1 : 1;
    a.movement = chance(value("base_walk_speed_ratio", .7))
                     ? (chance(value("backpedal_tendency", .12)) ? -dir : dir)
                     : 0;
    a.shoot = chance(value("trigger_hold_ratio", .35));
    a.knife = chance(value("melee_frequency", .05));
    a.jump = chance(value(threat ? "jump_evade_frequency" : "jump_frequency", .08));
    a.grenade = chance(value("grenade_throw_frequency", .01));
    a.aim = chance(value("shot_angle_upward_ratio", .05))    ? 85.f
            : chance(value("shot_angle_diagonal_ratio", .1)) ? 42.f
                                                             : 0.f;
    const char *weapons[] = {"pistol_usage_ratio", "heavy_machine_gun_preference", "rocket_launcher_preference",
                             "flame_shot_preference", "laser_gun_preference"};
    double preference[5];
    for (int i = 0; i < 5; ++i)
        preference[i] = std::clamp(value(weapons[i], i == 0 ? 1. : 0.), 0., 1.);
    a.weapon = std::discrete_distribution<int>(preference, preference + 5)(random);
    if (threat && chance(value("safe_zone_retreat_ratio", 0)))
        a.movement = -dir;
    if (threat && chance(value("panic_fire_tendency", 0)))
        a.shoot = true;
    if (std::abs(enemyX) < 90 && chance(value("short_range_weapon_bias", 0)))
        a.knife = true;
    return a;
}

std::filesystem::path chooseFingerprint(bool exporting)
{
    wchar_t filename[1024] = L"fingerprint.csv";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFile = filename;
    ofn.nMaxFile = 1024;
    ofn.lpstrFilter = L"Player style (*.csv)\0*.csv\0\0";
    ofn.lpstrDefExt = L"csv";
    ofn.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | (exporting ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return (exporting ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn)) ? std::filesystem::path(filename)
                                                                         : std::filesystem::path();
}

void EncounterMemory::load()
{
    std::ifstream in(PlayerStyle::dataDirectory() / "encounters-v2.txt");
    std::string tag;
    if (!(in >> tag) || tag != "ENCOUNTERS2")
        return;
    in >> expectedFinish >> averageMidpoint;
    for (auto &row : transitions)
        for (float &x : row)
        {
            in >> x;
            x *= .85f;
        }
    for (auto &x : occupancy)
    {
        in >> x;
        x *= .85f;
    }
    for (auto &row : sequenceGain)
        for (auto &gain : row)
        {
            in >> gain;
            gain *= .85f;
        }
    Death d;
    while (deaths.size() < 64 && in >> d.x >> d.health >> d.age >> d.weapon >> d.enemy >> d.biome >> d.nearby)
        deaths.push_back(d);
}
void EncounterMemory::save() const
{
    const auto dest = PlayerStyle::dataDirectory() / "encounters-v2.txt";
    auto tmp = dest;
    tmp += ".tmp";
    std::ofstream out(tmp);
    out << "ENCOUNTERS2 " << expectedFinish << ' ' << averageMidpoint << '\n';
    for (auto row : transitions)
        for (float x : row)
            out << x << ' ';
    for (float x : occupancy)
        out << x << ' ';
    out << '\n';
    for (auto row : sequenceGain)
        for (float gain : row)
            out << gain << ' ';
    out << '\n';
    for (auto d : deaths)
        out << d.x << ' ' << d.health << ' ' << d.age << ' ' << d.weapon << ' ' << d.enemy << ' ' << d.biome
            << ' ' << d.nearby << '\n';
    out.close();
    if (out)
        MoveFileExW(tmp.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING);
}
void EncounterMemory::observe(const StyleInput &a, float dt, int score, bool halfway)
{
    if (halfway && midpoint < 0)
        midpoint = score;
    recent.push_back(a);
    if (recent.size() > 240)
        recent.pop_front();
    clock += dt;
    disruptionClock = std::max(0.f, disruptionClock - dt);
    if (clock < 1 || recent.size() < 60)
        return;
    clock = 0;
    float move = 0, fire = 0, spend = 0, cover = 0;
    for (auto &s : recent)
    {
        move += s.movement;
        fire += s.shoot;
        spend += s.grenade + s.swap;
        cover += s.cover;
    }
    const float n = float(recent.size());
    int state = spend >= 2                           ? 3
                : move / n < -.22f                   ? 2
                : move / n > .22f || fire / n > .45f ? 0
                : cover / n > .5f || a.health < .5f  ? 1
                                                     : 4;
    float &gain = sequenceGain[lastState][state];
    gain = .85f * gain + .15f * std::max(0.f, score - oldScore);
    oldScore = float(score);
    ++transitions[lastState][state];
    ++occupancy[state];
    previousState = lastState;
    lastState = state;
    if (state != previousState && transitions[previousState][state] >= 3 && gain > 0 &&
        gain >= *std::max_element(sequenceGain[previousState].begin(), sequenceGain[previousState].end()))
        disruptionClock = 1;
}
int EncounterMemory::predicted() const
{
    auto &row = transitions[lastState];
    return int(std::max_element(row.begin(), row.end()) - row.begin());
}
bool EncounterMemory::disrupt() const
{
    return disruptionClock > 0;
}
bool EncounterMemory::lowerReward(int score) const
{
    return midpoint >= 0 && expectedFinish > 0 && score > expectedFinish * .82f && midpoint >= averageMidpoint;
}
void EncounterMemory::death(const StyleInput &a, float x)
{
    deaths.push_back({x, a.health, a.checkpointAge, a.weapon, a.enemyType, a.biome, a.nearby});
    if (deaths.size() > 64)
        deaths.pop_front();
}
int EncounterMemory::rememberedThreat(const StyleInput &a, float x) const
{
    for (auto it = deaths.rbegin(); it != deaths.rend(); ++it)
    {
        if (std::abs(it->x - x) < 320 && it->weapon == a.weapon && it->biome == a.biome &&
            std::abs(a.health - it->health) < .4f && std::abs(a.nearby - it->nearby) <= 3 &&
            std::abs(a.checkpointAge - it->age) < 40)
            return it->enemy;
    }
    return -1;
}
void EncounterMemory::finish(int score)
{
    if (midpoint >= 0)
    {
        expectedFinish = expectedFinish ? expectedFinish * .75f + score * .25f : float(score);
        averageMidpoint = averageMidpoint ? averageMidpoint * .75f + midpoint * .25f : float(midpoint);
    }
    save();
}
