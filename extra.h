#ifndef EXTRA_H_
#define EXTRA_H_

#include <stdint.h>
#include <stdbool.h>


/******************** Struct Definitions ********************/
typedef enum {
    in,
    out,
    slant,slant2,

    post,
    corner,
    go,
    comeback,
    curl
} route_t;

typedef struct {
    uint8_t x, y;
    uint8_t old_x, old_y;
    uint8_t w, h;
    bool in_end_zone;
    bool with_ball;
    bool run;
    uint8_t speed;
} QB_t;

typedef struct {
    uint8_t x, y;
    uint8_t old_x, old_y;
    uint8_t w, h, speed;
    bool waiting;
    bool scored;
    bool with_ball;
    route_t route;
} WR_t;

typedef struct {
    uint8_t x, y;
    uint8_t old_x, old_y;
    uint8_t w, h, speed;
    bool covering;
    bool with_ball;
} DB_t;

typedef struct {
    int8_t startYard;
    uint8_t left;
    uint8_t top;
    uint8_t width;
    uint8_t height;
    float px_per_yard;
    uint8_t los;
    uint8_t move_left;
    int8_t firstDownMarkerYard; // yard-line the offense must reach for a first down
} Field_t;

typedef struct {
    uint8_t x, y;
    uint8_t old_x, old_y;
    uint8_t w, h;
    bool QB;
    bool WR;
    bool inc;
    bool goto1;
    bool goto2;
    int total_dist;
    uint16_t traveled;
    uint8_t rising;
} Ball_t;

typedef struct {
    bool home_screen;
    bool play_start;
    uint8_t MIA_score;
    uint8_t BUF_score;
    uint8_t down;
    uint8_t drive;
} Game_t;

typedef enum {
    BOOTUP,
    HOMESCREEN, HOMESCREEN2,
    START_SCREEN, START_SCREEN2,
    READY_RECEIVE,
    KICKOFF_REC_CUTSCENE,
    PRESNAP,
    QB_WBALL,
    WR1_WBALL,
    WR2_WBALL,
    TACKLE_INC_WAIT,
    TACKLE,
    OOB,
    TACKLE_OOB,
    REDRAW,
    PUNT,
    PUNT_CUTSCENES,
    RECEIVE_PUNT_CUTSCENESE,
    TOUCHDOWN,
    IDLE_TD,
    USER_KICK_CS,
    OPP_CATCH_K,
    DEFENSE_CUTSCENES,
    PLAY_SELECT,
    PLAY_SELECT_DRAW, INCOMPLETE, FOURTH_DOWN, FAIL_4, GAME_END, GAME_END2, RESTART
} GameState_t;
typedef struct {
    int x, y, w, h;
} PlayerBox_t;

/******************** Extern Global Instances ********************/

extern QB_t qb;
extern WR_t wr1;
extern WR_t wr2;
extern DB_t db1;
extern DB_t db2;
extern Field_t Field;
extern Ball_t Ball;
extern Game_t game;

/******************** Drawing API ********************/
void Draw_Grass(void);
void Draw_Endzone(void);
void Draw_YardLines(void);
void Draw_YardDigits(void);
void UserTeamKicking(void) ;
void win_screen(void);
void Opp_Print_Receiving_Yard(void);
int getRandom1to100(void);
void Opp_Score_Or_Not(void);
void Start_Screen(void);
void Redraw_Field(void);
void Black_Top(void);
void Draw_Plays2(void);
void Field_Goal(void);
void Print_Receiving_Yard(void);
void Press_Receive(void);
void Print_Down_Yards(void);
void Opp_Print_Receiving_Yard2(void);
void Touchdown_Banner(void);
void Incomplete_Banner(void);
void Tackle_Banner(void);
bool WR_In_Endzone(WR_t *wr);
void Home_Screen(void);
void Draw_Football(uint16_t x, uint16_t y);
void Reset_All_Positions(void);
void Update_LineOfScrimmage_FromWR(WR_t* wr);
int Current_LOS_Yard(void);
void Set_FirstDown_Marker(void);
void Advance_Down_And_Check_FirstDown(void);
int FirstDown_PixelX(void);
int getRandom25to47(void);
void Fourth_Down();

void Draw_Plays(void);
void Draw_HashMarks(void);

//routes
void run_in(WR_t *wr, uint8_t start_x);
void run_out(WR_t *wr, uint8_t start_x);
void run_comeback(WR_t *wr, uint8_t start_x);
void run_curl(WR_t *wr, uint8_t start_x);
void run_slant(WR_t *wr);
void run_post(WR_t *wr);
void run_corner(WR_t *wr);
void run_go(WR_t *wr);
void db_follow(WR_t *wr, DB_t *db, int state);

void draw_player(int x, int y, int run);
static bool player_near_line(int x_line, int px, int py, int pw, int ph);
static void draw_vertical_line_clipped(int x, int y_top, int y_bottom);
bool db_near_wr(DB_t *db, WR_t *wr, int margin);

// Patches only the yard lines / hash marks / yard-number digits that fall
// inside a just-erased sprite rectangle, instead of redrawing the whole
// field every tick. See Redraw_Lines_In_Rect in extra.c.
void Redraw_Lines_In_Rect(int x, int y, int w, int h);
#endif // EXTRA_H_
