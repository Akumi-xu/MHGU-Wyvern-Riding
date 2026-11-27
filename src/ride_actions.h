/* Only native large monster IDs with independent hunt actors.
 * Columns are stock group 2 locomotion, stock group 7 attacks for X/Y, and camera framing.
 * Rare, Deviant and special variants use their base class unless overridden.
 */
enum { VIEW_SMALL, VIEW_MEDIUM, VIEW_LARGE, VIEW_HUGE };

typedef struct {
    bool enabled;
    uint8_t move;
    uint8_t primary;
    uint8_t secondary;
    uint8_t view_size;
} RideActions;

static const RideActions ride_actions[] = {
    [1] = {true, 9, 4, 8, VIEW_LARGE},  // Rathian
    [2] = {true, 9, 4, 2, VIEW_LARGE},  // Rathalos
    [3] = {true, 1, 0, 3, VIEW_MEDIUM},  // Khezu
    [4] = {true, 0, 3, 1, VIEW_MEDIUM},  // Basarios
    [5] = {true, 0, 3, 1, VIEW_LARGE},  // Gravios
    [7] = {true, 0, 2, 5, VIEW_LARGE},  // Diablos
    [8] = {true, 0, 2, 10, VIEW_MEDIUM},  // Yian Kut-Ku
    [9] = {true, 0, 14, 0, VIEW_MEDIUM},  // Gypceros
    [10] = {true, 2, 3, 6, VIEW_LARGE},  // Plesioth
    [11] = {true, 1, 1, 9, VIEW_SMALL},  // Kirin
    [14] = {true, 1, 0, 2, VIEW_SMALL},  // Velocidrome
    [15] = {true, 1, 0, 2, VIEW_SMALL},  // Gendrome
    [16] = {true, 1, 0, 2, VIEW_SMALL},  // Iodrome
    [17] = {true, 8, 12, 9, VIEW_MEDIUM},  // Cephadrome
    [18] = {true, 0, 1, 8, VIEW_MEDIUM},  // Yian Garuga
    [19] = {true, 1, 8, 15, VIEW_MEDIUM},  // Daimyo Hermitaur
    [20] = {true, 1, 8, 15, VIEW_MEDIUM},  // Shogun Ceanataur
    [21] = {true, 51, 5, 9, VIEW_MEDIUM},  // Congalala
    [22] = {true, 2, 0, 2, VIEW_MEDIUM},  // Blangonga
    [23] = {true, 1, 2, 9, VIEW_MEDIUM},  // Rajang
    [24] = {true, 1, 2, 0, VIEW_LARGE},  // Kushala Daora
    [25] = {true, 0, 1, 4, VIEW_LARGE},  // Chameleos
    [27] = {true, 1, 0, 8, VIEW_LARGE},  // Teostra
    [30] = {true, 2, 2, 0, VIEW_SMALL},  // Bulldrome
    [32] = {true, 25, 3, 15, VIEW_LARGE},  // Tigrex
    [34] = {true, 1, 0, 2, VIEW_SMALL},  // Giadrome
    [36] = {true, 22, 0, 1, VIEW_LARGE},  // Lavasioth
    [37] = {true, 1, 1, 3, VIEW_MEDIUM},  // Nargacuga
    [42] = {true, 1, 2, 0, VIEW_LARGE},  // Barioth
    [43] = {true, 0, 2, 3, VIEW_LARGE},  // Deviljho
    [44] = {true, 7, 1, 9, VIEW_LARGE},  // Barroth
    [45] = {true, 0, 0, 4, VIEW_LARGE},  // Uragaan
    [46] = {true, 21, 12, 14, VIEW_LARGE},  // Lagiacrus
    [47] = {true, 3, 10, 7, VIEW_MEDIUM},  // Royal Ludroth
    [49] = {true, 15, 0, 5, VIEW_LARGE},  // Agnaktor
    [55] = {true, 13, 3, 0, VIEW_LARGE},  // Duramboros
    [56] = {true, 9, 7, 6, VIEW_LARGE},  // Nibelsnarf
    [57] = {true, 0, 4, 0, VIEW_MEDIUM},  // Zinogre
    [60] = {true, 1, 8, 11, VIEW_SMALL},  // Arzuros
    [61] = {true, 1, 10, 2, VIEW_SMALL},  // Lagombi
    [62] = {true, 1, 11, 17, VIEW_SMALL},  // Volvidon
    [63] = {true, 13, 1, 8, VIEW_LARGE},  // Brachydios
    [65] = {true, 2, 1, 7, VIEW_MEDIUM},  // Kecha Wacha
    [66] = {true, 10, 6, 7, VIEW_MEDIUM},  // Tetsucabra
    [67] = {true, 0, 6, 7, VIEW_LARGE},  // Zamtrios
    [68] = {true, 2, 3, 12, VIEW_LARGE},  // Najarala
    [69] = {true, 28, 1, 4, VIEW_LARGE},  // Seltas Queen
    [70] = {true, 1, 1, 15, VIEW_MEDIUM},  // Nerscylla
    [71] = {true, 1, 7, 8, VIEW_LARGE},  // Gore Magala
    [72] = {true, 0, 7, 8, VIEW_LARGE},  // Shagaru Magala
    [76] = {true, 0, 2, 6, VIEW_SMALL},  // Seltas
    [77] = {true, 9, 0, 4, VIEW_LARGE},  // Seregios
    [79] = {true, 0, 1, 7, VIEW_MEDIUM},  // Malfestio
    [80] = {true, 9, 0, 6, VIEW_LARGE},  // Glavenus
    [81] = {true, 2, 17, 45, VIEW_LARGE},  // Astalos
    [82] = {true, 46, 8, 14, VIEW_LARGE},  // Mizutsune
    [83] = {true, 1, 2, 5, VIEW_HUGE},  // Gammoth
    [85] = {true, 0, 6, 10, VIEW_SMALL},  // Great Maccao
    [86] = {true, 0, 2, 8, VIEW_LARGE},  // Valstrax
    [88] = {true, 0, 3, 4, VIEW_MEDIUM},  // Ahtal-Ka
};
