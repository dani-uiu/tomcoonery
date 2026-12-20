#include "words.h"

#ifdef __APPLE__
#define COMPUTER_EN "your Mac"
#define COMPUTER_ES "tu Mac"
#else
#define COMPUTER_EN "your computer"
#define COMPUTER_ES "la computadora"
#endif


int lang;

// Hats, neckwear and loot: a name, then the line he would say about it if he spoke.
static const char *const en[W_COUNT] = {
    [W_APP] = "Tomcoonery",
    [W_OPEN] = "Visit the burrow", [W_SNACK] = "Toss a snack", [W_BERRY] = "Strawberry", [W_DONUT] = "Donut", [W_COTTON] = "Cotton candy",
    [W_HOME] = "Send him home", [W_BACK] = "Call him back", [W_SOUND_ON] = "Sound", [W_SOUND_OFF] = "Sound", [W_QUIT] = "Goodbye",
    [W_CLOSET] = "Closet", [W_STASH] = "Stash", [W_FUR] = "Fur", [W_YARN] = "Yarn",
    [W_SIZE] = "Size", [W_SOUND] = "Sound", [W_MISCHIEF] = "Mischief", [W_STARTUP] = "At startup", [W_LANGUAGE] = "Language",
    [W_NAME_HINT] = "Click the sign to rename him",
    [W_SIZE_N] = "Small", "Medium", "Large", "Huge",
    [W_SOUND_N] = "Off", "Soft", "Loud",
    [W_MISCHIEF_N] = "Calm", "Normal", "Menace",
    [W_ON] = "On", [W_OFF] = "Off",
    [W_SEASONS] = "Seasons", [W_SEASONS_TIP] = "Snow on your windows in winter, and whatever each season brings. He stays either way.",
    [W_STARTUP_TIP] = "Whether he comes out by himself when you turn on " COMPUTER_EN ".", [W_STARTUP_N] = "Comes out", "You open him",
    [W_DECOR_TIP] = "Click to swap it.", [W_DECOR_EMPTY] = "Click to put something here.", [W_DECOR_NONE] = "He has not found anything for here yet.",
    [W_NOT_FOUND] = "Not found yet. He is looking.", [W_EMPTY] = "An empty spot. For now.", [W_TAKE_OFF] = "Click again to take it off.",
    [W_TIMES] = "Found %d times.", [W_LANG_NAME] = "English", [W_DEFAULT_NAME] = "Tom", [W_TIP] = "He keeps what he takes down here.",
    [W_BYE] = "Close", [W_RENAME] = "Type a name, then Enter.", [W_SNACK_TIP] = "Right-click him for snacks.",
    [W_PLAY] = "Play with him", [W_PLAY_YARN] = "Yarn on a string", [W_PLAY_SHELL] = "Which box?", [W_PLAY_HOLES] = "Peekaboo holes",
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
    "Earmuffs\nHe can't hear you. Convenient.", "Pompom hat\nThe pompom does all the work.",
    "Fur hat\nNot his fur. He checked.", "Antlers\nPulls no sleigh. Asks for snacks.",
    [W_NECK_N] = "Nothing\nUnderdressed. Overconfident.",
    "Scarf\nVery stylish while fleeing.", "Bow tie\nHe has a meeting with a bin.", "Bandana\nAbout as subtle as a siren.",
    "Necktie\nBusiness casual burglary.", "Bell\nA terrible choice for a thief.", "Flower lei\nOn holiday from crime.",
    "Long scarf\nTrips him twice a day.", "Mittens on a string\nSo he can't lose them. He will.",
    [W_LOOT_N] = "Sock\nLeft.", "Another sock\nAlso left.", "Boot\nIt came with a fish.", "Spoon\nSomewhere, a soup waits.",
    "Semicolon\nSomething no longer compiles.", "Key\nNot to anything here. He tried.", "Rubber duck\nKnows about your bugs.",
    "Fish bone\nDinner, previously.", "Marble\nOr a very small planet.", "Floppy disk\nThe save icon, in person.",
    "Cookie\nYou accepted it.", "USB stick\nGoes in on the third try.", "Light bulb\nAn idea. Not his.",
    "Mug\nWorld's Okayest Thief.", "Cactus\nStolen once, regretted twice.", "Teapot\nSays it is from Utah.",
    "Gem\nGlass. Don't tell him.", "Pizza slice\nEvidence. He is eating it slowly.", "Alarm clock\nFive more minutes. He took them.",
    "Your cursor\nA spare. Yours still works.", "Letter\nUnread. It will stay that way.", "Trophy\nFirst place in something.",
    "Esc key\nHe used it.", "The moon\nHe will put it back tomorrow.",
    "Lost mitten\nThe other one is out there.", "Pine cone\nHe thinks it is a tiny tree.", "Snow globe\nA whole town. He shook it.",
    "Icicle\nIt keeps getting smaller.",
    [W_FURN_N] = "Floor lamp\nIt was here when he moved in.", "Picture\nThe outside, but safer.", "Round rug\nHides a stain. Don't ask.",
    "Striped rug\nSomeone's doormat, once.", "Armchair\nHe carried it in alone. Somehow.", "Bookshelf\nHe has read none of these.",
    "Plant\nWatered when he remembers.", "Fireplace\nNobody asked where the smoke goes.", "Little pine\nFrom a lot that won't miss it.",
    "Window\nThe view is mostly dirt. He doesn't mind.", "Clock\nAlways says snack time.", "Record player\nOne record. He loves it.",
    "Big cushion\nFor naps between naps.", "String lights\nPlugged into nothing. Still on.",
    "Pile of books\nHe uses them to reach things.", "Candle\nSmells like cookies. It is not a cookie.", "Photo\nHim, on a good day.",
    "Radio\nOnly gets one station.", "Mug\nThere is always a little bit left.", "Trunk\nFull of things he will need someday.", "Map\nOf the neighborhood. The bins are marked.",
    [W_SLOT_N] = "Left wall", "Right wall", "Left corner", "Right corner", "Floor", "Ceiling", "Left shelf", "Right shelf",
};

static const char *const es[W_COUNT] = {
    [W_APP] = "Tomcoonery",
    [W_OPEN] = "Visitar la madriguera", [W_SNACK] = "Aventar un antojito", [W_BERRY] = "Fresa", [W_DONUT] = "Dona", [W_COTTON] = "Algodón de azúcar",
    [W_HOME] = "Mandarlo a casa", [W_BACK] = "Llamarlo de vuelta", [W_SOUND_ON] = "Sonido", [W_SOUND_OFF] = "Sonido", [W_QUIT] = "Adiós",
    [W_CLOSET] = "Clóset", [W_STASH] = "Botín", [W_FUR] = "Pelaje", [W_YARN] = "Estambre",
    [W_SIZE] = "Tamaño", [W_SOUND] = "Sonido", [W_MISCHIEF] = "Travesura", [W_STARTUP] = "Al encender", [W_LANGUAGE] = "Idioma",
    [W_NAME_HINT] = "Haz clic en el letrero para renombrarlo",
    [W_SIZE_N] = "Chico", "Mediano", "Grande", "Enorme",
    [W_SOUND_N] = "Apagado", "Bajito", "Fuerte",
    [W_MISCHIEF_N] = "Tranquilo", "Normal", "Amenaza",
    [W_ON] = "Sí", [W_OFF] = "No",
    [W_SEASONS] = "Temporadas", [W_SEASONS_TIP] = "Nieve en tus ventanas en invierno y lo que traiga cada temporada. Él se queda igual.",
    [W_STARTUP_TIP] = "Si sale solito cuando prendes " COMPUTER_ES ".", [W_STARTUP_N] = "Sale solo", "Lo abres tú",
    [W_DECOR_TIP] = "Clic para cambiarlo.", [W_DECOR_EMPTY] = "Clic para poner algo aquí.", [W_DECOR_NONE] = "Todavía no encuentra nada para aquí.",
    [W_NOT_FOUND] = "Todavía no lo encuentra. Ahí anda.", [W_EMPTY] = "Un hueco vacío. Por ahora.", [W_TAKE_OFF] = "Otro clic para quitárselo.",
    [W_TIMES] = "Lo ha encontrado %d veces.", [W_LANG_NAME] = "Español", [W_DEFAULT_NAME] = "Tom", [W_TIP] = "Aquí abajo guarda lo que se lleva.",
    [W_BYE] = "Cerrar", [W_RENAME] = "Escribe un nombre y da Enter.", [W_SNACK_TIP] = "Clic derecho en él para darle antojitos.",
    [W_PLAY] = "Jugar con él", [W_PLAY_YARN] = "Estambre con hilo", [W_PLAY_SHELL] = "¿En qué caja está?", [W_PLAY_HOLES] = "Hoyitos",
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
    "Orejeras\nNo te oye. Qué conveniente.", "Gorro con pompón\nEl pompón hace todo el trabajo.",
    "Gorro de peluche\nNo es su pelo. Ya revisó.", "Cuernos de reno\nNo jala ningún trineo. Pide antojitos.",
    [W_NECK_N] = "Nada\nPoca ropa, mucha confianza.",
    "Bufanda\nMuy elegante para huir.", "Moño\nTiene junta con un bote de basura.", "Paliacate\nDiscreto como una sirena.",
    "Corbata\nRobo casual de negocios.", "Cascabel\nPésima idea para un ladrón.", "Collar de flores\nDe vacaciones del crimen.",
    "Bufanda larga\nLo hace tropezar dos veces al día.", "Guantes con cordón\nPara que no los pierda. Los va a perder.",
    [W_LOOT_N] = "Calcetín\nIzquierdo.", "Otro calcetín\nTambién izquierdo.", "Bota\nVenía con todo y pescado.", "Cuchara\nEn algún lugar, una sopa espera.",
    "Punto y coma\nAlgo ya no compila.", "Llave\nNo es de nada de aquí. Ya probó.", "Patito de hule\nSabe de tus bugs.",
    "Espina de pescado\nAntes era la cena.", "Canica\nO un planeta muy chiquito.", "Disquete\nEl icono de guardar, en persona.",
    "Galleta\nTú la aceptaste.", "Memoria USB\nEntra al tercer intento.", "Foco\nUna idea. No es suya.",
    "Taza\nAl ladrón más o menos del mundo.", "Cactus\nLo robó una vez y se arrepintió dos.", "Tetera\nDice que es de Utah.",
    "Gema\nEs vidrio. No le digas.", "Rebanada de pizza\nEvidencia. Se la come despacio.", "Despertador\nCinco minutos más. Se los llevó.",
    "Tu cursor\nEs de repuesto. El tuyo sigue jalando.", "Carta\nSin leer. Así se va a quedar.", "Trofeo\nPrimer lugar en algo.",
    "Tecla Esc\nYa la usó.", "La luna\nMañana la devuelve.",
    "Guante perdido\nEl otro anda por ahí.", "Piña de pino\nCree que es un árbol chiquito.", "Esfera de nieve\nUn pueblo entero. Ya lo agitó.",
    "Carámbano\nCada vez está más chiquito.",
    [W_FURN_N] = "Lámpara\nYa estaba cuando se mudó.", "Cuadro\nEl exterior, pero sin riesgos.", "Tapete redondo\nTapa una mancha. No preguntes.",
    "Tapete de rayas\nAntes era el tapete de alguien.", "Sillón\nLo metió él solo. Nadie sabe cómo.", "Librero\nNo ha leído ninguno.",
    "Planta\nLa riega cuando se acuerda.", "Chimenea\nNadie preguntó a dónde sale el humo.", "Pinito\nDe un lote que no lo va a extrañar.",
    "Ventana\nSe ve pura tierra. A él le gusta.", "Reloj\nSiempre marca la hora del antojito.", "Tocadiscos\nTiene un solo disco. Lo ama.",
    "Cojín grande\nPara siestas entre siestas.", "Foquitos\nNo están conectados a nada. Y prenden.",
    "Pila de libros\nLas usa para alcanzar cosas.", "Vela\nHuele a galleta. No es galleta.", "Foto\nÉl, en un buen día.",
    "Radio\nSolo agarra una estación.", "Taza\nSiempre le queda un poquito.", "Baúl\nLleno de cosas que algún día va a usar.", "Mapa\nDel barrio. Tiene marcados los botes de basura.",
    [W_SLOT_N] = "Pared izquierda", "Pared derecha", "Esquina izquierda", "Esquina derecha", "Piso", "Techo", "Repisa izquierda", "Repisa derecha",
};

const char *tr(int id) {
    const char *s = (lang ? es : en)[id];
    return s ? s : en[id] ? en[id] : "";
}

