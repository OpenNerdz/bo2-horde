// Horde | Plutonium T6 Zombies, offline profile only.
// Let the map spawn and manage real enemies, including their drops and AI.
#include common_scripts\utility;
#include maps\mp\_utility;
#include maps\mp\zombies\_zm_utility;

// Keep the engine's player and texture readiness checks. Replace only
// the fixed waits that start after the map has finished those checks.
main()
{
    if (getdvarint("horde_on") != 1 || getdvarint("horde_fast") != 1 || getdvar("g_gametype") == "zcleansed")
        return;
    replacefunc(maps\mp\zombies\_zm::fade_out_intro_screen_zm, ::horde_ready);
    replacefunc(maps\mp\zombies\_zm::start_zombie_logic_in_x_sec, ::horde_start_round);
}

horde_start_round(delay)
{
    wait 0.35;
    flag_set("start_zombie_round_logic");
}

horde_ready(hold_time, fade_time, remove)
{
    wait 0.1;
    if (isdefined(level.introscreen))
    {
        level.introscreen.alpha = 0;
        if (remove)
            level.introscreen destroy();
    }
    level.passed_introscreen = 1;
    foreach (p in get_players())
    {
        p setclientuivisibilityflag("hud_visible",1);
        if (is_true(level.host_ended_game) || is_true(p.hostmigrationcontrolsfrozen))
            continue;
        p freezecontrols(is_true(level.player_movement_suppressed));
    }
    flag_set("initial_blackscreen_passed");
    logprint("Horde ready at " + gettime() + " ms\n");
}

init()
{
    if (getdvarint("horde_on") != 1 || getdvar("g_gametype") == "zcleansed")
        return;
    level.horde = spawnstruct();
    level.horde.capacity = 0;
    level.horde.slot = 1;
    level.horde.pace = 0;
    level.horde.done = 0;
    level thread horde_rounds();
    level thread horde_watch();
    level thread horde_wait_end();
}

horde_wait_end()
{
    level waittill("end_game");
    level.horde.done = 1;
}

horde_int(key, low, high)
{
    n = getdvarint(key);
    if (n < low)
        return low;
    if (n > high)
        return high;
    return n;
}

// A version mismatch leaves the pool at 32. Don't change gameplay then.
horde_detect()
{
    slots = getfreeactorcount();
    if (slots > 224)
        level.horde.capacity = 384;
    else if (slots > 112)
        level.horde.capacity = 224;
    else if (slots > 64)
        level.horde.capacity = 112;
    else if (slots > 32)
        level.horde.capacity = 64;
    return level.horde.capacity;
}

horde_rounds()
{
    level endon("end_game");
    for (;;)
    {
        level waittill("zombie_total_set");
        if (!level.horde.capacity && !horde_detect())
            continue;
        if (isdefined(level.is_dog_round) && level.is_dog_round)
            continue;
        if (isdefined(level.zombie_ai_limit) && level.zombie_ai_limit < 24 && !isdefined(level.horde.last))
            continue;

        // A floor preserves vanilla growth once it exceeds the selected size.
        floor_count = horde_int("horde_wave", 0, 9999);
        if (isdefined(level.zombie_total) && level.zombie_total > 0 && level.zombie_total < floor_count)
            level.zombie_total = floor_count;
        c = level.horde;
        c.base_hp = level.zombie_health;
        if (!isdefined(c.base_delay))
            c.base_delay = level.zombie_vars["zombie_spawn_delay"];
        c.active_round = level.round_number;
        horde_spawn_settings();
        logprint("Horde wave " + level.round_number + " remaining " + level.zombie_total + " HP " + level.zombie_health + "\n");
        level waittill("end_of_round");
        c.active_round = undefined;
        // Keep the normal delay curve separate from the player's override.
        if (c.base_delay > 0.08)
            c.base_delay *= 0.95;
        else
            c.base_delay = 0.08;
    }
}

horde_spawn_settings()
{
    c = level.horde;
    if (!isdefined(c.active_round) || c.active_round != level.round_number)
        return;
    hp = horde_int("horde_hp", 0, 5000);
    if (isdefined(c.base_hp) && c.base_hp > 0)
    {
        level.zombie_health = c.base_hp;
        if (hp > c.base_hp)
            level.zombie_health = hp;
    }
    ms = horde_int("horde_ms", 0, 2000);
    if (ms > 0 && ms < 80)
        ms = 80;
    level.zombie_vars["zombie_spawn_delay"] = c.base_delay;
    if (ms && ms * 0.001 < c.base_delay)
        level.zombie_vars["zombie_spawn_delay"] = ms * 0.001;
}

horde_motion(pace)
{
    if (!isdefined(self.animname) || self.animname != "zombie" || !is_true(self.has_legs) || !isdefined(self.zombie_move_speed))
        return;
    if (!pace)
    {
        if (isdefined(self.horde_prior))
        {
            self set_zombie_run_cycle(self.horde_prior);
            self.horde_prior = undefined;
        }
        return;
    }
    if (!isdefined(self.horde_prior))
        self.horde_prior = self.zombie_move_speed;
    mode = "walk";
    if (pace == 2)
        mode = "run";
    else if (pace == 3)
        mode = "sprint";
    if (self.zombie_move_speed != mode)
        self set_zombie_run_cycle(mode);
}

horde_watch()
{
    level endon("end_game");
    flag_wait("initial_blackscreen_passed");
    c = level.horde;
    if (!c.capacity && !horde_detect())
    {
        iprintln("^1HORDE OFF ^7| Native plugin unavailable");
        return;
    }
    logprint("Horde pool " + c.capacity + "\n");
    players = get_players();
    if (players.size)
        players[0] thread horde_controls();
    label = horde_text(-5, "right", (0.86, 0.84, 0.79));
    label settext("ALIVE");
    counter = horde_text(5, "left", (1, 0.44, 0.18));
    shown = -1;
    old_count = -1;
    peak = 0;
    for (;;)
    {
        if (isdefined(level.zombie_ai_limit))
        {
            n = get_current_zombie_count();
            free = getfreeactorcount();
            goal = horde_int("horde_limit", 1, c.capacity - 4);
            if (!isdefined(c.last) || level.zombie_ai_limit != c.last)
                c.map_cap = level.zombie_ai_limit;
            // Keep lowered event limits. Corpses, bosses and other AI
            // consume real slots even when the round counter excludes them.
            if (c.map_cap < 24 && goal > c.map_cap)
                goal = c.map_cap;
            room = free - 4;
            if (room < 0)
                room = 0;
            if (goal > n + room)
                goal = n + room;
            c.last = goal;
            level.zombie_ai_limit = goal;
            level.zombie_actor_limit = c.capacity - 1;

            // Count live hostiles directly. The round counter excludes
            // some map enemies, and a dying actor can still occupy a slot.
            live = 0;
            pace = horde_int("horde_pace", 0, 3);
            foreach (enemy in getaispeciesarray(level.zombie_team, "all"))
            {
                if (isalive(enemy))
                {
                    live++;
                    if (pace || c.pace)
                        enemy horde_motion(pace);
                }
            }
            c.pace = pace;
            if (shown != getdvarint("horde_hud"))
            {
                shown = horde_int("horde_hud", 0, 1);
                label.alpha = shown;
                counter.alpha = shown;
            }
            if (live != old_count)
                counter setvalue(live);
            old_count = live;
            if (live > peak)
            {
                peak = live;
                if (peak % 10 == 0 || peak == getdvarint("horde_limit"))
                    logprint("Horde peak " + peak + " free " + free + "\n");
            }
        }
        wait 0.2;
    }
}

horde_text(x, alignment, rgb)
{
    h = newhudelem();
    h.font = "objective";
    h.fontscale = 1.35;
    h.alignx = alignment;
    h.aligny = "top";
    h.horzalign = "user_center";
    h.vertalign = "user_top";
    h.x = x;
    h.y = 9;
    h.color = rgb;
    h.hidewheninmenu = 1;
    h.foreground = 1;
    h.archived = 0;
    return h;
}

// Presets stay available across map changes in dvars. The launcher also
// stores validated snapshots from the match log when the game exits.
horde_pack()
{
    return getdvarint("horde_limit") + "," + getdvarint("horde_hp") + "," + getdvarint("horde_ms") + "," + getdvarint("horde_wave") + "," + getdvarint("horde_pace") + "," + getdvarint("horde_hud");
}

horde_load(data)
{
    fields = strtok(data, ",");
    if (fields.size != 6)
        return 0;
    if (int(fields[0]) > level.horde.capacity - 4)
        return -1;
    keys = strtok("horde_limit horde_hp horde_ms horde_wave horde_pace horde_hud", " ");
    for (i=0; i<6; i++)
        setdvar(keys[i], fields[i]);
    horde_spawn_settings();
    return 1;
}

horde_key()
{
    if (self fragbuttonpressed())
        return "close";
    if (self adsbuttonpressed())
        return "up";
    if (self attackbuttonpressed())
        return "down";
    if (self jumpbuttonpressed())
        return "plus";
    if (self meleebuttonpressed())
        return "minus";
    return "";
}

horde_controls()
{
    self endon("disconnect");
    wait 1;
    self iprintln("^3HORDE   ^7Hold AIM and press MELEE for settings");
    while (!level.horde.done)
    {
        wait 0.05;
        if (self.sessionstate != "playing" || !isalive(self) || !self adsbuttonpressed() || !self meleebuttonpressed())
            continue;
        if (self maps\mp\zombies\_zm_laststand::player_is_in_laststand())
            continue;
        self horde_panel();
    }
}

horde_panel()
{
    self freezecontrols(1);
    m = self horde_build();
    logprint("Horde menu open\n");
    horde_draw(m);
    held = "opening";
    started = gettime();
    last = started;
    hp = self.health;
    while (!level.horde.done && self.sessionstate == "playing" && isalive(self))
    {
        wait 0.05;
        if (self.health < hp || self maps\mp\zombies\_zm_laststand::player_is_in_laststand())
            break;
        hp = self.health;
        key = self horde_key();
        if (key == "")
        {
            held = "";
            continue;
        }
        if (held == "opening")
            continue;
        if (key == "close")
        {
            // Consume the release while controls are still frozen.
            for (i=0; i<20 && self fragbuttonpressed(); i++)
                wait 0.05;
            break;
        }
        now = gettime();
        if (held != key)
        {
            held = key;
            started = now;
        }
        else if (now-started < 380 || now-last < 95 || ((key=="plus" || key=="minus") && m.cursor >= 4))
            continue;
        last = now;
        horde_change(m,key,now-started);
        horde_draw(m);
    }
    foreach (elem in m.elems)
        elem destroy();
    if (!level.horde.done && self.sessionstate == "playing")
        self freezecontrols(0);
    logprint("Horde menu closed " + horde_pack() + "\n");
    wait 0.25;
}

horde_change(m,key,duration)
{
    r = m.cursor;
    m.message = "";
    armed = m.armed;
    m.armed = 0;
    if (key == "up" || key == "down")
    {
        if (key == "up")
            m.cursor = (r + 8) % 9;
        else
            m.cursor = (r + 1) % 9;
        return;
    }
    dir = 1;
    if (key == "minus")
        dir = -1;
    c = level.horde;
    slotkey = "horde_slot" + c.slot;
    if (r == 7 || r == 8)
    {
        if (dir < 0)
            return;
        if (r == 7)
        {
            data = getdvar(slotkey);
            if (data == "")
            {
                m.message = "This slot is empty";
                return;
            }
            result = horde_load(data);
            if (result > 0)
                m.message = "Preset loaded";
            else if (result < 0)
                m.message = "Use Horde Play for this larger preset";
            else
                m.message = "Preset unavailable";
            return;
        }
        if (!armed && getdvar(slotkey) != "")
        {
            m.armed = 1;
            m.message = "Press JUMP again to replace this preset";
            return;
        }
        data = horde_pack();
        setdvar(slotkey, data);
        logprint("Horde saved " + c.slot + " " + data + "\n");
        m.message = "Preset saved";
        return;
    }
    if (r == 6)
    {
        c.slot = 1 + (c.slot + dir + 2) % 3;
        return;
    }
    if (r == 2)
    {
        options = strtok("0 500 250 150 80", " ");
        idx = 0;
        for (i=0; i<options.size; i++)
            if (getdvarint("horde_ms") == int(options[i]))
                idx = i;
        setdvar("horde_ms",options[(idx+dir+5)%5]);
    }
    else if (r == 4)
        setdvar("horde_pace",""+((getdvarint("horde_pace")+dir+4)%4));
    else if (r == 5)
        setdvar("horde_hud",""+(1-getdvarint("horde_hud")));
    else
    {
        step = 1;
        if (duration > 1200)
            step = 10;
        if (r == 1)
            step = step * 50;
        if (r == 3 && duration > 2100)
            step = 100;
        v = getdvarint(m.keys[r]) + dir*step;
        if (v < m.lo[r])
            v = m.lo[r];
        if (v > m.hi[r])
            v = m.hi[r];
        setdvar(m.keys[r], "" + v);
    }
    if (r == 1 || r == 2)
        horde_spawn_settings();
}

horde_element(m,x,y,align,scale)
{
    e = newclienthudelem(self);
    m.elems[m.elems.size] = e;
    e.horzalign = "user_center";
    e.vertalign = "user_center";
    e.alignx = align;
    e.aligny = "middle";
    e.x = x;
    e.y = y;
    e.sort = 12;
    e.foreground = 1;
    e.hidewheninmenu = 1;
    e.archived = 1;
    e.font = "objective";
    e.fontscale = scale;
    return e;
}

horde_build()
{
    m = spawnstruct();
    m.elems = [];
    m.cursor = 0;
    m.armed = 0;
    m.message = "";
    m.keys = strtok("horde_limit horde_hp horde_ms horde_wave horde_pace horde_hud", " ");
    m.lo = [];
    m.hi = [];
    m.lo[0] = 1;
    m.lo[1] = 0;
    m.lo[3] = 0;
    m.hi[0] = level.horde.capacity - 4;
    m.hi[1] = 5000;
    m.hi[3] = 9999;
    m.orange = (1,0.52,0.2);
    m.white = (0.93,0.94,0.97);
    m.muted = (0.68,0.74,0.8);
    b = self horde_element(m,0,0,"center",1);
    b.sort = 9;
    b.color = (0.035,0.05,0.075);
    b.alpha = 0.94;
    b setshader("white",332,268);
    bar = self horde_element(m,0,-133,"center",1);
    bar.color = m.orange;
    bar.sort = 10;
    bar setshader("white",332,2);
    m.focus = self horde_element(m,0,0,"center",1);
    m.focus.sort = 10;
    m.focus.color = (0.54,0.23,0.08);
    m.focus.alpha = 0.88;
    m.focus setshader("white",318,18);
    title = self horde_element(m,-149,-114,"left",1.75);
    title.color = m.orange;
    title settext("HORDE");
    pool = self horde_element(m,149,-114,"right",1.12);
    pool.color = m.muted;
    pool settext("SOLO    /    MAX " + m.hi[0]);
    labels = strtok("Live target|Minimum health   /   HP|Spawn delay   /   ms|Round minimum|Movement|Live counter|Preset slot|Load preset|Save preset","|");
    m.hints = strtok("Lower limits take effect as enemies die|New spawns only. Set 0 for stock health|Lower delays allow faster spawns|Applies next round. Set 0 for stock waves|Applies to regular zombies with legs|Show the living enemy count|Choose a slot before loading or saving|Press JUMP to apply this slot|Press JUMP to store all six settings","|");
    m.motion = strtok("Stock Walk Run Sprint"," ");
    m.values = [];
    m.labels = [];
    for (i=0; i<9; i++)
    {
        y = horde_y(i);
        m.labels[i] = self horde_element(m,-148,y,"left",1.23);
        m.labels[i] settext(labels[i]);
        m.values[i] = self horde_element(m,148,y,"right",1.23);
    }
    m.note = self horde_element(m,0,93,"center",1.08);
    m.note.color = m.orange;
    help = self horde_element(m,0,117,"center",1.02);
    help.color = m.muted;
    help settext("AIM / FIRE   Move     MELEE / JUMP   Change     FRAG   Close");
    return m;
}

horde_y(i)
{
    if (i < 6)
        return -89 + i*18;
    return -82 + i*18;
}

horde_draw(m)
{
    slot = level.horde.slot;
    data = getdvar("horde_slot" + slot);
    m.focus.y = horde_y(m.cursor);
    for (i=0; i<9; i++)
    {
        v = m.values[i];
        m.labels[i].color = m.white;
        v.color = m.muted;
        if (i == m.cursor)
        {
            m.labels[i].color = (1,1,1);
            v.color = (1,0.83,0.53);
        }
        if (i < 4)
        {
            n = getdvarint(m.keys[i]);
            if (n)
                v setvalue(n);
            else
                v settext("Stock");
        }
        else if (i == 4)
            v settext(m.motion[horde_int("horde_pace",0,3)]);
        else if (i == 5)
        {
            if (getdvarint("horde_hud"))
                v settext("On");
            else
                v settext("Off");
        }
        else if (i == 6)
            v setvalue(slot);
        else if (i == 7 && data == "")
            v settext("Empty");
        else if (i == 8 && data != "")
            v settext("Replace");
        else
            v settext("Jump");
    }
    if (m.message != "")
        m.note settext(m.message);
    else
        m.note settext(m.hints[m.cursor]);
}
