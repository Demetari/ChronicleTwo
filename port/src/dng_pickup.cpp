#include "common.h"
#include "mw_runtime.h"

#include <cmath>
#include <numbers>
#include <unordered_map>

#include "dng_effect.hpp"
#include "dng_main.hpp"
#include "dng_object.hpp"
#include "dng_pickup_port.hpp"
#include "gfx/gfx.hpp"
#include "mglib.hpp"
#include "prespr.hpp"
#include "mainloop.hpp"
#include "mg_math.hpp"
#include "rea_mod.hpp"
#include "rea_blessing.hpp"
#include "rea_respawn.hpp"
#include "snd_mngr.hpp"

namespace {
std::unordered_map<const void *, uint64_t> generations;
uint64_t                                   next_generation = 0;
// Retail advances one shared glow phase for every active pickup draw, even coins.
float glow_phase = 0.0f;

// REA mod (game.rea_drops_60s): landed coins, ABS and items wait 60 s (3600 ticks at the NTSC 60 Hz tick)
// before they fade, instead of retail's 180-300 ticks. Keys and stolen items float and are not timed.
constexpr int kReaDropWaitTicks = 60 * 60;
int DropWaitTicks(int retail) { return ReaMod(&Config::rea_drops_60s) ? kReaDropWaitTicks : retail; }

// PORT_PLAN drop-landing / 0.0.0.25a: where each pickup was dropped and the ground it falls back to.
struct DropHome {
    float x = 0.0f, z = 0.0f, ground_y = 0.0f;
};
std::unordered_map<const CPullItem *, DropHome> drop_homes;
} // namespace

void ReaPickupRescueTick() {
    if (!ReaMod(&Config::rea_drop_landing)) {
        return;
    }
    if (PullItemMan.list == nullptr) {
        return;
    }
    for (int i = 0; i < PullItemMan.num; ++i) {
        CPullItem &item = PullItemMan.list[i];
        if (item.state != PULL_ITEM_STATE_FALL && item.state != PULL_ITEM_STATE_LAND) {
            continue;
        }
        const auto home = drop_homes.find(&item);
        if (home == drop_homes.end()) {
            continue;
        }
        const bool falling = item.state == PULL_ITEM_STATE_FALL;
        if (!ReaDropNeedsRescue(item.pos[1], home->second.ground_y, falling ? item.fall_time : 1000)) {
            continue;
        }
        item.pos[0] = home->second.x;
        item.pos[1] = home->second.ground_y;
        item.pos[2] = home->second.z;
        item.velocity[0] = item.velocity[1] = item.velocity[2] = 0.0f;
        item.can_get = true;
        if (falling) {
            item.state = PULL_ITEM_STATE_LAND;
            item.wait_time = static_cast<s16>(DropWaitTicks(300));
        }
        mgPortEmitPickup(&item); // teleport: cut interpolation
    }
}

void mgPortEmitPickup(const void *pickup) { generations[pickup] = ++next_generation; }

mgPortPickupScope::mgPortPickupScope(const void *pickup) {
    const auto previous = gfx::CurrentInterp2D();
    key_ = previous.key;
    generation_ = previous.generation;
    world_corners_ = previous.world_corners;
    teleport_distance_ = previous.teleport_distance;
    const auto found = generations.find(pickup);
    if (found == generations.end()) {
        gfx::SetInterp2D({});
    } else {
        gfx::SetInterp2D({.key = static_cast<gfx::InterpKey>(reinterpret_cast<uintptr_t>(pickup)), .generation = found->second, .world_corners = true, .teleport_distance = 200.0f});
    }
}

mgPortPickupScope::~mgPortPickupScope() {
    gfx::SetInterp2D({.key = static_cast<gfx::InterpKey>(key_), .generation = generation_, .world_corners = world_corners_, .teleport_distance = teleport_distance_});
}

PORT_OVERRIDE void CPullItem::Draw(mgCTexture *texture) {
    if (state == PULL_ITEM_STATE_FREE) {
        return;
    }
    mgPortPickupScope interpolation(this);
    CPreSprite        sprite;
    sprite.Initialize(nullptr, nullptr);
    sprite.AlphaBlend(glow ? MG_ALPHA_BLEND_ADD : MG_ALPHA_BLEND_NORMAL);
    sprite.AlphaBlendEnable(1);
    sprite.AlphaTestEnable(1);
    sprite.AlphaTest(1, 0);
    sprite.DepthTestEnable(1);
    sprite.ZMask(MG_Z_MASK_MASKED);
    sprite.Bilinear(1);
    sprite.TextureMapEnable(1);
    sprite.Coord(1);
    sprite.Begin(MG_PRIM_SPRITE);
    sprite.Texture(texture);
    sprite.AlphaTestEnable(1);
    sprite.Color(0x80, 0x80, 0x80, fptosi(alpha));

    pos[3] = 1.0f;
    const int draw_u = tex_u + (anim_frame / 4) * 16;
    float     center[4];
    sceVu0CopyVector(center, pos);
    center[1] += height / 2.0f;
    center[1] += bob_height * sinf(angle);
    if (glow_phase > std::numbers::pi_v<float>) {
        glow_phase = 0.0f;
    } else {
        glow_phase += std::numbers::pi_v<float> / 15.0f;
    }
    const float shadow_width = width + width * sinf(glow_phase);
    const float shadow_height = height + height * sinf(glow_phase);
    sceVu0CopyVector(draw_pos, center);

    int first[4];
    int last[4];
    if (glow && mgTransWorldPrim3DSprite(first, last, center, shadow_width, shadow_height, 0)) {
        sprite.TextureCrd(0x61, 1);
        sprite.Vertex4(first);
        sprite.TextureCrd(0x7F, 0x1F);
        sprite.Vertex4(last);
    }
    if (mgTransWorldPrim3DSprite(first, last, center, width, height, 0)) {
        sprite.SetAlphaBlend(MG_ALPHA_BLEND_NORMAL);
        sprite.TextureCrd(draw_u, tex_v);
        sprite.Vertex4(first);
        sprite.TextureCrd(draw_u + tex_w, tex_v + tex_h);
        sprite.Vertex4(last);
    }
    sprite.End();
}

PORT_OVERRIDE void CPullItem::SetItem(float *position, float *new_velocity, int kind) {
    mgPortEmitPickup(this);
    if (ReaMod(&Config::rea_drop_landing)) {
        float        player_y = position[1];
        CCharacter2 *player = DngMainScene ? DngMainScene->GetCharacter(0) : nullptr;
        if (player != nullptr) {
            float p[4];
            player->GetPosition(p);
            player_y = p[1];
        }
        drop_homes[this] = {position[0], position[2], ReaDropGroundY(position[1], player_y)};
    }
    sceVu0CopyVector(pos, position);
    sceVu0CopyVector(velocity, new_velocity);
    type = kind;
    angle = 0.0f;
    can_get = false;
    fall_time = 300;
    exp_param = -1;
    item_no = -1;
    alpha = 128.0f;
    glow = false;
    bob_height = 15.0f;
    wire_index = -1;

    // Leave fields that retail does not initialize intact, including the ABS
    // animation frame and floating pickups' wait time.
    switch (kind) {
        case PULL_ITEM_GATE_KEY:
        case PULL_ITEM_STOLEN:
            state = PULL_ITEM_STATE_FLOAT;
            tex_u = kind == PULL_ITEM_GATE_KEY ? 0 : 0x61;
            tex_v = kind == PULL_ITEM_GATE_KEY ? 0 : 0x21;
            tex_h = kind == PULL_ITEM_GATE_KEY ? 32 : 30;
            tex_w = kind == PULL_ITEM_GATE_KEY ? 32 : 30;
            width = 7.0f;
            height = 8.0f;
            get_range = 0.8f;
            anim_frame = 0;
            get_delay = 30;
            pull_speed = 1.8f;
            pull_accel = 0.1f;
            bob_height = 4.0f;
            glow = true;
            return;
        case PULL_ITEM_MONEY_LARGE:
            state = PULL_ITEM_STATE_FALL;
            tex_u = 32;
            tex_v = 0;
            tex_h = 32;
            tex_w = 32;
            width = 7.0f;
            height = 8.0f;
            get_range = 4.5f;
            anim_frame = 0;
            get_delay = 40;
            wait_time = DropWaitTicks(240);
            return;
        case PULL_ITEM_MONEY:
            state = PULL_ITEM_STATE_FALL;
            tex_u = 0;
            tex_v = 32;
            tex_h = 16;
            tex_w = 16;
            width = 3.0f;
            height = 4.0f;
            get_range = 4.5f;
            anim_frame = iRand(16);
            get_delay = 40;
            wait_time = DropWaitTicks(180);
            return;
        case PULL_ITEM_WEAPON_EXP:
            state = PULL_ITEM_STATE_FALL;
            tex_u = 1;
            tex_v = 0x31;
            tex_h = 14;
            tex_w = 14;
            width = 3.0f;
            height = 3.0f;
            get_range = 4.5f;
            get_delay = 30;
            wait_time = DropWaitTicks(180);
            pull_speed = 1.8f;
            pull_accel = 0.1f;
            glow = true;
            for (int i = 0; i < DNG_AFTER_WIRE_NUM; ++i) {
                if (afterWire[i].mode) {
                    continue;
                }
                afterWire[i].SetMode(true);
                wire_index = i;
                return;
            }
            return;
        case PULL_ITEM_ITEM:
        case PULL_ITEM_ITEM2:
        case PULL_ITEM_BADGE:
            state = PULL_ITEM_STATE_FALL;
            tex_u = 64;
            tex_v = kind == PULL_ITEM_ITEM2 ? 32 : 0;
            tex_h = 31;
            tex_w = 31;
            width = 7.0f;
            height = kind == PULL_ITEM_ITEM2 ? 7.0f : 8.0f;
            get_range = kind == PULL_ITEM_BADGE ? 1.5f : 4.5f;
            anim_frame = 0;
            get_delay = 10;
            wait_time = DropWaitTicks(300);
            bob_height = 25.0f;
            return;
    }
}


// PORT_PLAN sec4 step 15 / #6: pickup range blessing (PS2 0.0.0.22 cave PKR).
// Radius becomes 20*get_range * (20+2L)/20 with L = blessing level capped at 40.

float PortReaPickupRangeMul(int level) {
    if (level < 0) {
        level = 0;
    }
    if (level > 40) {
        level = 40;
    }
    return (20.0f + 2.0f * static_cast<float>(level)) / 20.0f;
}

PORT_OVERRIDE void CPullItem::IsGet(float *player_pos) {
    if (state == PULL_ITEM_STATE_FREE || !can_get || get_delay > 0) {
        return;
    }

    if (type == PULL_ITEM_GATE_KEY || type == PULL_ITEM_STOLEN) {
        can_get = false;
        state = PULL_ITEM_STATE_COLLECT;
        return;
    }

    float threshold = 20.0f * get_range;
    if (ReaMod(&Config::rea_pickup_range)) {
        threshold *= PortReaPickupRangeMul(ReaBlessingPickupLevel());
    }
    if (mgDistVector(player_pos, pos) < threshold) {
        state = PULL_ITEM_STATE_COLLECT;
        can_get = false;

        if (type == PULL_ITEM_ITEM || type == PULL_ITEM_BADGE) {
            sndSePlay(SystemSND_ID, 18, 0);
        }
    }
}
