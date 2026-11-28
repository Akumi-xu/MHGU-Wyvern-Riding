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
    [1] = {true, 0, 4, 8, VIEW_LARGE},  // Rathian
    [2] = {true, 0, 4, 2, VIEW_LARGE},  // Rathalos
    [3] = {true, 7, 0, 3, VIEW_MEDIUM},  // Khezu
    [4] = {true, 2, 3, 1, VIEW_MEDIUM},  // Basarios
    [5] = {true, 2, 3, 1, VIEW_LARGE},  // Gravios
    [7] = {true, 23, 2, 5, VIEW_LARGE},  // Diablos
    [8] = {true, 25, 2, 10, VIEW_MEDIUM},  // Yian Kut-Ku
    [9] = {true, 28, 14, 0, VIEW_MEDIUM},  // Gypceros
    [10] = {true, 0, 3, 6, VIEW_LARGE},  // Plesioth
    [11] = {true, 1, 1, 9, VIEW_SMALL},  // Kirin
    [14] = {true, 1, 0, 2, VIEW_SMALL},  // Velocidrome
    [15] = {true, 1, 0, 2, VIEW_SMALL},  // Gendrome
    [16] = {true, 1, 0, 2, VIEW_SMALL},  // Iodrome
    [17] = {true, 8, 12, 9, VIEW_MEDIUM},  // Cephadrome
    [18] = {true, 2, 1, 8, VIEW_MEDIUM},  // Yian Garuga
    [19] = {true, 2, 8, 15, VIEW_MEDIUM},  // Daimyo Hermitaur
    [20] = {true, 2, 8, 15, VIEW_MEDIUM},  // Shogun Ceanataur
    [21] = {true, 2, 5, 9, VIEW_MEDIUM},  // Congalala
    [22] = {true, 2, 0, 2, VIEW_MEDIUM},  // Blangonga
    [23] = {true, 22, 2, 9, VIEW_MEDIUM},  // Rajang
    [24] = {true, 26, 2, 0, VIEW_LARGE},  // Kushala Daora
    [25] = {true, 3, 1, 4, VIEW_LARGE},  // Chameleos
    [27] = {true, 29, 0, 8, VIEW_LARGE},  // Teostra
    [30] = {true, 2, 2, 0, VIEW_SMALL},  // Bulldrome
    [32] = {true, 6, 3, 15, VIEW_LARGE},  // Tigrex
    [34] = {true, 1, 0, 2, VIEW_SMALL},  // Giadrome
    [36] = {true, 0, 0, 1, VIEW_LARGE},  // Lavasioth
    [37] = {true, 1, 1, 3, VIEW_MEDIUM},  // Nargacuga
    [42] = {true, 2, 2, 0, VIEW_LARGE},  // Barioth
    [43] = {true, 22, 2, 3, VIEW_LARGE},  // Deviljho
    [44] = {true, 0, 1, 9, VIEW_LARGE},  // Barroth
    [45] = {true, 0, 0, 4, VIEW_LARGE},  // Uragaan
    [46] = {true, 0, 12, 14, VIEW_LARGE},  // Lagiacrus
    [47] = {true, 0, 10, 7, VIEW_MEDIUM},  // Royal Ludroth
    [49] = {true, 13, 0, 5, VIEW_LARGE},  // Agnaktor
    [55] = {true, 0, 3, 0, VIEW_LARGE},  // Duramboros
    [56] = {true, 2, 7, 6, VIEW_LARGE},  // Nibelsnarf
    [57] = {true, 19, 4, 0, VIEW_MEDIUM},  // Zinogre
    [60] = {true, 1, 8, 11, VIEW_SMALL},  // Arzuros
    [61] = {true, 1, 10, 2, VIEW_SMALL},  // Lagombi
    [62] = {true, 1, 11, 17, VIEW_SMALL},  // Volvidon
    [63] = {true, 0, 1, 8, VIEW_LARGE},  // Brachydios
    [65] = {true, 0, 1, 7, VIEW_MEDIUM},  // Kecha Wacha
    [66] = {true, 0, 6, 7, VIEW_MEDIUM},  // Tetsucabra
    [67] = {true, 0, 6, 7, VIEW_LARGE},  // Zamtrios
    [68] = {true, 2, 3, 12, VIEW_LARGE},  // Najarala
    [69] = {true, 28, 1, 4, VIEW_LARGE},  // Seltas Queen
    [70] = {true, 20, 1, 15, VIEW_MEDIUM},  // Nerscylla
    [71] = {true, 0, 7, 8, VIEW_LARGE},  // Gore Magala
    [72] = {true, 0, 7, 8, VIEW_LARGE},  // Shagaru Magala
    [76] = {true, 8, 2, 6, VIEW_SMALL},  // Seltas
    [77] = {true, 11, 0, 4, VIEW_LARGE},  // Seregios
    [79] = {true, 0, 1, 7, VIEW_MEDIUM},  // Malfestio
    [80] = {true, 6, 0, 6, VIEW_LARGE},  // Glavenus
    [81] = {true, 3, 17, 45, VIEW_LARGE},  // Astalos
    [82] = {true, 15, 8, 14, VIEW_LARGE},  // Mizutsune
    [83] = {true, 7, 2, 5, VIEW_HUGE},  // Gammoth
    [85] = {true, 0, 6, 10, VIEW_SMALL},  // Great Maccao
    [86] = {true, 0, 2, 8, VIEW_LARGE},  // Valstrax
    [88] = {true, 1, 3, 4, VIEW_MEDIUM},  // Ahtal-Ka
};

/* Grounded run loops for ordinary stick movement. */
static const uint8_t ride_run_motion[] = {
    [1] = 7, [2] = 7,  // Shared run clip, played through group 2:0 without charge hitboxes.
    [3] = 6, [4] = 7, [5] = 7, [7] = 7,
    [8] = 102, [9] = 5, [10] = 7, [11] = 10, [14] = 8, [15] = 8, [16] = 8,
    [17] = 5, [18] = 7, [19] = 5, [20] = 5, [21] = 14, [22] = 18, [23] = 8,
    [24] = 6, [25] = 6, [27] = 6, [30] = 5, [32] = 9, [34] = 8, [36] = 7, [37] = 9,
    [42] = 6, [43] = 6, [44] = 6, [45] = 6, [46] = 5, [47] = 5, [49] = 5,
    [55] = 6, [56] = 2, [57] = 5, [60] = 7, [61] = 7, [62] = 7, [63] = 10,
    [65] = 12, [66] = 7, [67] = 7, [68] = 44, [69] = 7, [70] = 7, [71] = 8,
    [72] = 8, [76] = 7, [77] = 5, [79] = 7, [80] = 21, [81] = 7, [82] = 10,
    [83] = 7, [85] = 3, [86] = 8, [88] = 6,
};

/* Begin on the ground stride when the same clip contains a lead-in to the run. */
static const uint8_t ride_run_start[sizeof(ride_run_motion)] = {
    [4] = 158, [5] = 158, [37] = 33,
};

typedef struct {
    uint8_t group, action;
    uint16_t motion, drive_start, drive_end;
} RideCharge;

/* Native attack entry and the forward part of its LMT root-motion track.
 * Dromes and Nargacuga use a ground dash: their previous entries were jumps.
 */
#define DRIVE(index, clip, first, last) {7, index, clip, first, last}
static const RideCharge ride_charge[] = {
    [1] = DRIVE(6, 7, 3, 90), [2] = DRIVE(6, 7, 3, 90),
    [3] = DRIVE(15, 586, 4, 82), [4] = DRIVE(26, 7, 126, 228), [5] = DRIVE(26, 7, 126, 228),
    [7] = DRIVE(16, 536, 6, 155), [8] = DRIVE(2, 534, 5, 144), [9] = DRIVE(51, 518, 4, 90),
    [10] = DRIVE(10, 516, 4, 88), [11] = DRIVE(0, 514, 20, 56),
    [17] = DRIVE(12, 1035, 21, 220), [18] = DRIVE(4, 514, 4, 92),
    [19] = DRIVE(39, 545, 16, 79), [20] = DRIVE(61, 540, 3, 42),
    [21] = DRIVE(9, 14, 2, 80), [22] = DRIVE(10, 18, 3, 64), [23] = DRIVE(1, 8, 3, 66),
    [24] = DRIVE(48, 532, 4, 52), [25] = DRIVE(14, 546, 16, 102), [27] = DRIVE(8, 1025, 4, 24),
    [30] = DRIVE(2, 514, 14, 44), [32] = DRIVE(72, 9, 11, 112),
    [36] = DRIVE(19, 21, 49, 220),
    [42] = DRIVE(39, 7, 3, 82), [43] = DRIVE(2, 513, 6, 68), [44] = DRIVE(13, 516, 4, 82),
    [45] = DRIVE(6, 520, 2, 172), [46] = DRIVE(63, 518, 24, 100), [47] = DRIVE(10, 522, 44, 181),
    [49] = DRIVE(36, 537, 4, 84),
    [55] = DRIVE(36, 529, 4, 122), [56] = DRIVE(17, 523, 5, 174), [57] = DRIVE(35, 537, 54, 148),
    [60] = DRIVE(33, 520, 4, 72), [61] = DRIVE(153, 541, 10, 50),
    [62] = DRIVE(100, 536, 3, 30),
    [63] = DRIVE(0, 534, 104, 210), [65] = DRIVE(30, 635, 34, 87), [66] = DRIVE(50, 1028, 98, 132),
    [67] = DRIVE(5, 1034, 111, 324), [68] = DRIVE(18, 560, 43, 166), [69] = DRIVE(1, 1058, 4, 92),
    [70] = DRIVE(57, 524, 5, 54), [71] = DRIVE(46, 537, 6, 100), [72] = DRIVE(46, 537, 6, 100),
    [76] = DRIVE(9, 540, 4, 53), [77] = DRIVE(42, 536, 4, 143), [79] = DRIVE(59, 7, 3, 140),
    [80] = DRIVE(1, 513, 4, 50), [81] = DRIVE(6, 7, 4, 90), [82] = DRIVE(16, 536, 8, 54),
    [83] = DRIVE(20, 533, 4, 118), [85] = DRIVE(86, 547, 4, 90),
    [86] = DRIVE(49, 578, 2, 48),
    [88] = DRIVE(18, 534, 4, 36),
};
#undef DRIVE

typedef struct {
    uint16_t motion, end_frame;
} RideWindup;

/* Exclusive end frames from the native attack route and LMT root tracks.
 * A clip with immediate forward motion has no adjustable start window.
 * Separate clips may begin the launch before the collision window in ride_charge.
 */
static const RideWindup ride_windup[sizeof(ride_charge) / sizeof(ride_charge[0])][2] = {
    [4] = {{7, 126}}, [5] = {{7, 126}},
    [10] = {{515, 16}}, [11] = {{514, 20}},
    [17] = {{1036, 40}, {1035, 10}},
    [19] = {{545, 15}}, [21] = {{10, 54}},
    [25] = {{546, 16}}, [27] = {{1027, 14}}, [30] = {{514, 14}},
    [32] = {{9, 7}}, [36] = {{21, 49}},
    [43] = {{513, 6}}, [45] = {{518, 98}},
    [46] = {{518, 24}}, [47] = {{522, 43}},
    [55] = {{531, 74}}, [56] = {{525, 290}},
    [57] = {{537, 54}}, [60] = {{527, 51}, {517, 20}},
    [61] = {{33, 10}, {541, 10}}, [62] = {{535, 63}},
    [63] = {{534, 104}}, [65] = {{635, 34}},
    [66] = {{1028, 98}}, [67] = {{1034, 23}}, [68] = {{560, 43}},
    [70] = {{523, 11}}, [71] = {{537, 6}}, [72] = {{537, 6}},
    [76] = {{549, 10}}, [79] = {{7, 2}},
    [82] = {{534, 32}, {535, 16}}, [83] = {{532, 20}},
    [85] = {{543, 16}}, [86] = {{578, 2}},
    [88] = {{533, 6}},
};

// Hyper Plesioth's motion 515 starts advancing immediately. Hyper Kirin
// starts the same attack with its own motion 516.
static const RideWindup hyper_plesioth_windup[2];
static const RideWindup hyper_kirin_windup[2] = {{516, 26}};
