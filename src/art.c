// Hand-drawn sprites. One character is one pixel; see gfx_init() for the key.
// 1-4 fur dark to cream, 5 mask, 6 nose, A/a accent colour.
#include "art.h"

const char ART_HEAD[] =
"........22222222........\n"
".....22222221122222.....\n"
"....2222222211222222....\n"
"...222222222112222222...\n"
"..22244444221144444222..\n"
"..24455555441555555442..\n"
".2445555555515555555542.\n"
".2455555555555555555554.\n"
".4455555555555555555554.\n"
"444555555555455555555544\n"
"444455555544444555555444\n"
".4444555444666445555444.\n"
"..44444444466644444444..\n"
"....4444444464444444....\n"
"......444444444444......\n"
"........44444444........";
const char ART_HEAD_BACK[] =
"........22222222........\n"
".....22222222222222.....\n"
"....2222222222222222....\n"
"...222222222222222222...\n"
"..22222222222222222222..\n"
"..22222222222222222222..\n"
".2222222222222222222222.\n"
".2222222222222222222222.\n"
".2222222222222222222222.\n"
"422222222222222222222224\n"
"442222222222222222222244\n"
".4222222222222222222224.\n"
"..22222222222222222222..\n"
"....1122222222222211....\n"
"......111111111111......\n"
"........11111111........";
const char ART_EAR[] =
".444...\n"
"41114..\n"
"411554.\n"
"4155554\n"
"4155511\n"
".415511";
const char ART_EAR_FLAT[] =
".......\n"
"4444...\n"
"411144.\n"
".411114\n"
"..41111\n"
"....111";
const char ART_EYE[] =
".WW.\n"
"WWWW\n"
"WWWW\n"
"WWWW\n"
".WW.";
const char ART_EYE_WIDE[] = ".WWW.\nWWWWW\nWWWWW\nWWWWW\nWWWWW\n.WWW.";
const char ART_EYE_BLINK[] = "....\n....\n4444\n....";
const char ART_EYE_HAPPY[] = "....\n.44.\n4..4\n....";
const char ART_EYE_SLEEP[] = "....\n....\n4..4\n.44.";
const char ART_EYE_DIZZY[] = "W..W\n.WW.\n.WW.\nW..W";
const char ART_EYE_SQUINT[] = "W...\n.WW.\n...W\n.WW.\nW...";
const char ART_MOUTH_O[] = "KK\nKK";
const char ART_MOUTH_SMILE[] = "KK";
const char ART_MOUTH_CHEW[] = "KKK";
const char ART_MOUTH_FLAT[] = "KK";
const char ART_MOUTH_WHISTLE[] = ".KK\n.KK";

const Hat hats[HATS] = {
    {0},
    { // beanie
    ".......WW.......\n"
    "......WWWw......\n"
    ".....AAAAAa.....\n"
    "...AAAAAAAAAa...\n"
    "..AAAAAAAAAAaa..\n"
    ".AAAAAAAAAAAaaa.\n"
    ".WWwWWwWWwWWwWw.\n"
    ".WWwWWwWWwWWwWw.", 4, 0 },
    { // straw
    ".......CCCCCC.......\n"
    ".....CCCCCCCCcc.....\n"
    ".....CCcCCCcCcc.....\n"
    ".....AAAAAAAAaa.....\n"
    "..CCCCcCCCcCCCcCcc..\n"
    "CCCcCCCcCCCcCCCcCCcc\n"
    "..cccccccccccccccc..", 4, 0 },
    { // party
    ".....WW.....\n"
    "....WWWW....\n"
    ".....WA.....\n"
    "....AAAa....\n"
    "....YAAa....\n"
    "...AAAAYa...\n"
    "...AAYAAa...\n"
    "..AAAAAAaa..\n"
    "..AWAAYAWa..\n"
    ".AAAAAAAAaa.", 2, 0 },
    { // flower
    "..PP.PP..\n"
    ".PPPPPPP.\n"
    ".PPYYYPP.\n"
    "..PYYyP..\n"
    ".PPYyyPP.\n"
    ".PPPPPPp.\n"
    "..Pp.pp..\n"
    "...gg....", 4, 6 },
    { // boat
    "........WW........\n"
    ".......WWWw.......\n"
    "......WkWWww......\n"
    ".....WWWWkWww.....\n"
    "....WWkkWWWkww....\n"
    "...WWWWWWkWWwww...\n"
    "..WWWkkWWWWkkwww..\n"
    ".WWWWWWWWWWWWwwww.\n"
    "RRRRRRRRRRRRRRrrrr\n"
    "rrrrrrrrrrrrrrrrrr", 4, 0 },
    { // cone
    "......OO......\n"
    "......OO......\n"
    ".....OOOo.....\n"
    ".....WWWw.....\n"
    "....WWWWww....\n"
    "....OOOOoo....\n"
    "...OOOOOOoo...\n"
    "...WWWWWWww...\n"
    "..WWWWWWWWww..\n"
    "..OOOOOOOOoo..\n"
    "OOOOOOOOOOOooo", 3, 0 },
    { // pan
    "...SSSSSSSSss.......\n"
    "..SSSSSSSSSSss......\n"
    "..SWSSSSSSSSss......\n"
    "..SWSSSSSSSSss......\n"
    "..SSSSSSSSSSss......\n"
    ".SSSSSSSSSSSSsstttt.\n"
    ".ssssssssssssss..ttt", 4, 2 },
    { // mushroom
    "......RRRRRR......\n"
    "....RRRRRRWWRr....\n"
    "...RWWRRRRWWRRr...\n"
    "..RRWWRRRRRRRRrr..\n"
    ".RRRRRRRWWRRRRRrr.\n"
    ".RRRRRRRWWRRRWRrr.\n"
    "..rrrrrrrrrrrrrr..\n"
    "....CCCCCCcccc....", 4, 0 },
    { // crown
    "Y....YY....y\n"
    "YY..YYYy..yy\n"
    "YYYYYYYYYyyy\n"
    "YYBYYRRYYByy\n"
    "YYYYYRRYYYyy\n"
    "yyyyyyyyyyyy", 3, 0 },
    { // top
    "..kkkkkkkkKK..\n"
    "..kkkkkkkkKK..\n"
    "..kkkkkkkkKK..\n"
    "..kkkkkkkkKK..\n"
    "..AAAAAAAAaa..\n"
    "..AAAAAAAAaa..\n"
    "kkkkkkkkkkKKKK", 3, 0 },
    { // prop
    ".SSSS....SSSS...\n"
    "..SSSSssSSSS....\n"
    "......YY........\n"
    "....RRYYBB......\n"
    "...RRRYYBBB.....\n"
    "..RRRYYYYBBb....\n"
    "..RRRYYYYBBb....\n"
    "..ggggggggggggg.", 4, 0 },
    { // frog
    "..GGG......GGG..\n"
    ".GWWWG....GWWWG.\n"
    ".GWKWG....GWKWG.\n"
    ".GGGGGGGGGGGGGG.\n"
    "GGGGGGGGGGGGGGGg\n"
    "GPPGGKGGGGKGGPPg\n"
    "GGGGGGKKKKGGGGgg\n"
    ".gggggggggggggg.", 5, 0 },
    { // night
    ".......AAAAAA.....\n"
    ".....AAAAAAAAAA...\n"
    "...WWWWWWWWWWWWW..\n"
    "..AAAAAAAAAAAAAAa.\n"
    ".AAAA.WWWWWWWWWWWw\n"
    ".WWW..AAAAAAAAAAAa\n"
    ".AA..WWWWWWWWWWWWW\n"
    "WWW..WwWwWwWwWwWwW\n"
    "WWW...............", 4, -2 },
    { // egg
    "......YYY.......\n"
    "....WYYYYYW.....\n"
    "..WWWYWYYYWWW...\n"
    ".WWWWYYYYyWWWWW.\n"
    "WWWWWWyyyWWWWWWw\n"
    ".WWWwwwwwwwwWWw.\n"
    ".WW..........W..\n"
    "..W.............", 4, 1 },
    { // pigeon
    "........ssss..\n"
    ".......ssssss.\n"
    ".......ssOsssY\n"
    ".......ggssss.\n"
    "s.....gvvgss..\n"
    "ssSSSSSvvSss..\n"
    ".sSSSSSSSSSs..\n"
    "..sSSssssSSs..\n"
    "...sSSSSSSs...\n"
    "....OO.OO.....", 1, 1 },
    { // earmuffs
    "........kkkkkkkk........\n"
    "......kk........kk......\n"
    "....kk............kk....\n"
    "...k................k...\n"
    "..AAAa............AAAa..\n"
    ".AAWAAa..........AAWAAa.\n"
    ".AAAAAa..........AAAAAa.\n"
    ".AAAAAa..........AAAAAa.\n"
    "..aaaa............aaaa..", 2, 0 },
    { // knit hat with a pompom and ear flaps
    ".........WWW..........\n"
    "........WWWWw.........\n"
    ".........Www..........\n"
    ".......AAAAAAAa.......\n"
    ".....AAAAAAAAAAAa.....\n"
    "...AAAWAAAAWAAAAWAa...\n"
    "..AAAWWWAAWWWAAWWWAa..\n"
    ".AAAAAWAAAAWAAAAWAAAa.\n"
    "AAAAAAAAAAAAAAAAAAAAAa\n"
    "WWWWWWWWWWWWWWWWWWWWWw\n"
    "wWWwWWwWWwWWwWWwWWwWWw\n"
    "AAAa..............AAAa\n"
    "AAAa..............AAAa\n"
    "AAAa..............AAAa\n"
    ".Aa................Aa.\n"
    ".W..................W.", 9, 0 },
    { // fur hat with the flaps tied up
    "......AAAAAAAAa......\n"
    "....AAAAAAAAAAAaa....\n"
    "...AAAAAAAAAAAAaaa...\n"
    "..CCCCCCCCCCCCCCCcc..\n"
    ".CCcCCCCcCCCCcCCCccc.\n"
    "CCCCCCcCCCCcCCCCCcccc\n"
    "CCC.CCCCCCCCCCCCC.ccc\n"
    "CC...............ccc.", 4, 0 },
    { // antlers on a headband
    ".T..T......T..T.\n"
    ".TT.T......T.TT.\n"
    "..TTT.T..T.TTT..\n"
    "....TTT..TTT....\n"
    "....TT....TT....\n"
    "....TT....TT....\n"
    "..kkkkkkkkkkkk..", 2, 0 },
};

const Neck necks[NECKS] = {
    {0},
    { // scarf
    "..AAAAAAAAAAa..\n"
    ".AAAAAAAAAAaaa.\n"
    "..aaaaaaaaaaa..\n"
    "...AAa.........\n"
    "...AAa.........\n"
    "...WaW.........", 15, 0 },
    { // bowtie
    "AA.....Aa\n"
    "AAAA.AAAa\n"
    "AAAAaAAAa\n"
    "AAAA.AAAa\n"
    "AA.....Aa", 15, 1 },
    { // bandana
    ".AAAAAAAAAAAa.\n"
    "..AAWAAAAWAa..\n"
    "...AAAAAAAa...\n"
    "....AAWWAa....\n"
    ".....AAAa.....\n"
    "......Aa......", 15, 0 },
    { // tie
    "WWW.WWW\n"
    ".WWAWW.\n"
    "..AAa..\n"
    "..AAa..\n"
    ".AAAAa.\n"
    ".AAAAa.\n"
    "..AAa..\n"
    "...a...", 15, 2 },
    { // bell
    ".AAAAAAAAAAa.\n"
    "..aaYYYYaaa..\n"
    "....YYYy.....\n"
    "....YKKy.....", 15, 1 },
    { // lei
    "..P..Y..B..P...\n"
    ".PWPYWYBWBPWPY.\n"
    "..PP.YY.BB.PP..\n"
    "...P..Y..B.....", 15, 0 },
    { // long striped scarf, one end blowing back
    "..AAWWAAWWAAWWa..\n"
    ".AAWWAAWWAAWWAAa.\n"
    "..aaaaaaaaaaaaa..\n"
    "...AAa...........\n"
    "...WWw...........\n"
    "...AAa...........\n"
    "...WWw...........\n"
    "...AAa...........\n"
    "..WaWaW..........", 15, 0 },
    { // mittens on a string
    "kk.............kk\n"
    ".k.............k.\n"
    ".k.............k.\n"
    ".AA...........AA.\n"
    "AAAa.........AAAa\n"
    "AAAa.........AAAa\n"
    ".AAa..........AAa\n"
    ".WWW..........WWW", 15, 0 },
};

const char *const loot_art[LOOT] = {
    // sock
    "..WWWW...\n"
    "..RRRR...\n"
    "..WWWW...\n"
    "..RRRr...\n"
    "..WWWw...\n"
    ".RRRRr...\n"
    "RRRRrrWWW\n"
    ".WWWwwWWw",
    // sock2
    "..BBBB...\n"
    "..BBBB...\n"
    "..YYYY...\n"
    "..BBBb...\n"
    "..BBBb...\n"
    ".BBBBb...\n"
    "YBBBbbBBB\n"
    ".YBBbbBBb",
    // boot
    "TTTTT....\n"
    "TtTtT....\n"
    "TTTTt....\n"
    "TTTTt....\n"
    "TTTTt....\n"
    "TTTTTTT..\n"
    "TTTTTTTTt\n"
    "kkkkkkkkk\n"
    "kk.kk.kk.",
    // spoon
    "........SS.\n"
    ".......SWSS\n"
    ".......SSSs\n"
    "......sSSs.\n"
    ".....ss....\n"
    "....ss.....\n"
    "...ss......\n"
    "..ss.......\n"
    "ss.........",
    // semi
    ".VVVV.\n"
    "VVVVvv\n"
    "VVVVvv\n"
    ".vvvv.\n"
    "......\n"
    ".VVVV.\n"
    "VVVVvv\n"
    ".VVVvv\n"
    "..Vvv.\n"
    ".vv...\n"
    "vv....",
    // key
    ".YYYY......\n"
    "YYYYYY.....\n"
    "YY..YYYYYYY\n"
    "YY..YYyyyyy\n"
    "yYYYYy.Yy.y\n"
    ".yyyy..y..y",
    // duck
    ".....YYYY..\n"
    "....YYYYYY.\n"
    "....YYKYOOO\n"
    "....YYYYOO.\n"
    "Y...YYYYY..\n"
    "YYYYYYYYYY.\n"
    "YYYYyyyYYY.\n"
    ".YYYYYYYy..\n"
    "..yyyyyy...",
    // bone
    "....wwwW....\n"
    "..wWWWWWw...\n"
    ".wWKWWWWWw..\n"
    "wWWWWWWWw...\n"
    ".wWWWWWw....\n"
    "...w.w.w.w..\n"
    "..wwwwwwwwww\n"
    "...w.w.w.w..\n"
    "............",
    // marble
    "...HHHHH...\n"
    "..HWWHHHHh.\n"
    ".HWWHHBBHhh\n"
    ".HWHHBBRRhh\n"
    ".HHHBBRRHhh\n"
    ".HHBBRRHHhh\n"
    "..HBRRHHhh.\n"
    "...hhhhhh..",
    // floppy
    "bbSSSSSSbb\n"
    "bbSSkkSSbb\n"
    "bbSSkkSSbb\n"
    "bbbbbbbbbb\n"
    "bbbbbbbbbb\n"
    "bWWWWWWWWb\n"
    "bWwwwwwwWb\n"
    "bWWWWWWWWb\n"
    "bWwwwwwwWb",
    // cookie
    "...CCC...\n"
    ".CCTCCCc.\n"
    "CCCCCCTCc\n"
    "CTCCtCCCc\n"
    "CCCCCCCCc\n"
    "CCtCCTCcc\n"
    ".CCCCCcc.\n"
    "..ccccc..",
    // usb
    "..SSSS..\n"
    "..SkkS..\n"
    "..SSSS..\n"
    ".GGGGGG.\n"
    ".GGWWGg.\n"
    ".GGWWGg.\n"
    ".GGGGGg.\n"
    ".GGGGgg.\n"
    "..gggg..",
    // bulb
    "..YYYY..\n"
    ".YYWWYY.\n"
    "YYWYYYYy\n"
    "YYYYYYYy\n"
    "YYYyyYYy\n"
    ".YYyyYy.\n"
    "..YyyY..\n"
    "..ssss..\n"
    "..SSSS..\n"
    "...ss...",
    // mug
    "WWWWWWWw...\n"
    "wTTTTTTw...\n"
    "WWWWWWWwww.\n"
    "WWRWRWWw.Ww\n"
    "WRRRRRWw..w\n"
    "WWRRRWWw.Ww\n"
    "WWWRWWWwww.\n"
    "WWWWWWWw...\n"
    ".wwwwww....",
    // cactus
    "....PP.....\n"
    "...GGGg....\n"
    "GG.GGGg....\n"
    "GG.GWGg.GG.\n"
    "GGGGGGg.GG.\n"
    ".GGGGGGGGg.\n"
    "...GWGGgg..\n"
    "...GGGg....\n"
    "..OOOOOOo..\n"
    "...OOOOo...\n"
    "...OOOOo...",
    // teapot
    "......OO......\n"
    "....PPPPPp....\n"
    "P..PPPPPPPppp.\n"
    "PP.PPWPPPPp..p\n"
    ".PPPWPPPPPp..p\n"
    "..PPPPPPPPp.pp\n"
    "...PPPPPPPppp.\n"
    "....PPPPPpp...\n"
    "....pppppp....",
    // gem
    "..HHHHHHHH..\n"
    ".HWWHHHHHhh.\n"
    "HHHHHHHHhhhh\n"
    ".hHHWHHhhhh.\n"
    "..hHHHHhhh..\n"
    "...hHHhhh...\n"
    "....hhhh....\n"
    ".....hh.....",
    // pizza
    "TTTTTTTTTTTT\n"
    "CYYYYYYYYYYc\n"
    ".YYRRYYYYYy.\n"
    ".YYRRYYRRYy.\n"
    "..YYYYYRRy..\n"
    "..YYYRRYYy..\n"
    "...YYRRYy...\n"
    "...YYYYYy...\n"
    "....YYYy....\n"
    ".....Yy.....\n"
    ".....y......",
    // alarm
    ".RR....RR.\n"
    "RRRRRRRRRr\n"
    ".RWWWWWWr.\n"
    "RRWWKWWWRr\n"
    "RWWWKWWWWr\n"
    "RWWWKKKWWr\n"
    "RWWWWWWWWr\n"
    ".RWWWWWWr.\n"
    "..RRRRrr..\n"
    ".RR....rr.",
    // cursor
    "W.......\n"
    "WW......\n"
    "WkW.....\n"
    "WkkW....\n"
    "WkkkW...\n"
    "WkkkkW..\n"
    "WkkkkkW.\n"
    "WkkkWWWW\n"
    "WkWkkW..\n"
    "WW.WkkW.\n"
    "W...WW..",
    // mail
    "WWWWWWWWWWRR\n"
    "WwWWWWWWWRRR\n"
    "WWwWWWWWwwRR\n"
    "WWWwWWWwWWWw\n"
    "WWWWwwwWWWWw\n"
    "WWWWWWWWWWWw\n"
    "WWWWWWWWWWWw\n"
    "wwwwwwwwwwww",
    // trophy
    ".YYYYYYYYy.\n"
    "YYYWYYYYyyY\n"
    "Y.YWYYYYy.Y\n"
    "YYYWYYYYyyy\n"
    "..YYYYYYy..\n"
    "...YYYYy...\n"
    "....YYy....\n"
    ".....y.....\n"
    "...tttttt..\n"
    "...tttttt..",
    // esc
    ".SSSSSSSSSS.\n"
    "SWWWWWWWWWWS\n"
    "SWKKWKKWKKWS\n"
    "SWKWWKWWKWWS\n"
    "SWKKWWKWKWWS\n"
    "SWKWWWKWKWWS\n"
    "SWKKWKKWKKWS\n"
    "SWWWWWWWWWWS\n"
    "sSSSSSSSSSSs\n"
    ".ssssssssss.",
    // moon
    "....CCCC..\n"
    "..CCCCC...\n"
    ".CCCcC....\n"
    ".CCCC.....\n"
    "CCcCC.....\n"
    "CCCCC.....\n"
    "CCCCCC...C\n"
    ".CCcCCCCCC\n"
    ".CCCCCcCc.\n"
    "..cCCCCc..\n"
    "....ccc...",
    // mitten
    "...RRR...\n"
    "..RRRRR..\n"
    "R.RRRRRr.\n"
    "RRRRRRRr.\n"
    ".RRRRRRr.\n"
    ".RRRRRrr.\n"
    ".WWWWWW..\n"
    ".WwWwWw..",
    // pine cone
    "....gg...\n"
    "...gg....\n"
    "..TtTt...\n"
    ".TtTtTt..\n"
    ".tTtTtT..\n"
    ".TtTtTt..\n"
    "..tTtT...\n"
    "...Tt....",
    // snow globe
    "...HHHH...\n"
    "..HWHhhH..\n"
    ".HWhhGhhH.\n"
    ".HhhGGGhH.\n"
    ".HWhGGGWH.\n"
    "..HWWtWH..\n"
    ".tTTTTTTt.\n"
    ".tttttttt.",
    // icicle
    "HHHHHHHHHH\n"
    "WHHHhHHHHh\n"
    ".WHh.WHhh.\n"
    ".WHh..Hh..\n"
    "..Hh..Hh..\n"
    "..Wh...h..\n"
    "..H.......\n"
    "..h.......",
};

const char ART_BROOM[] =
    ".tt.....\n"
    ".tt.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    "RRRR....\n"
    "CCCCC...\n"
    "CCcCCc..\n"
    "CcCCcCC.\n"
    "CCcCcCCc";

const char ART_BROOM_STRAW[] =
    "RRRR...\n"
    "CCCCC..\n"
    "CCcCCc.\n"
    "CcCCcCC";

const char ART_LAPTOP[] =
    ".......SSSSSSS\n"
    "......SSHHHHHS\n"
    "......SHHHHHHS\n"
    ".....SSHHHHHHS\n"
    ".....SHHHHHHSS\n"
    "....SSSSSSSSS.\n"
    "SSSSSSSSSSSs..\n"
    "ssssssssssss..";

const char ART_GLASSES[] =
    ".YYYY....YYYY.\n"
    "YY..YYYYYY..YY\n"
    "Y....Y..Y....Y\n"
    "Y....Y..Y....Y\n"
    "YY..YY..YY..YY\n"
    ".YYYY....YYYY.";

const char ART_BOX[] =
    "...cccccccccc......cccccccccc...\n"
    "..cCCCCCCCCCCc....cCCCCCCCCCCc..\n"
    ".cCCCCCCCCCCCCc..cCCCCCCCCCCCCc.\n"
    "tTTTTTTTTTTTCCCCCCTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTCCCCCCTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTCCCCCCTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTCCCcCcTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTkkkkkkTTTTTTTTTTTTkkkkkkTTTt\n"
    "TTTTkkkkkkTTTTTTTTTTTTkkkkkkTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTRTTTTTTTTTTTTTTTTTTTTTTkTTkTTt\n"
    "TRRRTTTTTTTTTTTTTTTTTTTTkkkkkkTt\n"
    "TTRTTTTTTTTTTTTTTTTTTTTTTkTTkTTt\n"
    "TTRTTTTTTTTTTTTTTTTTTTTTTkTTkTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTtt\n"
    "tttttttttttttttttttttttttttttttt";

const char ART_BALLOON[] =
    "....AAAAAA....\n"
    "..AAAAAAAAAA..\n"
    ".AAWWAAAAAAAa.\n"
    ".AWWAAAAAAAAa.\n"
    "AAWAAAAAAAAAaa\n"
    "AAAAAAAAAAAAaa\n"
    "AAAAAAAAAAAAaa\n"
    "AAAAAAAAAAAAaa\n"
    ".AAAAAAAAAAaa.\n"
    ".AAAAAAAAAAaa.\n"
    "..AAAAAAAAaa..\n"
    "...AAAAAAaa...\n"
    "....AAAAaa....\n"
    ".....aaaa.....\n"
    "......aa......\n"
    ".....aaaa.....";

const char ART_UMBRELLA[] =
    "............tt............\n"
    ".........AAAWWWaa.........\n"
    "......AAAAAWWWWWAaaa......\n"
    "....AAAAAAAWWWWWAAAaaa....\n"
    "..WWAAAAAAWWWWWWWAAAaaWW..\n"
    ".WWWWAAAAAWWWWWWWAAAaWWWW.\n"
    "WWWWWAAAAAWWWWWWWAAAaWWWWW\n"
    "WW.WWW.AAA.WWWWW.AAA.WW.WW";

const char ART_BOOMBOX[] =
    "....ssssssssss....\n"
    "...s..........s...\n"
    "kkkkkkkkkkkkkkkkkk\n"
    "kSSSkkAAAAAAkkSSSk\n"
    "SSsSSkAWWWWAkSSsSS\n"
    "SsKsSkAAAAAAkSsKsS\n"
    "SSsSSkkYkRkGkSSsSS\n"
    "kSSSkkkkkkkkkkSSSk\n"
    "kkkkkkkkkkkkkkkkkk";

const char ART_TENT[] =
    "..................YY..................\n"
    ".................AAaa.................\n"
    "................AAAAaa................\n"
    "...............AAAAAaaa...............\n"
    "..............AAAAAAaaaa..............\n"
    ".............AAAAAKKaaaaa.............\n"
    "............AAAAAKKKKaaaaa............\n"
    "...........AAAAAAKKKKaaaaaa...........\n"
    "..........AAAAAAKKKKKKaaaaaa..........\n"
    ".........AAAAAAKKKKKKKKaaaaaa.........\n"
    "........AAAAAAAKKKKKKKKaaaaaaa........\n"
    ".......AAAAAAAKKKKKKKKKKaaaaaaa.......\n"
    "......AAAAAAAKKKKKKKKKKKKaaaaaaa......\n"
    ".....AAAAAAAAKKKKKKKKKKKKaaaaaaaa.....\n"
    "....AAAAAAAAKKKKKKKKKKKKKKaaaaaaaa....\n"
    "...AAAAAAAAKKKKKKKKKKKKKKKKaaaaaaaa...\n"
    "..AAAAAAAAAKKKKKKKKKKKKKKKKaaaaaaaaa..\n"
    ".AAAAAAAAAKKKKKKKKKKKKKKKKKKaaaaaaaaa.";

const char ART_FIRE1[] =
    ".....R....\n"
    "....RR....\n"
    "...RROR...\n"
    "..RROOR.R.\n"
    ".RROOYORR.\n"
    ".ROOYYOOR.\n"
    ".ROYWWYOR.\n"
    "..OYWWYO..\n"
    "tTTtTTtTTt\n"
    ".tt.TT.tt.";

const char ART_FIRE2[] =
    "....R.....\n"
    "..R.RR....\n"
    "..RRORR...\n"
    ".RROOOR...\n"
    ".ROYOORRR.\n"
    "RROYYOOOR.\n"
    ".ROYWWYOR.\n"
    "..OYWWYO..\n"
    "tTTtTTtTTt\n"
    ".tt.TT.tt.";

const char ART_MALLOW[] =
    ".......WW\n"
    "......WWW\n"
    ".....tWW.\n"
    "....t....\n"
    "...t.....\n"
    "..t......\n"
    ".t.......";

const char ART_BOWL[] =
    "HHHHHHHHHHHHHH\n"
    "BBBBHHBBBBHHBB\n"
    ".bbbbbbbbbbbb.\n"
    "..bbbbbbbbbb..\n"
    "...bbbbbbbb...";

const char ART_COTTON[] =
    "...PPPPP..\n"
    ".PPPWPPPP.\n"
    "PPWWPPPPPp\n"
    "PPWPPPPPPp\n"
    "PPPPPPPPpp\n"
    ".PPPPPPpp.\n"
    "..PPPppp..\n"
    "....WW....\n"
    "....Ww....\n"
    "....Ww....";

const char ART_BERRY[] =
    "...gg...\n"
    ".GgGgGg.\n"
    ".RRRRRR.\n"
    "RRCRRCRr\n"
    "RRRRRRRr\n"
    ".RCRRCr.\n"
    "..RRRr..\n"
    "...rr...";

const char ART_DONUT[] =
    "..PPPPPP..\n"
    ".PPYPPWPP.\n"
    "PPPPPPPPBp\n"
    "PWPP..PPPp\n"
    "PPPP..PYPp\n"
    "CPBPPPPPpc\n"
    ".CCPPPPcc.\n"
    "..cccccc..";

const char ART_SACK[] =
    "...tt....\n"
    "..CttC...\n"
    "...tt....\n"
    "..TTTT...\n"
    ".TTTTTTt.\n"
    "TTTTTTTTt\n"
    "TTTYYTTTt\n"
    "TTTYYTTTt\n"
    "TTTTTTTtt\n"
    ".TTTTTtt.";

const char ART_BRIEFCASE[] =
    "....ttt....\n"
    "...t...t...\n"
    "TTTTTTTTTTT\n"
    "TTTTTTTTTTt\n"
    "ttttYYttttt\n"
    "TTTTYYTTTTt\n"
    "TTTTTTTTTTt\n"
    "TTTTTTTTTtt";

const char ART_FISH[] =
    "..BBBB..B\n"
    ".BBBBBBBB\n"
    "BKBBBBBbb\n"
    "BBBHHHbbb\n"
    ".HHHHbb.b\n"
    "...bb....";

const char ART_HEART[] =
    ".RR.RR.\n"
    "RWRRRRr\n"
    "RRRRRRr\n"
    ".RRRRr.\n"
    "..RRr..\n"
    "...r...";

const char ART_NOTE1[] =
    "..WWW\n"
    "..W.W\n"
    "..W.W\n"
    ".WW.W\n"
    "WWWWW\n"
    ".W.WW";

const char ART_NOTE2[] =
    ".W..\n"
    ".WW.\n"
    ".W.W\n"
    ".W..\n"
    "WW..\n"
    "WW..";

const char ART_Z[] =
    "WWWW\n"
    "..W.\n"
    ".W..\n"
    "WWWW";

const char ART_STAR[] =
    "...Y...\n"
    "...Y...\n"
    "..YYY..\n"
    "YYYWYYY\n"
    "..YYY..\n"
    "...Y...\n"
    "...Y...";

const char ART_SWEAT[] =
    "..H\n"
    ".HH\n"
    "HHH\n"
    "HHh\n"
    ".h.";

const char ART_PUFF1[] =
    "..WW..\n"
    ".WWWW.\n"
    "WWWWWw\n"
    ".WWWw.";

const char ART_PUFF2[] =
    ".W..\n"
    "WWw.\n"
    ".w..";

const char ART_CRUMB[] =
    "CC\n"
    "Cc";

const char ART_BUBBLE[] =
    "...WWWWWWWWW...\n"
    ".WWWWWWWWWWWWW.\n"
    ".WWWWWWWWWWWWW.\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWw\n"
    ".WWWWWWWWWWWWw.\n"
    ".wWWWWWWWWWWww.\n"
    "...wWWWwwwww...\n"
    "....WWw........\n"
    "....Ww.........\n"
    "....w..........";

const char ART_SYM_BANG[] =
    "RRR\n"
    "RRR\n"
    "RRR\n"
    "RRr\n"
    ".R.\n"
    "...\n"
    "RRr\n"
    "RRr";

const char ART_SYM_WHAT[] =
    ".bbb.\n"
    "bb.bb\n"
    "...bb\n"
    "..bb.\n"
    "..b..\n"
    ".....\n"
    "..b..";

const char ART_SYM_DOTS[] =
    "KK.KK.KK\n"
    "KK.KK.KK";

const char ART_SYM_HEART[] =
    ".RR.RR.\n"
    "RRRRRRR\n"
    "RRRRRRr\n"
    ".RRRRr.\n"
    "..RRr..\n"
    "...r...";

const char ART_SYM_X[] =
    "RR..RR\n"
    ".RRRR.\n"
    "..RR..\n"
    ".RRRR.\n"
    "RR..RR";

const char ART_SYM_FISH[] =
    ".BBB..B\n"
    "BKBBBBB\n"
    "BBBBBbb\n"
    ".bbb..b";

const char ART_SYM_BULB[] =
    ".YYYY.\n"
    "YYWYYY\n"
    "YYYYYy\n"
    ".YYYy.\n"
    "..ss..\n"
    "..ss..";

const char ART_SYM_MOON[] =
    "..YYY.\n"
    ".YYY..\n"
    ".YYY..\n"
    ".YYYYY\n"
    "..YYY.";

const char ART_TINY[] =
    ".44....44.\n"
    "4154..4514\n"
    "4522222254\n"
    ".22212222.\n"
    "2455145542\n"
    "4W5554W554\n"
    "445W445W44\n"
    ".44466444.\n"
    "..444444..\n"
    "...2222...\n"
    "..224422..\n"
    "..15..51..";

const char ART_RECEIPT[] =
    "WWWWWWW\n"
    "WkkkkkW\n"
    "WWWWWWW\n"
    "WkkkWkW\n"
    "WkkWWkW\n"
    "WWWWWWW\n"
    "WkkkkkW\n"
    "WWWWWWW\n"
    "W.W.W.W";

const char ART_UFO[] =
    "...........HHHHHH...........\n"
    ".........HHWHHHHHHh.........\n"
    "........HHWHHHHHHHhh........\n"
    "........HHHHHHHHHHhh........\n"
    "....SSSSSSSSSSSSSSSSSSss....\n"
    ".SSSSSSSSSSSSSSSSSSSSSSSsss.\n"
    "SSYYSSSSYYSSSSYYSSSSYYSSssss\n"
    ".sssssssssssssssssssssssss..\n"
    ".....ssssssssssssssssss.....";

const char ART_BALLOON_S[] =
    "..AAAA..\n"
    ".AWWAAa.\n"
    "AAWAAAaa\n"
    "AAAAAAaa\n"
    "AAAAAAaa\n"
    ".AAAAaa.\n"
    "..AAaa..\n"
    "...aa...";

const char ART_COTTON_S[] =
    ".PP..\n"
    "PPPp.\n"
    ".Ppp.\n"
    "..W..\n"
    "..W..";

const char ART_PAW[] =
    ".555.\n"
    "55555\n"
    "55555";

const char ART_PIGEON[] =
    "........ssss..\n"
    ".......ssssss.\n"
    ".......ssOsssY\n"
    ".......ggssss.\n"
    "s.....gvvgss..\n"
    "ssSSSSSvvSss..\n"
    ".sSSSSSSSSSs..\n"
    "..sSSssssSSs..\n"
    "...sSSSSSSs...\n"
    "....OO.OO.....";

const char ART_BOBBER[] =
    ".RR.\n"
    "RRRr\n"
    "WWWw\n"
    ".ww.";

// ---------------- winter scenes ----------------
const char ART_FLAKE[] = "W.W\n.W.\nW.W";
const char ART_FLAKE2[] = ".W.\nWWW\n.W.";
const char ART_FLAKE3[] = "W";
const char ART_SNOWBALL[] =
    ".WWW.\n"
    "WWWWw\n"
    "WWWww\n"
    ".www.";
const char ART_SPLAT[] =
    "W...W...W\n"
    ".W.WWW.W.\n"
    "..WWWWW..\n"
    ".WWWwWWW.\n"
    "WWwwwwwWW";
const char ART_SNOWBALL_S[] = ".WW.\nWWWw\n.ww.";
const char ART_SNOWBALL_M[] =
    "..WWWW..\n"
    ".WWWWWW.\n"
    "WWWWWWWw\n"
    "WWWWWWww\n"
    ".WWWwww.\n"
    "..wwww..";
const char ART_SNOWMAN[] =
    "...........................\n"
    "...........WWWWW...........\n"
    "..........WWWWWWW..........\n"
    ".........WWWWWWWWW.........\n"
    ".........WWWKWWKWW.........\n"
    ".........WWWWWOOow.........\n"
    ".........WWWWWWwwo.........\n"
    "....t.....WWWWwww.....t....\n"
    "...t.......aaaaa.......t...\n"
    "....tt....AAAAAAAA...tt.t..\n"
    ".....t...WAaWWWWWW...t.....\n"
    "......t.WWAWWWWWWWW.t......\n"
    ".......tWWaWWKWWWWWt.......\n"
    "........WWWWWWWWWww........\n"
    "........WWWWWWWWwww........\n"
    ".........WWWWKWwww.........\n"
    ".........WWWWWwwww.........\n"
    ".........WWWwwwwwW.........\n"
    "........WWWWwKwWWWW........\n"
    ".......WWWWWWWWWWWWW.......\n"
    ".......WWWWWWWWWWWWW.......\n"
    "......WWWWWWWWWWWWWWW......\n"
    "......WWWWWWWWWWWWWWw......\n"
    "......WWWWWWWWWWWWWww......\n"
    "......WWWWWWWWWWWwwww......\n"
    ".......WWWWWWWWWwwww.......\n"
    ".......WWWWWWWWwwwww.......\n"
    "........WWWWWwwwwww........\n"
    ".........WWWwwwwww.........\n"
    "..........Wwwwwww..........";
const char ART_CARROT[] = "OOo\n..o";
const char ART_SKATE[] =
    "WWWWw.\n"
    "WWWWww\n"
    ".s..s.\n"
    "ssssss";
const char ART_SLED[] =
    "...................s..\n"
    "..RRRRRRRRRRRRRRRR..s.\n"
    ".RRWWRRRRRRRRRRRRRr..s\n"
    ".RRRRRRRRRRRRRRRRRr..s\n"
    "..rrrrrrrrrrrrrrrrr.s.\n"
    "...s....s......s...s..\n"
    "ssssssssssssssssssss..";
const char ART_COCOA[] =
    "..W.WW...\n"
    ".WTWTTW..\n"
    "RRRRRRR..\n"
    "RRRRRRRRR\n"
    "RWRRRRR.R\n"
    "RRRRRRRRR\n"
    "RRRRRRR..\n"
    ".rrrrr...";
const char ART_BLANKET[] =
    "..BBWWBBWWBBWWBBWWBB..\n"
    ".BBBWWBBWWBBWWBBWWBBb.\n"
    "BBbbWWbbWWbbWWbbWWbbbb\n"
    "WWWWWWWWWWWWWWWWWWWWww\n"
    "BBBBWWBBWWBBWWBBWWBBbb\n"
    "BBBBWWBBWWBBWWBBWWBBbb\n"
    "WWWWWWWWWWWWWWWWWWWWww\n"
    "BBBBWWBBWWBBWWBBWWBBbb\n"
    ".bbbwwbbwwbbwwbbwwbbb.";

// ---------------- burrow furniture ----------------
const char ART_RUG[] =
    "......RRRRRRRRRRRRRRRRRRRRRRR......\n"
    "...RRRRYYYYYYYYYYYYYYYYYYYYYRRRR...\n"
    ".RRRYYYRRRRYYYRRRRYYYRRRRYYYYYRRR..\n"
    "RRRYYRRRRRRRYRRRRRRYRRRRRRRYYYYRRRr\n"
    ".rrrYYYrrrrYYYrrrrYYYrrrrYYYYYrrr..\n"
    "...rrrrYYYYYYYYYYYYYYYYYYYYYrrrr...\n"
    "......rrrrrrrrrrrrrrrrrrrrrrr......";
const char ART_CHAIR[] =
    "...GGGGGGGGGGGG.....\n"
    "..GGGGGGGGGGGGGg....\n"
    "..GGGgGGGGGgGGGg....\n"
    "..GGGGGGGGGGGGGg....\n"
    "..GGGGGGGGGGGGGg....\n"
    "GGGGGGGGGGGGGGGgGg..\n"
    "GGgGCCCCCCCCCCCgGg..\n"
    "GGgCCCCCCCCCCCCCGg..\n"
    "GGgGGGGGGGGGGGGGGg..\n"
    "GGgGGGGGGGGGGGGgGg..\n"
    "gggggggggggggggggg..\n"
    ".tt............tt...\n"
    ".t..............t...";
const char ART_SHELF[] =
    "tttttttttttttttttt\n"
    "tTTTTTTTTTTTTTTTTt\n"
    "tTRrBbYyGRrVvTTTTt\n"
    "tTRrBbYyGRrVvTTTTt\n"
    "tTRrBbYyGRrVvBbTTt\n"
    "tTRrBbYyGRrVvBbTTt\n"
    "tttttttttttttttttt\n"
    "tTTTTTTTTTTTTTTTTt\n"
    "tTTTTTGG.TTOOoTTTt\n"
    "tTTTTGGGgTTOOoTTTt\n"
    "tTTTTTTo.TTOOoBbTt\n"
    "tTTTTToooTTOOoBbTt\n"
    "tttttttttttttttttt\n"
    "tTTTTTTTTTTTTTTTTt\n"
    "tTVvBbBbRrTTYYYyTt\n"
    "tTVvBbBbRrTYYYYyTt\n"
    "tTVvBbBbRrTyyyyyTt\n"
    "tTVvBbBbRrTTTTTTTt\n"
    "tttttttttttttttttt\n"
    "tt..............tt";
const char ART_PLANT[] =
    "....G.....\n"
    "..G.GG.G..\n"
    ".GGgGGgGG.\n"
    "GGgGGGGgGG\n"
    ".GGGgGGGg.\n"
    "..gGGGGg..\n"
    "...gGGg...\n"
    ".OOOOOOOo.\n"
    "..OOOOOo..\n"
    "..OOOOOo..\n"
    "...ooooo..";
const char ART_HEARTH[] =
    "SSSSSSSSSSSSSSSSSSSSSSSSSS\n"
    "ssssssssssssssssssssssssss\n"
    ".RRrRRRrRRRrRRRrRRRrRRRr..\n"
    ".RRRrRRRrRRRrRRRrRRRrRRR..\n"
    ".rRRRrRRRRRRRRRRRRRrRRRr..\n"
    ".RRrRRKKKKKKKKKKKKKKRRRr..\n"
    ".RRRrKKKKKKKKKKKKKKKKRRR..\n"
    ".rRRRKKKKKKKKKKKKKKKKRRr..\n"
    ".RRrRKKKKKKKKKKKKKKKKrRR..\n"
    ".RRRrKKKKKKKKKKKKKKKKRRR..\n"
    ".rRRRKKKKKKKKKKKKKKKKRRr..\n"
    ".RRrRKKKKKKKKKKKKKKKKrRR..\n"
    ".RRRrKKKKKKKKKKKKKKKKRRR..\n"
    "SSSSSSSSSSSSSSSSSSSSSSSSSS\n"
    "ssssssssssssssssssssssssss";
const char ART_PINE[] =
    ".......Y........\n"
    "......YYY.......\n"
    ".......G........\n"
    "......GGG.......\n"
    ".....GGRGg......\n"
    "....GGGGGGg.....\n"
    "......GGg.......\n"
    ".....GGGGg......\n"
    "....GBGGGGg.....\n"
    "...GGGGGGYGg....\n"
    ".....GGGgg......\n"
    "....GGGGGGg.....\n"
    "...GGYGGGGGg....\n"
    "..GGGGGGGRGGg...\n"
    ".GGGGBGGGGGGGg..\n"
    "......ttt.......\n"
    ".....RRRRr......\n"
    ".....RRRRr......\n"
    "......rrr.......";
const char ART_WINDOW[] =
    "tttttttttttttttttttt\n"
    "tWWWWWWWWWWWWWWWWWWt\n"
    "tBBBBBBBBtBBBBBBBBBt\n"
    "tBBWBBBBBtBBBBWBBBBt\n"
    "tBBBBBBWBtBBBBBBBWBt\n"
    "tBWBBBBBBtBBWBBBBBBt\n"
    "tBBBBWBBBtBBBBBBBBBt\n"
    "ttttttttttttttttttttt\n"
    "tBBBBBBBBtBBBBBWBBBt\n"
    "tBBBWBBBBtBWBBBBBBBt\n"
    "tWWBBBBBBtBBBBBBBWWt\n"
    "tWWWWWBBWtWBBWWWWWWt\n"
    "tWWWWWWWWtWWWWWWWWWt\n"
    "tttttttttttttttttttt\n"
    "TTTTTTTTTTTTTTTTTTTTT\n"
    ".ttttttttttttttttttt.";
const char ART_CLOCK[] =
    "...TTTTT...\n"
    "..TWWWWWt..\n"
    ".TWWWKWWWt.\n"
    "TWWWWKWWWWt\n"
    "TWWWWKKKWWt\n"
    "TWWWWWWWWWt\n"
    ".TWWWWWWWt.\n"
    "..tWWWWWt..\n"
    "...ttttt...";
const char ART_RECORDS[] =
    "......kkkkkkk......\n"
    "....kkkkkkkkkkk.s..\n"
    "...kkkkkRRRkkkkks..\n"
    "....kkkkkkkkkkk..s.\n"
    "TTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTSsTt\n"
    "TtttttttttttttTTTTt\n"
    "TTTTTTTTTTTTTTTTTTt\n"
    "ttttttttttttttttttt\n"
    ".t...............t.";
const char ART_CUSHION[] =
    "....VVVVVVVVVVVVVVVV....\n"
    "..VVVVVVVVVVVVVVVVVVVv..\n"
    ".VVVVWVVVVVVVVVWVVVVVvv.\n"
    "VVVVVVVVVVVVVVVVVVVVVVvv\n"
    "VVVVVVVVVVVVVVVVVVVVVvvv\n"
    ".vvvvvvvvvvvvvvvvvvvvvv.";
const char ART_LIGHTS[] =
    "k.......k.......k.......k.......k\n"
    ".kk...kk.kk...kk.kk...kk.kk...kk.\n"
    "...kkk.....kkk.....kkk.....kkk...\n"
    "...R.Y.....B.G.....R.Y.....B.G...\n"
    "...R.Y.....B.G.....R.Y.....B.G...";

// ---------------- hobbies ----------------
const char ART_NEEDLES[] =
    "S.......S\n"
    ".S.....S.\n"
    "..S...S..\n"
    "...S.S...\n"
    "....S....\n"
    "...S.S...";
const char ART_YARN[] =
    "..AAAA..\n"
    ".AaAAAA.\n"
    "AAAaAAaA\n"
    "AAAAaAAa\n"
    "AaAAAaAa\n"
    ".AAaAAa.\n"
    "..aaaa..";
const char ART_KNIT1[] = "AWAWAW\nAWAWAW";
const char ART_KNIT2[] = "AWAWAW\nAWAWAW\nAWAWAW\nAWAWAW";
const char ART_KNIT3[] = "AWAWAW\nAWAWAW\nAWAWAW\nAWAWAW\nAWAWAW\nAWAWAW\nAWAWAW";
const char ART_BOOK[] =
    ".WWWWWWW.WWWWWWW.\n"
    "WWkkkkWWkWWkkkkWW\n"
    "WWWWWWWWkWWWWWWWW\n"
    "WWkkkkkWkWkkkkkWW\n"
    "WWWWWWWWkWWWWWWWW\n"
    "WWkkkWWWkWWkkkkWW\n"
    "RRRRRRRRRRRRRRRRR\n"
    ".rrrrrrr.rrrrrrr.";
const char ART_EASEL[] =
    "....T...........T...\n"
    "...TTTTTTTTTTTTTTT..\n"
    "..WWWWWWWWWWWWWWWWw.\n"
    "..WBBBBBBBBBBBBBBBw.\n"
    "..WBBBBBBBBBYYBBBBw.\n"
    "..WBBWWBBBBBYYBBBBw.\n"
    "..WBBBBBBBBBBBBBBBw.\n"
    "..WBBBBBBGGBBBBBBBw.\n"
    "..WBBBBBGGGGBBBBGBw.\n"
    "..WGGBBGGGGGGBBGGGw.\n"
    "..WGGGGGGGGGGGGGGGw.\n"
    "..WgGGGGgGGGGGgGGGw.\n"
    "..wwwwwwwwwwwwwwwww.\n"
    "..TTTTTTTTTTTTTTTTT.\n"
    "....T.....T.....T...\n"
    "...T......T......T..\n"
    "...T......T......T..\n"
    "..T.......T.......T.\n"
    "..T.......T.......T.\n"
    ".T........T........T";
const char ART_BRUSH[] = "....R\n...t.\n..t..\n.t...\nt....";
const char ART_PALETTE[] =
    "..CCCCCC..\n"
    ".CRCYCBCC.\n"
    "CCCCCCGCCc\n"
    "CC..CCCCcc\n"
    ".cc.cccc..";
const char ART_GUITAR[] =
    "............kk\n"
    "...........kk.\n"
    "..........Tt..\n"
    ".........Tt...\n"
    "........Tt....\n"
    "...OOO.Tt.....\n"
    "..OOOOOt......\n"
    "...OOOOo......\n"
    "..OOkkOOo.....\n"
    ".OOOkkOOOo....\n"
    "OOOOOOOOOo....\n"
    "OOOtOOOOOo....\n"
    ".OOOOOOOo.....\n"
    "..ooooo.......";
const char ART_SCOPE[] =
    "...................BB.\n"
    ".................BBBBb\n"
    "...............BBBBBbb\n"
    ".............BBBBBBbb.\n"
    "...........BBBBBBbb...\n"
    ".........BBBBBBbb.....\n"
    "......SBBBBBBbb.......\n"
    ".....SSBBBBbb.........\n"
    "......SSbbb...........\n"
    ".........Ss...........\n"
    ".........Ss...........\n"
    "........S.s...........\n"
    "........S.s...........\n"
    ".......S...s..........\n"
    ".......S...s..........\n"
    "......S....s..........\n"
    "......S.....s.........\n"
    ".....S......s.........\n"
    ".....S......s.........";

// small things for the wall shelves, a trunk and a map
const char ART_BOOKS[] =
    "..........Rr..\n"
    "..........RrG.\n"
    "..........RrGg\n"
    ".BBBBBBBBbRrGg\n"
    ".WWWWWWWWbRrGg\n"
    "YYYYYYYYYYyRrGg\n"
    "WWWWWWWWWWyRrGg\n"
    "VVVVVVVVVVVvRrGg";
const char ART_CANDLE[] =
    "..Y..\n"
    ".YOY.\n"
    ".YOY.\n"
    "..k..\n"
    ".WWw.\n"
    ".WWw.\n"
    ".WWw.\n"
    ".WWw.\n"
    "SSSSs";
const char ART_FLAME[] =
    "YY.\n"
    "YOY\n"
    "YOY";
const char ART_PHOTO[] =
    "TTTTTTTTTTT\n"
    "TBBBBBBBBBt\n"
    "TBsBBBBBsBt\n"
    "TBssssssBBt\n"
    "TBKKsKKsBBt\n"
    "TBsWsWsBBBt\n"
    "TGGssssGGGt\n"
    "TGGGGGGGGGt\n"
    "ttttttttttt";
const char ART_RADIO[] =
    "..........k...\n"
    "...........k..\n"
    "RRRRRRRRRRRRRr\n"
    "RkkkkkkRWWWWRr\n"
    "RkskskkRRRRRRr\n"
    "RkkkkkkRYRsRRr\n"
    "RkskskkRRRRRRr\n"
    "rrrrrrrrrrrrrr";
const char ART_MUG[] =
    "BBBBBB..\n"
    "BWBBBBBB\n"
    "BWBBBB.B\n"
    "BBBBBBBB\n"
    "BBBBBB..\n"
    ".bbbb...";
const char ART_TRUNK[] =
    "...TTTTTTTTTTTTTTTT...\n"
    ".TTTTTTTTTTTTTTTTTTTT.\n"
    "TTTtTTTTTTTTTTTTTTtTTt\n"
    "SSSSSSSSSSSYYSSSSSSSSs\n"
    "TTTtTTTTTTTYyTTTTTtTTt\n"
    "TTTtTTTTTTTTTTTTTTtTTt\n"
    "TTTtTTTTTTTTTTTTTTtTTt\n"
    "TTTtTTTTTTTTTTTTTTtTTt\n"
    "SSSSSSSSSSSSSSSSSSSSSs\n"
    "tttttttttttttttttttttt";
const char ART_MAP[] =
    "tttttttttttttttttttttt\n"
    "tWWWWWWWWWWWWWWWWWWWWt\n"
    "tWGGGWWWWWWWBBBBWWWWWt\n"
    "tWGGGGWWKWWBBBBBBWWWWt\n"
    "tWWGGWWWWKWWBBBBWWWWWt\n"
    "tWWWWWWWWWWKWWWWWWGGWt\n"
    "tWWWWWWKWWWWWKWWWGGGWt\n"
    "tWWGGWWWWWWWWWWKWWGWWt\n"
    "tWGGGGWWWWWWWWWWKWWWWt\n"
    "tWWGGWWWWWWWWWWWWRWRWt\n"
    "tWWWWWWWWWWWWWWWWWRWWt\n"
    "tWWWWWWWWWWWWWWWWRWRWt\n"
    "tWWWWWWWWWWWWWWWWWWWWt\n"
    "tttttttttttttttttttttt";

const char *const furn_art[FURNS] = {
    [F_RUG] = ART_RUG, [F_CHAIR] = ART_CHAIR, [F_SHELF] = ART_SHELF, [F_PLANT] = ART_PLANT, [F_HEARTH] = ART_HEARTH, [F_PINE] = ART_PINE,
    [F_WINDOW] = ART_WINDOW, [F_CLOCK] = ART_CLOCK, [F_RECORDS] = ART_RECORDS, [F_CUSHION] = ART_CUSHION, [F_LIGHTS] = ART_LIGHTS,
    [F_BOOKS] = ART_BOOKS, [F_CANDLE] = ART_CANDLE, [F_PHOTO] = ART_PHOTO, [F_RADIO] = ART_RADIO, [F_MUG] = ART_MUG, [F_TRUNK] = ART_TRUNK, [F_MAP] = ART_MAP,
};
const int furn_kind[FURNS] = {
    [F_LAMP] = FK_FLOOR, [F_PICTURE] = FK_WALL, [F_OLDRUG] = FK_RUG, [F_RUG] = FK_RUG, [F_CHAIR] = FK_FLOOR, [F_SHELF] = FK_FLOOR,
    [F_PLANT] = FK_FLOOR, [F_HEARTH] = FK_FLOOR, [F_PINE] = FK_FLOOR, [F_WINDOW] = FK_WALL, [F_CLOCK] = FK_WALL, [F_RECORDS] = FK_FLOOR,
    [F_CUSHION] = FK_FLOOR, [F_LIGHTS] = FK_CEILING,
    [F_BOOKS] = FK_SHELF, [F_CANDLE] = FK_SHELF, [F_PHOTO] = FK_SHELF, [F_RADIO] = FK_SHELF, [F_MUG] = FK_SHELF, [F_TRUNK] = FK_FLOOR, [F_MAP] = FK_WALL,
};
const int slot_kind[SLOTS] = { FK_WALL, FK_WALL, FK_FLOOR, FK_FLOOR, FK_RUG, FK_CEILING, FK_SHELF, FK_SHELF };

// ---------------- games ----------------
// a little ball of yarn, rolling (four turns)
const char ART_YARNBALL1[] = ".AAAA.\nAaAAAA\nAAaAAA\nAAAaAA\nAAAAaa\n.aaaa.";
const char ART_YARNBALL2[] = ".AAAA.\nAAAaAA\nAAAaAA\nAAAaAA\nAAAaaa\n.aaaa.";
const char ART_YARNBALL3[] = ".AAAA.\nAAAAaA\nAAAaAA\nAAaAAA\nAaAAaa\n.aaaa.";
const char ART_YARNBALL4[] = ".AAAA.\nAAAAAA\naaaaaa\nAAAAAA\nAAAAaa\n.aaaa.";
// yarn wound round and round him
const char ART_TANGLE[] =
    "....A......A.....A....\n"
    "..AA.A...AA.A..AA.A...\n"
    ".A....AAA....AA....A..\n"
    "A....A...A..A..A....A.\n"
    ".A..A.....AA....A..A..\n"
    "..AA.A...A..A..A.AA...\n"
    "......AAA....AA.......";
// the boxes for the shell game, smaller than his hiding box
const char ART_CRATE[] =
    "..cccccccc....cccccccc..\n"
    ".cCCCCCCCCc..cCCCCCCCCc.\n"
    "tTTTTTTTTTCCCCTTTTTTTTTt\n"
    "TTTTTTTTTTCCCCTTTTTTTTTt\n"
    "TTTTTTTTTTCCcCTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTkkkkkTTTTTTTTkkkkkTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTRTTTTTTTTTTTTTTTTkTkTt\n"
    "tttttttttttttttttttttttt";
// the tip of his tail, poking up out of his box
const char ART_TAILTIP[] =
    ".11.\n"
    "1111\n"
    "1111\n"
    "3333\n"
    "3333\n"
    "1111\n"
    "1111\n"
    "3333\n"
    "3333";
// for the menu
const char ART_CRATE_S[] =
    ".cccc..cccc.\n"
    "cCCCCccCCCCc\n"
    "TTTTTCCTTTTt\n"
    "TTTTTCCTTTTt\n"
    "TTTTTTTTTTTt\n"
    "TTkkTTTTkkTt\n"
    "TTTTTTTTTTTt\n"
    "tttttttttttt";

// settings row in the burrow
const char *const size_heads[4] = {
    "22...22\n"
    "2222222\n"
    "5W515W5\n"
    "4544454\n"
    ".44644.",
    ".2.....2.\n"
    "212...212\n"
    "222212222\n"
    "55W515W55\n"
    "455444554\n"
    ".4446444.\n"
    "..44444..",
    ".22.....22.\n"
    "2112...2112\n"
    "22222122222\n"
    "24442124442\n"
    "55W52125W55\n"
    "45554445554\n"
    ".444464444.\n"
    "...44444...",
    ".222.....222.\n"
    "21112...21112\n"
    "2222222222222\n"
    "2444421244442\n"
    "5555521255555\n"
    "555W52125W555\n"
    "4555544455554\n"
    ".44444444444.\n"
    "..444464444..\n"
    "....44444....",
};
const char *const chilis[3] = {
    "..g..\n"
    ".gGg.\n"
    ".RRRr\n"
    "RWRRr\n"
    "RRRRr\n"
    ".RRr.\n"
    ".Rr..\n"
    "Rr...",
    "...g..\n"
    "..g...\n"
    ".gGGg.\n"
    ".RRRRr\n"
    "RWRRRr\n"
    "RWRRRr\n"
    ".RRRr.\n"
    ".RRr..\n"
    "..Rr..\n"
    ".Rr...",
    "....g..\n"
    "...g...\n"
    "..gGGg.\n"
    ".RRRRRr\n"
    "RWRRRRr\n"
    "RWRRRRr\n"
    "RRRRRRr\n"
    ".RRRRr.\n"
    ".RRRr..\n"
    "..RRr..\n"
    "..Rr...\n"
    ".Rr....",
};
// pop-up holes: the dirt lip in front of each hole, a little thrown dirt, the score
const char ART_HOLE_LIP[] =
    ".tT.......................Tt.\n"
    "tTTT..s...............s..TTTt\n"
    "tTTTTTTTTTTTTTTTTTTTTTTTTTTTt";
const char ART_DIRT1[] = "T";
const char ART_DIRT2[] = "TT\ntt";
const char ART_STAR_OFF[] =
    "...w...\n"
    "...w...\n"
    "..www..\n"
    "wwwwwww\n"
    "..www..\n"
    "...w...\n"
    "...w...";
const char ART_STAR_PING[] =
    "....Y....\n"
    "....Y....\n"
    "...YYY...\n"
    "..YYWYY..\n"
    "YYYWWWYYY\n"
    "..YYWYY..\n"
    "...YYY...\n"
    "....Y....\n"
    "....Y....";
// for the play board in the menu: him peeking out of a hole, and a star
const char ART_HOLES_S[] =
    "..44....44.....Y...\n"
    ".4154..4514....Y...\n"
    ".4522222254...YYY..\n"
    "..22212222..YYYWYYY\n"
    ".2455145542...YYY..\n"
    ".4W5554W554....Y...\n"
    "KKKKKKKKKKKK...Y...\n"
    "tTKKKKKKKKTt.......\n"
    "tTTTTTTTTTTt.......";
const char ART_OLD_PC[] =
    ".CCCCCCCCCC.\n"
    "CCCCCCCCCCCc\n"
    "CCKKKKKKKKCc\n"
    "CCKGKKKKKKCc\n"
    "CCKKGKKKKKCc\n"
    "CCKGKGGKKKCc\n"
    "CCCCCCCCCCCc\n"
    "CCCCCCCCcGCc\n"
    ".cccccccccc.\n"
    "...cccccc...\n"
    ".CCCCCCCCCC.\n"
    ".cccccccccc.";
const char ART_GLOBE_BIG[] =
    "....HHHH....\n"
    "..HHWHhhHH..\n"
    ".HWWhhhhhhH.\n"
    ".HWhhhGhhhH.\n"
    "HWhhhGGGhhhH\n"
    "HhhhGGGGGhhH\n"
    "HhWhGGGGGWhH\n"
    ".HhhhhthhhH.\n"
    "..HWWWtWWH..\n"
    ".tTTTTTTTTt.\n"
    ".tTTTTTTTTt.\n"
    ".tttttttttt.";
