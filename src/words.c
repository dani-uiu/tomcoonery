#include "words.h"

#ifdef __APPLE__
#define STARTUP_EN "At login"
#define STARTUP_ES "Al iniciar"
#else
#define STARTUP_EN "With Windows"
#define STARTUP_ES "Con Windows"
#endif


int lang;

// Hats, neckwear and loot: a name, then the line he would say about it if he spoke.
static const char *const en[W_COUNT] = {
    [W_APP] = "Tomcoonery",
    [W_OPEN] = "Visit the burrow", [W_SNACK] = "Toss a snack", [W_BERRY] = "Strawberry", [W_DONUT] = "Donut", [W_COTTON] = "Cotton candy",
    [W_HOME] = "Send him home", [W_BACK] = "Call him back", [W_SOUND_ON] = "Sound", [W_SOUND_OFF] = "Sound", [W_QUIT] = "Goodbye",
    [W_CLOSET] = "Closet", [W_STASH] = "Stash", [W_FUR] = "Fur", [W_YARN] = "Yarn",
    [W_SIZE] = "Size", [W_SOUND] = "Sound", [W_MISCHIEF] = "Mischief", [W_STARTUP] = STARTUP_EN, [W_LANGUAGE] = "Language",
    [W_NAME_HINT] = "Click the sign to rename him",
    [W_SIZE_N] = "Small", "Medium", "Large", "Huge",
    [W_SOUND_N] = "Off", "Soft", "Loud",
    [W_MISCHIEF_N] = "Calm", "Normal", "Menace",
    [W_ON] = "On", [W_OFF] = "Off",
    [W_NOT_FOUND] = "Not found yet. He is looking.", [W_EMPTY] = "An empty spot. For now.", [W_TAKE_OFF] = "Click again to take it off.",
    [W_TIMES] = "Found %d times.", [W_LANG_NAME] = "English", [W_DEFAULT_NAME] = "Tom", [W_TIP] = "He keeps what he takes down here.",
    [W_BYE] = "Close", [W_RENAME] = "Type a name, then Enter.", [W_SNACK_TIP] = "Right-click him for snacks.",
    [W_FUR_N] = "Classic", "Cinnamon", "Midnight", "Oat milk", "Red panda", "Blueberry", "Strawberry", "Matcha",
    [W_YARN_N] = "Tomato", "Tangerine", "Butter", "Moss", "Sky", "Plum", "Blush", "Cream",
    [W_HAT_N] = "Bare head\nThe natural look.",
    "Beanie\nKnitted by a suspicious grandmother.", "Straw hat\nFor honest work, in theory.",
    "Party hat\nNobody told him whose party.", "Flower\nIt was already picked. By him.",
    "Paper hat\nFolded from someone's homework.", "Traffic cone\nThe road is fine. Probably.",
    "Saucepan\nProtects against soup.", "Mushroom\nDo not eat the hat.",
    "Crown\nWon the election one to nothing.", "Top hat\nFor important nothing.",
    "Propeller cap\nIt does not fly. He checked.", "Frog\nThe frog knows.",
    "Nightcap\nBedtime is whenever.", "Fried egg\nStill warm.", "Pigeon\nIt chose him.",
    [W_NECK_N] = "Nothing\nUnderdressed. Overconfident.",
    "Scarf\nVery stylish while fleeing.", "Bow tie\nHe has a meeting with a bin.", "Bandana\nAbout as subtle as a siren.",
    "Necktie\nBusiness casual burglary.", "Bell\nA terrible choice for a thief.", "Flower lei\nOn holiday from crime.",
    [W_LOOT_N] = "Sock\nLeft.", "Another sock\nAlso left.", "Boot\nIt came with a fish.", "Spoon\nSomewhere, a soup waits.",
    "Semicolon\nSomething no longer compiles.", "Key\nNot to anything here. He tried.", "Rubber duck\nKnows about your bugs.",
    "Fish bone\nDinner, previously.", "Marble\nOr a very small planet.", "Floppy disk\nThe save icon, in person.",
    "Cookie\nYou accepted it.", "USB stick\nGoes in on the third try.", "Light bulb\nAn idea. Not his.",
    "Mug\nWorld's Okayest Thief.", "Cactus\nStolen once, regretted twice.", "Teapot\nSays it is from Utah.",
    "Gem\nGlass. Don't tell him.", "Pizza slice\nEvidence. He is eating it slowly.", "Alarm clock\nFive more minutes. He took them.",
    "Your cursor\nA spare. Yours still works.", "Letter\nUnread. It will stay that way.", "Trophy\nFirst place in something.",
    "Esc key\nHe used it.", "The moon\nHe will put it back tomorrow.",
};

static const char *const es[W_COUNT] = {
    [W_APP] = "Tomcoonery",
    [W_OPEN] = "Visitar la madriguera", [W_SNACK] = "Aventar un antojito", [W_BERRY] = "Fresa", [W_DONUT] = "Dona", [W_COTTON] = "Algodón de azúcar",
    [W_HOME] = "Mandarlo a casa", [W_BACK] = "Llamarlo de vuelta", [W_SOUND_ON] = "Sonido", [W_SOUND_OFF] = "Sonido", [W_QUIT] = "Adiós",
    [W_CLOSET] = "Clóset", [W_STASH] = "Botín", [W_FUR] = "Pelaje", [W_YARN] = "Estambre",
    [W_SIZE] = "Tamaño", [W_SOUND] = "Sonido", [W_MISCHIEF] = "Travesura", [W_STARTUP] = STARTUP_ES, [W_LANGUAGE] = "Idioma",
    [W_NAME_HINT] = "Haz clic en el letrero para renombrarlo",
    [W_SIZE_N] = "Chico", "Mediano", "Grande", "Enorme",
    [W_SOUND_N] = "Apagado", "Bajito", "Fuerte",
    [W_MISCHIEF_N] = "Tranquilo", "Normal", "Amenaza",
    [W_ON] = "Sí", [W_OFF] = "No",
    [W_NOT_FOUND] = "Todavía no lo encuentra. Ahí anda.", [W_EMPTY] = "Un hueco vacío. Por ahora.", [W_TAKE_OFF] = "Otro clic para quitárselo.",
    [W_TIMES] = "Lo ha encontrado %d veces.", [W_LANG_NAME] = "Español", [W_DEFAULT_NAME] = "Tom", [W_TIP] = "Aquí abajo guarda lo que se lleva.",
    [W_BYE] = "Cerrar", [W_RENAME] = "Escribe un nombre y da Enter.", [W_SNACK_TIP] = "Clic derecho en él para darle antojitos.",
    [W_FUR_N] = "Clásico", "Canela", "Medianoche", "Leche de avena", "Panda rojo", "Mora azul", "Fresa", "Matcha",
    [W_YARN_N] = "Jitomate", "Mandarina", "Mantequilla", "Musgo", "Cielo", "Ciruela", "Rubor", "Crema",
    [W_HAT_N] = "Sin nada\nAl natural.",
    "Gorrito\nLo tejió una abuela sospechosa.", "Sombrero de paja\nPara trabajo honrado, en teoría.",
    "Gorro de fiesta\nNadie le dijo de quién era la fiesta.", "Flor\nYa estaba cortada. Por él.",
    "Gorro de papel\nDoblado con la tarea de alguien.", "Cono\nLa calle está bien. Quizá.",
    "Cacerola\nProtege contra la sopa.", "Hongo\nNo te comas el sombrero.",
    "Corona\nGanó la elección uno a cero.", "Sombrero de copa\nPara asuntos importantes de nada.",
    "Gorra con hélice\nNo vuela. Ya lo comprobó.", "Rana\nLa rana sabe.",
    "Gorro de dormir\nLa hora de dormir es cuando sea.", "Huevo frito\nTodavía tibio.", "Paloma\nElla lo eligió a él.",
    [W_NECK_N] = "Nada\nPoca ropa, mucha confianza.",
    "Bufanda\nMuy elegante para huir.", "Moño\nTiene junta con un bote de basura.", "Paliacate\nDiscreto como una sirena.",
    "Corbata\nRobo casual de negocios.", "Cascabel\nPésima idea para un ladrón.", "Collar de flores\nDe vacaciones del crimen.",
    [W_LOOT_N] = "Calcetín\nIzquierdo.", "Otro calcetín\nTambién izquierdo.", "Bota\nVenía con todo y pescado.", "Cuchara\nEn algún lugar, una sopa espera.",
    "Punto y coma\nAlgo ya no compila.", "Llave\nNo es de nada de aquí. Ya probó.", "Patito de hule\nSabe de tus bugs.",
    "Espina de pescado\nAntes era la cena.", "Canica\nO un planeta muy chiquito.", "Disquete\nEl icono de guardar, en persona.",
    "Galleta\nTú la aceptaste.", "Memoria USB\nEntra al tercer intento.", "Foco\nUna idea. No es suya.",
    "Taza\nAl ladrón más o menos del mundo.", "Cactus\nLo robó una vez y se arrepintió dos.", "Tetera\nDice que es de Utah.",
    "Gema\nEs vidrio. No le digas.", "Rebanada de pizza\nEvidencia. Se la come despacio.", "Despertador\nCinco minutos más. Se los llevó.",
    "Tu cursor\nEs de repuesto. El tuyo sigue jalando.", "Carta\nSin leer. Así se va a quedar.", "Trofeo\nPrimer lugar en algo.",
    "Tecla Esc\nYa la usó.", "La luna\nMañana la devuelve.",
};

const char *tr(int id) {
    const char *s = (lang ? es : en)[id];
    return s ? s : en[id] ? en[id] : "";
}

