#ifndef GAME_STATE_H
#define GAME_STATE_H

typedef enum {
    WELCOME,
    READY,
    PLAYING,
    PAUSE,
    GGWP,
    SCOREBOARD
} Game_State;

extern volatile Game_State current_state;

#endif