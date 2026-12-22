/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: plain words for Felucca's own pages (the drum grid, the pages behind the buttons, the header's messages).
 * Included by ui.c. Only what is drawn changes, and only once kids_boot ran: the names in params.c and the engines stay
 * as they are, since editors and stored files go by them.
 * A table is one string: from, to, from, to .., an empty one ends it. A word it does not have is shown as it is. */
static uint8_t kids_ui __attribute__((section(".pool")));     /* kids_boot ran: the band screen, the tiles, these words */
#if CANOE_KIDS
#define W(a, b) a "\0" b "\0"
static const char KIDS_LABEL[] =                       /* a card's name: 7 letters at most fit */
    W("LANE", "DRUM") W("ACC", "LOUD") W("VEL", "LOUD") W("LEN", "LONG") W("RATCH", "REPEAT") W("NUDGE", "SHIFT")
    W("BPM", "SPEED") W("SWG", "BOUNCE") W("CLK", "LEADER") W("LEVEL", "LOUD") W("LVL", "LOUD") W("PAN", "SIDE")
    W("REV", "HALL") W("DLY", "ECHO") W("CHO", "WIDE") W("DST", "FUZZ") W("MUTE", "QUIET")
    W("ATK", "START") W("DEC", "DROP") W("SUS", "STAY") W("REL", "END") W("ESYNC", "ON BEAT")
    W("FLT", "BRIGHT") W("PIT", "HIGH") W("SHP", "SHAPE") W("DIST", "FUZZ") W("AMP", "LOUD") W("RATE", "SPEED") W("WAVE", "SHAPE")
    W("WAVE2", "SHAPE 2") W("PHS", "BEGIN") W("SYNC", "ON BEAT") W("TRIG", "BEGIN") W("POL", "WAY")
    W("SLCR", "CHOP") W("PAT", "PATTERN") W("DEPTH", "DEEP") W("INSRT", "EXTRA") W("INS A", "A") W("INS B", "B")
    W("INS C", "C") W("DRIVE", "FUZZ") W("BITS", "CRUNCH") W("LPF", "BRIGHT") W("FDBK", "AGAIN") W("COLR", "COLOR")
    W("DAMP", "SOFT") W("CRT", "SPEED") W("CDP", "DEEP")
    W("ROOT", "FIRST") W("SCL", "NOTES") W("QNT", "FIT") W("TRN", "MOVE") W("CHRD", "CHORD") W("VOIC", "SPREAD")
    W("MODE", "KIND") W("TYPE", "KIND") W("OCT", "HIGH") W("GATE", "LONG") W("PROB", "CHANCE") W("ORD", "ORDER")
    W("SEC", "PART") W("REPS", "TIMES") W("EVENT", "MOVES") W("PARAM", "KNOB") W("VALUE", "AMOUNT") W("COND", "WHEN")
    W("QNTZ", "TIDY") W("NUDGED", "SHIFTED") W("AUTO", "AMOUNT") W("LOCK", "FIXED")
    W("VCE", "KEYS") W("GLD", "SLIDE") W("GLMOD", "SLIDES") W("PRIO", "WINS") W("ALLOC", "TURNS") W("DTUNE", "THICK")
    W("SPRD", "WIDE") W("AT", "PRESS") W("ATDST", "MOVES") W("ATAMT", "AMOUNT")
    W("SRC1", "FROM") W("SRC2", "FROM") W("SRC3", "FROM") W("SRC4", "FROM") W("DST1", "MOVES") W("DST2", "MOVES")
    W("DST3", "MOVES") W("DST4", "MOVES") W("AMT1", "AMOUNT") W("AMT2", "AMOUNT") W("AMT3", "AMOUNT") W("AMT4", "AMOUNT")
    W("ENG", "KIND") W("FAV", "LOVE") W("AMT", "AMOUNT") W("FLAG", "EXTRA") W("HATCL", "HAT") W("HATOP", "OPEN")
    /* the engines' (EDIT) */
    W("DTN", "THICK") W("DTUN", "THICK") W("NOIS", "HISS") W("CUT", "BRIGHT") W("RES", "ZING") W("DRV", "FUZZ")
    W("KTR", "FOLLOW") W("DCW", "BRIGHT") W("ENV", "MOVE") W("SUB", "DEEP") W("FOLD", "BUZZ") W("DUTY", "WIDTH")
    W("PW", "WIDTH") W("CRSH", "CRUNCH") W("SWP", "SWOOP") W("VIB", "WOBBLE") W("ARP", "RUN") W("SET", "SOUND")
    W("SRC", "SOUND") W("VOWL", "MOUTH") W("VOWL2", "LIPS") W("BRTH", "BREATH") W("Q", "SHARP") W("RAND", "RANDOM")
    W("INT2", "NOTE 2") W("INT3", "NOTE 3") W("REG", "PIPES") W("PERC", "POP") W("ROTR", "SPIN") W("POS", "WHERE")
    W("DENS", "MANY") W("PTCH", "HIGH") W("MODEL", "THING") W("STRC", "SHAPE") W("BRIT", "BRIGHT") W("EXC", "HIT")
    W("DECY", "LONG") W("DCAY", "LONG") W("FREQ", "HIGH") W("TRK", "FOLLOW") W("DRFT", "DRIFT") W("ALG", "PLAN")
    W("FB", "BUZZ") W("MLVL", "BRIGHT") W("MRAT", "METAL") W("MEG", "MOVE") W("VMOD", "TOUCH") W("DIV", "PIECES");
static const char KIDS_VALUE[] =
    W("ACC", "LOUD") W("SLD", "SLIDE") W("A+S", "BOTH") W("TIE", "LONG") W("REST", "QUIET")
    W("CHR", "ALL") W("MAJ", "HAPPY") W("MIN", "SAD") W("DOR", "JAZZY") W("PEN", "EASY") W("MPEN", "EASY 2")
    W("HARM", "SPOOKY") W("PHRY", "DESERT") W("LYD", "MAGIC") W("LOC", "WEIRD") W("MEL", "FANCY") W("BLUES", "COOL")
    W("WHOLE", "SPACE") W("DIMHW", "CREEPY") W("DIMWH", "CREEPY2")
    W("SNAP", "KEYS") W("SEQ", "ALL") W("SEQ+T", "ALL +") W("DIA3", "3 NOTES") W("DIA7", "4 NOTES") W("DOM7", "BLUESY")
    W("MAJ7", "DREAMY") W("MIN7", "MELLOW") W("SUS4", "FLOATY") W("POW", "POWER") W("CLOSE", "NEAR") W("INV1", "MIXED 1")
    W("INV2", "MIXED 2") W("+OCT", "+ LOW")
    W("SIN", "WAVY") W("TRI", "POINTY") W("SAW", "BUZZY") W("SQR", "SQUARE") W("PLS", "PULSE") W("S&H", "RANDOM")
    W("NOIS", "HISS") W("PWM", "WOBBLY") W("SUB", "DEEP") W("BI", "BOTH") W("UNI", "BIG")
    W("LFO", "WOBBLE") W("ENV", "SHAPE") W("VEL", "TOUCH") W("RAND", "RANDOM") W("MODW", "WHEEL") W("AT", "PRESS")
    W("EXPR", "PEDAL") W("SLEW", "SMOOTH")
    W("DN", "DOWN") W("UPDN", "UP DOWN") W("DNUP", "DOWN UP") W("RND", "RANDOM") W("ORD", "MY WAY") W("CONV", "IN")
    W("DIVG", "OUT") W("GATE", "CUT") W("STUT", "STUTTER") W("PHASR", "SWOOSH") W("FLANG", "JET") W("CHOR", "WIDE")
    W("LP", "DARK") W("BP", "MIDDLE") W("HP", "THIN") W("POLY", "MANY") W("MONO", "ONE") W("LEG", "SMOOTH")
    W("ROT", "NEXT") W("REUSE", "SAME") W("INT", "ME") W("TRS", "CABLE") W("ANLG", "WARM") W("LFSR", "ROBOT")
    W("HATCL", "HAT") W("HATOP", "OPEN") W("STD", "NORMAL") W("PERC", "SMALL") W("MAN", "MINE")
    W("USR1", "MINE 1") W("USR2", "MINE 2") W("USR3", "MINE 3") W("STRNG", "STRING") W("MEMB", "SKIN") W("SYMP", "SITAR")
    W("MODAL", "BELL") W("MELLO", "MELLOW") W("HOLLW", "HOLLOW") W("SMOOT", "SMOOTH");
static const char KIDS_TITLE[] =                       /* 11 letters at most (page_title) */
    W("GRID", "DRUMS") W("DETAIL", "EACH STEP") W("AUTOMATION", "MOVES") W("ENV", "SHAPE") W("ENV DEST", "SHAPE 2")
    W("LFO", "WOBBLE") W("LFO 2", "WOBBLE 2") W("LFO DEST", "WOBBLES") W("MOD", "LINKS") W("FX", "EFFECTS")
    W("SLICER", "CHOPPER") W("INSERT", "EXTRA") W("INSERT 2", "EXTRA 2") W("DLY", "ECHO") W("REVERB", "HALL")
    W("CHORUS", "WIDE") W("SCL", "NOTES") W("CHORD", "CHORDS") W("ARP", "RUNS") W("ARP 2", "RUNS 2") W("MIXER", "LOUDNESS")
    W("CLOCK", "SPEED") W("LANES", "DRUMS") W("LANES 2", "DRUMS 2") W("SLICES", "PIECES") W("VOICE", "KEYS")
    W("VOICE 2", "KEYS 2") W("VOICE 3", "KEYS 3") W("USER", "SAVE SOUND") W("PRESETS", "SOUNDS") W("PHRASES", "TUNES")
    W("PROJECT", "MY SONGS") W("TOOLS", "TIDY UP") W("OPERATOR", "PARTS") W("OP ENV", "PART SHAPE") W("OPERATOR 2", "PARTS 2")
    W("OSC", "SOUND") W("FLT", "TONE") W("FILTER", "TONE") W("PHS", "SOUND") W("LINE", "TONE") W("CHIP", "SOUND") W("MOTN", "MOVE")
    W("SET", "SOUND") W("VOWL", "MOUTH") W("BARS", "PIPES") W("GRAN", "SOUND") W("SPRY", "SPRAY") W("EXCT", "HIT")
    W("SRC", "SOUND") W("OPS", "PARTS") W("PATCH", "SOUND") W("SLCE", "SOUND");
static const char KIDS_SAY[] =                         /* a message, whole: 23 letters at most */
    W("STOP TO EDIT", "PRESS PLAY TO STOP") W("STOP TO SAVE", "PRESS PLAY, THEN SAVE") W("STOP TO ERASE", "PRESS PLAY TO STOP")
    W("STOP TO UNDO", "PRESS PLAY TO STOP") W("STOP SONG FIRST", "PRESS PLAY TO STOP") W("NOTHING TO UNDO", "NOTHING TO TAKE BACK")
    W("AUTOMATION FULL", "NO ROOM FOR MORE") W("AUTOMATION CLEARED", "MOVES ARE GONE") W("PATTERN CLEARED", "NOTES ARE GONE")
    W("SEQUENCE CLEARED", "NOTES ARE GONE") W("SECTION DELETED", "PART IS GONE") W("STEP CLEARED", "STEP IS EMPTY")
    W("STEP RESET", "STEP IS NORMAL") W("NOTHING TO RESET", "ALREADY NORMAL") W("NOTHING TO CLEAR", "ALREADY EMPTY")
    W("QUANTIZE ON: SEQ>AUTO", "TIDY IS ON") W("ACC PLAYS 127", "ALREADY LOUD") W("BPM LOCKED", "SPEED IS LOCKED")
    W("SOUND INIT", "PLAIN SOUND") W("CLEAN INIT", "PLAIN SOUND") W("LANE KEYS RECORD", "BLACK KEYS RECORD")
    W("KEYS RECORD LIVE", "PLAY THE KEYS") W("EMPTY SLOT", "NOTHING HERE YET") W("NO LOCKS", "NOTHING FIXED")
    W("RELEASE KEYS", "LET GO OF THE KEYS") W("TAP: CLK IS EXT", "ANOTHER BOX LEADS") W("RESTART: CLK IS EXT", "ANOTHER BOX LEADS")
    W("NO CLOCK (TRS)", "NO BEAT ON THE CABLE") W("MUTES PUT BACK", "ALL HEARD AGAIN") W("MIX PUT BACK", "OLD LOUDNESS IS BACK")
    W("SCALE PUT BACK", "OLD NOTES ARE BACK") W("FX ALL OFF", "EFFECTS OFF") W("SAVE ERROR", "IT DID NOT SAVE")
    W("SAVE FORMAT ERROR", "IT DID NOT SAVE") W("EUCLID APPLIED", "NEW BEAT") W("SONG CLEARED", "SONG IS EMPTY")
    W("QUANTIZE IS ON", "TIDY IS ON") W("NUDGE ADDED", "SHIFT ADDED") W("RATCH ADDED", "REPEAT ADDED") W("LOCK ADDED", "FIXED") W("LOCKS CLEARED", "NOTHING FIXED")
    W("[K3] ADD SECTION", "[K3] ADD A PART") W("[SAVE] PROJECT A-D", "[SAVE] MY SONGS")
    /* parts of a message (ui_say), or of the list of MOVES */
    W("ENGINE ", "SOUND ") W("UNDO/REDO ", "TAKE BACK ") W(" MUTED", " IS QUIET")
    W("MODW ", "WOBBLE ") W("VEL ", "LOUD ") W("EVENT ", "MOVES ") W("  LOCK ", "  FIXED ") W("NUDGED ", "SHIFTED ")
    W("QUANTIZE", "TIDY") W("+ ADD LOCK", "+ ADD ONE") W("+ ADD RATCH", "+ ADD REPEAT") W("+ ADD NUDGE", "+ ADD SHIFT") W("+ SHOW VEL", "+ SHOW LOUD") W("+ HIDE VEL", "+ HIDE LOUD")
    W("LOCK", "FIXED") W("AUTO", "MOVES")
    W("CHORD KEYS OFF", "ONE KEY, ONE NOTE") W("[K1] DIA3: IN-KEY CHORDS", "[K1] ONE KEY, 3 NOTES")
    W("NO CHORDS ON KITS", "DRUMS HAVE NO CHORDS");
#undef W
static const char *kids_word(const char *tab, const char *s)
{
    if (!kids_ui || !s[0])
        return s;
    while (*tab) {
        const char *to = tab + str_len(tab) + 1u;
        if (tab[0] == s[0] && str_eq(tab, s))
            return to;
        tab = to + str_len(to) + 1u;
    }
    return s;
}
#define KIDS_WORD(tab, s) kids_word(tab, s)
#else
#define KIDS_WORD(tab, s) (s)
#endif
