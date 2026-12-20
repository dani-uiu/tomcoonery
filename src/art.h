// Every hand-drawn sprite, as text. See art.c.
#pragma once
extern const char ART_HEAD[], ART_HEAD_BACK[], ART_EAR[], ART_EAR_FLAT[];
extern const char ART_EYE[], ART_EYE_WIDE[], ART_EYE_BLINK[], ART_EYE_HAPPY[], ART_EYE_SLEEP[], ART_EYE_DIZZY[], ART_EYE_SQUINT[];
extern const char ART_MOUTH_O[], ART_MOUTH_SMILE[], ART_MOUTH_CHEW[], ART_MOUTH_FLAT[], ART_MOUTH_WHISTLE[];

typedef struct { const char *art; int sit, dx; } Hat;   // sit: head row the brim rests on
typedef struct { const char *front; int dy, dx; } Neck;

enum { HAT_NONE, HAT_BEANIE, HAT_STRAW, HAT_PARTY, HAT_FLOWER, HAT_BOAT, HAT_CONE, HAT_PAN,
    HAT_MUSHROOM, HAT_CROWN, HAT_TOP, HAT_PROP, HAT_FROG, HAT_NIGHT, HAT_EGG, HAT_PIGEON,
    HAT_EARMUFFS, HAT_KNIT, HAT_FURHAT, HAT_ANTLERS, HATS };
enum { NECK_NONE, NECK_SCARF, NECK_BOWTIE, NECK_BANDANA, NECK_TIE, NECK_BELL, NECK_LEI, NECK_LONGSCARF, NECK_MITTENS, NECKS };
enum { LOOT_SOCK, LOOT_SOCK2, LOOT_BOOT, LOOT_SPOON, LOOT_SEMI, LOOT_KEY, LOOT_DUCK, LOOT_BONE,
    LOOT_MARBLE, LOOT_FLOPPY, LOOT_COOKIE, LOOT_USB, LOOT_BULB, LOOT_MUG, LOOT_CACTUS, LOOT_TEAPOT,
    LOOT_GEM, LOOT_PIZZA, LOOT_ALARM, LOOT_CURSOR, LOOT_MAIL, LOOT_TROPHY, LOOT_ESC, LOOT_MOON,
    LOOT_MITTEN, LOOT_PINECONE, LOOT_GLOBE, LOOT_ICICLE, LOOT };

// Furniture for the living room. The first three were there when he moved in.
enum { F_LAMP, F_PICTURE, F_OLDRUG, F_RUG, F_CHAIR, F_SHELF, F_PLANT, F_HEARTH, F_PINE, F_WINDOW, F_CLOCK, F_RECORDS, F_CUSHION, F_LIGHTS,
       F_BOOKS, F_CANDLE, F_PHOTO, F_RADIO, F_MUG, F_TRUNK, F_MAP, FURNS };
enum { SLOT_WALL_L, SLOT_WALL_R, SLOT_FLOOR_L, SLOT_FLOOR_R, SLOT_RUG, SLOT_CEILING, SLOT_SHELF_L, SLOT_SHELF_R, SLOTS };
enum { FK_WALL, FK_FLOOR, FK_RUG, FK_CEILING, FK_SHELF };
extern const char *const furn_art[FURNS];        // 0 for the ones the burrow draws itself
extern const int furn_kind[FURNS];
extern const int slot_kind[SLOTS];

extern const Hat hats[HATS];
extern const Neck necks[NECKS];
extern const char *const loot_art[LOOT];

extern const char
    ART_BROOM[],
    ART_BROOM_STRAW[],
    ART_LAPTOP[],
    ART_GLASSES[],
    ART_BOX[],
    ART_BALLOON[],
    ART_UMBRELLA[],
    ART_BOOMBOX[],
    ART_TENT[],
    ART_FIRE1[],
    ART_FIRE2[],
    ART_MALLOW[],
    ART_BOWL[],
    ART_COTTON[],
    ART_BERRY[],
    ART_DONUT[],
    ART_SACK[],
    ART_BRIEFCASE[],
    ART_FISH[],
    ART_HEART[],
    ART_NOTE1[],
    ART_NOTE2[],
    ART_Z[],
    ART_STAR[],
    ART_SWEAT[],
    ART_PUFF1[],
    ART_PUFF2[],
    ART_CRUMB[],
    ART_BUBBLE[],
    ART_SYM_BANG[],
    ART_SYM_WHAT[],
    ART_SYM_DOTS[],
    ART_SYM_HEART[],
    ART_SYM_X[],
    ART_SYM_FISH[],
    ART_SYM_BULB[],
    ART_SYM_MOON[],
    ART_TINY[],
    ART_RECEIPT[],
    ART_UFO[],
    ART_BALLOON_S[],
    ART_COTTON_S[],
    ART_PAW[],
    ART_PIGEON[],
    ART_BOBBER[],
    // winter
    ART_FLAKE[], ART_FLAKE2[], ART_FLAKE3[], ART_SNOWBALL[], ART_SPLAT[], ART_SNOWBALL_S[], ART_SNOWBALL_M[],
    ART_SNOWMAN[], ART_CARROT[], ART_SKATE[], ART_SLED[], ART_COCOA[], ART_BLANKET[],
    // furniture for the burrow
    ART_RUG[], ART_CHAIR[], ART_SHELF[], ART_PLANT[], ART_HEARTH[], ART_PINE[], ART_WINDOW[], ART_CLOCK[], ART_RECORDS[], ART_CUSHION[], ART_LIGHTS[],
    ART_BOOKS[], ART_CANDLE[], ART_FLAME[], ART_PHOTO[], ART_RADIO[], ART_MUG[], ART_TRUNK[], ART_MAP[],
    // hobbies
    ART_NEEDLES[], ART_YARN[], ART_KNIT1[], ART_KNIT2[], ART_KNIT3[], ART_BOOK[], ART_EASEL[], ART_BRUSH[], ART_PALETTE[], ART_GUITAR[], ART_SCOPE[],
    // games
    ART_YARNBALL1[], ART_YARNBALL2[], ART_YARNBALL3[], ART_YARNBALL4[], ART_TANGLE[], ART_CRATE[], ART_TAILTIP[], ART_CRATE_S[],
    ART_HOLE_LIP[], ART_DIRT1[], ART_DIRT2[], ART_STAR_OFF[], ART_STAR_PING[], ART_HOLES_S[],
    // settings row in the burrow
    ART_OLD_PC[], ART_GLOBE_BIG[];
extern const char *const size_heads[4];   // smallest to biggest
extern const char *const chilis[3];       // mild to hot
