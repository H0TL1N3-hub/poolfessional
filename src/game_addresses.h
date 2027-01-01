// Everything that depends on GTA VI build 1.0.2.1.
#pragma once
#include <cstdint>
namespace game {
constexpr uint32_t kTimestamp = 0x6AF783D4;    // COFF timestamp of the supported executable
constexpr uint32_t kWideHud = 0x032BE289;      // this byte is 0xEB when a widescreen mod lets the game's HUD reach the edges of the screen
// Pool tables: a list of simulations. Offsets inside one of them:
constexpr uint32_t kTables = 0x09DC5D20;
constexpr uint32_t BALL = 0x730, BALL_STEP = 0x80;                                 // position of ball 0 (the cue ball), then 1 to 15
constexpr uint32_t POCKET = 0x20, POCKET_STEP = 16;
constexpr uint32_t AXES = 0xBD020, ORIGIN = 0xBD050, CUE_HEADING = 0xBD0A4;        // the table in the world; the cue in degrees
constexpr uint32_t SHOT_CLOCK = 0xBD0CC;                                           // -1 before the first shot, starts again at each one
constexpr uint32_t AIMING = 0xBD0DC, CUE_IN_HAND = 0xBD0DE;                        // the balls are at rest (not on every PC); the cue is in hand, only before the player's own shots
// The statistic the game records when a match ends (STAT_POOL_GAME_ENDED)
constexpr uint32_t kGameEnded = 0x04464590;
constexpr uint8_t kGameEndedFirst[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE};
// Memory of the story scripts: the area in use, its size, and the previous one
constexpr uint32_t kHeapNew = 0x0ABCE178, kHeapSize = 0x0ABCE1B0, kHeapOld = 0x0ABCE1E8;
constexpr uint64_t HEAP_MAX = 0x1000000, POINTER = 0x00FFFFFFFFFFFFFFull;
// Objects of the pool script, as documented by Pool+ (see THIRD_PARTY.md)
constexpr uint32_t M_OPPONENT = 0x160, M_SHOOTER = 0x168, M_YOU = 0x170, M_OVER = 0xA4, M_RULES = 0x220, M_SIZE = 0x268;
constexpr uint32_t P_GROUP = 0x168, P_MATCH = 0x278, P_SIZE = 0x2D8, R_BALLS = 0x38, R_SIZE = 0x1A8;
constexpr uint32_t OPEN = 0x69744F73, SOLIDS = 0x9EF7DC81, STRIPES = 0x72E737B3, ON_EIGHT = 0x2A13D29A, CUE_BALL = 0x5D613117;
constexpr uint32_t ON_TABLE = 0xF1434A31, POTTED = 0x31474B47, OFF_TABLE = 0xC12C2C84;
constexpr uint32_t WALLET = 0x96F2DE61;
// native hashes
constexpr uint64_t PLAYER_PED_ID = 0x6471F11FF69D8A77, DOES_ENTITY_EXIST = 0xD1F0E9882BD42914, GET_ENTITY_COORDS = 0x6C660BB25792A0F9, WORLD_TO_SCREEN = 0x3374F13934AF2850,
    CREATE_CAM = 0xD81D29F467466460, DOES_CAM_EXIST = 0x89B028FBEAC52BA8, SET_CAM_ACTIVE = 0x9EC7FF3778D6A435, RENDER_SCRIPT_CAMS = 0x1B6BD1B0CCD7EE98, DESTROY_CAM = 0x2802AEBAB1981F49,
    SET_CAM_COORD = 0x611B6219061182BE, SET_CAM_ROT = 0xF52878E69C20597E, SET_CAM_FOV = 0x77262BD6D89991A6, SET_CAM_NEAR_CLIP = 0x8D59EC9B56DBFD7D,
    GET_FINAL_CAM_COORD = 0x13D4BE90ACAD1FDA, GET_FINAL_CAM_ROT = 0x7A22D9359FD97A42, GET_FINAL_CAM_FOV = 0xE1AF7095FB508868,
    GET_PED_CONFIG_FLAG = 0x376D4AEC811ACEE7, SET_PED_CONFIG_FLAG = 0x40BE3B9CE6EC01B3;
}  // namespace game
