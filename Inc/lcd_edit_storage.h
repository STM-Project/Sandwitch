#pragma once
typedef union {
    struct s_NazwyWyjsc names;
    struct s_termostat term;
    struct s_timer timer;
} OutputSettings;

// Only one touch editor can be active. The live sensor draft remains
// separate: output name and thermostat fields also use it as scratch.
static union {
    FavPage pages[FAV_PAGES];
    struct s_Czujki_info sensorBackup;
    struct { OutputSettings saved, pending; } output;
} lcdEdit;
