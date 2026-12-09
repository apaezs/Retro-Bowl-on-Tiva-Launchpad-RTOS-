#include "./bitmaps/ai_baby.h"
#include "./bitmaps/title.h"
#include "./bitmaps/plays.h"
#include "./bitmaps/vs.h"
#include "./bitmaps/players.h"
#include "./bitmaps/hurdle.h"
#include "extra.h"
#include "./MultimodDrivers/GFX_Library.h"
#include "./MultimodDrivers/multimod_ST7789.h"
#include <stdio.h>
#include <time.h>

/******************** Field-art layout constants ********************/
// Single source of truth for hash-mark and yard-digit placement, shared by
// Draw_HashMarks()/Draw_YardDigits() (the once-per-down full field draw) and
// Redraw_Lines_In_Rect() (the per-tick dirty-rect patch), so the two can't
// drift out of sync with each other again.
//
// The field's drawn border runs from y=1 to y=Field.top+Field.height+5
// (currently 230), so its true visual center is y=115, not Field.top+height/2.
// Hash marks sit HASH_OFFSET_Y above/below that center, each dash
// HASH_HEIGHT px tall -- symmetric by construction instead of by four
// independently-tuned magic numbers.
#define FIELD_CENTER_Y      115
#define HASH_OFFSET_Y       33
#define HASH_HEIGHT         6
#define HASH_TOP_Y1         (FIELD_CENTER_Y - HASH_OFFSET_Y - HASH_HEIGHT/2)
#define HASH_TOP_Y2         (FIELD_CENTER_Y - HASH_OFFSET_Y + HASH_HEIGHT/2)
#define HASH_BOT_Y1         (FIELD_CENTER_Y + HASH_OFFSET_Y - HASH_HEIGHT/2)
#define HASH_BOT_Y2         (FIELD_CENTER_Y + HASH_OFFSET_Y + HASH_HEIGHT/2)

// Yard-digit horizontal placement, centered on the yard line at x.
//
// draw_string() advances the cursor by 6*size per character, but each
// glyph's actual ink is only 5*size wide -- the 6th column is a trailing
// blank spacer before the next character. For the left digit that spacer
// sits on the side facing the line, so positioning its cell by the full
// 6*size width leaves its visible ink farther from the line than the right
// digit's (which has no leading spacer). Using 5*size -- the real ink
// width -- for the left digit's offset puts both digits' visible edges the
// same DIGIT_GAP/2 from the line -- for every digit except '1'.
//
// The font table's '1' glyph ({0x00,0x42,0x7F,0x40,0x00}) is only 3 columns
// of actual ink, centered in its 5-column cell with a 1*size blank column
// on each side (every other digit 0,2-9 fills all 5 columns). Every yard
// label in this game ends in 0 (10/20/.../50), so the ones-digit is always
// a full-width glyph, but the tens-digit is '1' for "10" -- that's the one
// case this game ever actually hits. Digit_Left_Ink_Pad() reports the
// blank padding so the tens digit's anchor compensates for it instead of
// assuming every glyph fills its full nominal width.
#define DIGIT_GAP            4
static int Digit_Left_Ink_Pad(char d) { return (d == '1') ? 1 : 0; }
#define DIGIT_LEFT_X(x, sz, tensChar) \
    ((int)(x) - (5 - Digit_Left_Ink_Pad(tensChar)) * (sz) - DIGIT_GAP/2)
#define DIGIT_RIGHT_X(x, sz) ((int)(x) + DIGIT_GAP/2)

/******************** Global Instances ********************/



QB_t qb = {
    .x = 205, .y = 105,.speed=2,
    .old_x = 205, .old_y = 105,
    .w = 10, .h = 17,
    .in_end_zone = false,
    .with_ball = true
};

WR_t wr1 = {
    .x = 180, .y = 160,
    .old_x = 180, .old_y = 160,
    .w = 10, .h = 17,
    .speed =3,
    .waiting = true,
    .scored = false,
    .with_ball = false,
    .route = slant
};

WR_t wr2 = {
    .x = 180, .y = 50,
    .old_x = 180, .old_y = 50,
    .w = 10, .h = 17,
    .waiting = true,    .speed =3,

    .scored = false,
    .with_ball = false,
    .route = go
};

DB_t db1 = {
    .x = 130, .y = 150,
    .old_x = 135, .old_y = 150,    .speed =1,

    .w = 10, .h = 17,
    .with_ball = false
};

DB_t db2 = {
    .x = 130, .y = 60,    .speed =3,

    .old_x = 135, .old_y = 60,
    .w = 10, .h = 17,
    .with_ball = false
};

Field_t Field = {
    .startYard = -10,
    .left = 15,
    .top = 15,
    .width = 210,
    .height = 210,
    .px_per_yard = 210.0f / 40.0f,
    .los = 0
};

Ball_t Ball = {
    .x = 180, .y = 50,
    .old_x = 180, .old_y = 50,
    .w = 6, .h = 3,
    .QB = true,
    .WR = false,
    .inc = false,
    .goto1 = false,
    .goto2 = false
};

Game_t game = {
    .home_screen = false,
    .play_start = false,
    .MIA_score = 0,
    .BUF_score = 0

};


/******************** Drawing Functions ********************/

void Draw_Grass(void)
{
    uint16_t GREEN = display_color565(0, 120, 0);
    uint16_t WHITE = display_color565(255, 255, 255);

    display_fillRect(0, 0, 240, 240, GREEN);
    char drive_buf[32];
    if (game.drive >= 3){
        ST7789_DrawStringStatic("FINAL DRIVE", WHITE, 83, 238);
    }
    else{
        sprintf(drive_buf, "DRIVE %d", (int)game.drive);
        ST7789_DrawStringStatic(drive_buf, WHITE, 100, 238);
    }

}

void Draw_Endzone(void)
{
    uint16_t RED = display_color565(200, 0, 0);

    if (Field.startYard <= 0)
    {
        float endzoneWidth = Field.px_per_yard * 10.0f;
        float x0 = Field.left + (0 - Field.startYard) * Field.px_per_yard;

        display_fillRect((int)(x0 - endzoneWidth+1), 2,
                         (int)endzoneWidth-1, 228, RED);
    }
}

void Draw_YardLines(void)
{
    uint16_t WHITE = display_color565(255,255,255);

    display_drawLine(0, 230, 240, 230, WHITE);
    display_drawLine(0,   1, 240,   1, WHITE);

    for (int yard = Field.startYard; yard <= Field.startYard + 40; yard++)
    {
        float fx = Field.left + (yard - Field.startYard) * Field.px_per_yard;
        int x = (int)fx;

        // every 5 yards
        if (yard % 5 == 0 && yard != -5)
        {
            if (x == Field.los)
                continue;
            draw_vertical_line_clipped(
                x,
                1,
                Field.top + Field.height+5
            );
        }
    }
}
void Draw_HashMarks(void)
{
    uint16_t WHITE = display_color565(255,255,255);
    const int hash_top_y1 = HASH_TOP_Y1;
    const int hash_top_y2 = HASH_TOP_Y2;
    const int hash_bot_y1 = HASH_BOT_Y1;
    const int hash_bot_y2 = HASH_BOT_Y2;

    // player bounding boxes
    PlayerBox_t players[5];
    players[0].x = qb.x;  players[0].y = qb.y;  players[0].w = qb.w;  players[0].h = qb.h;
    players[1].x = wr1.x; players[1].y = wr1.y; players[1].w = wr1.w; players[1].h = wr1.h;
    players[2].x = wr2.x; players[2].y = wr2.y; players[2].w = wr2.w; players[2].h = wr2.h;
    players[3].x = db1.x; players[3].y = db1.y; players[3].w = db1.w; players[3].h = db1.h;
    players[4].x = db2.x; players[4].y = db2.y; players[4].w = db2.w; players[4].h = db2.h;

    const int margin = 0;

    for (int yard = Field.startYard; yard <= Field.startYard + 40; yard++)
    {
        float fx = Field.left + (yard - Field.startYard) * Field.px_per_yard;
        int x = (int)fx;
        // skip the hash mark if this x equals line of scrimmage
        if (x == Field.los)
            continue;


        // endzone exclusions
        float ez_width_px = Field.px_per_yard * 10.0f;
        int left_ez_start = -1, left_ez_end = -1;
        if (Field.startYard <= 0)
        {
            float x0 = Field.left + (0 - Field.startYard) * Field.px_per_yard;
            left_ez_start = (int)(x0 - ez_width_px);
            left_ez_end   = (int)x0;
        }
        int right_ez_start = -1, right_ez_end = -1;
        if (Field.startYard >= 90)
        {
            float x0 = Field.left + (100 - Field.startYard) * Field.px_per_yard;
            right_ez_start = (int)x0;
            right_ez_end   = (int)(x0 + ez_width_px);
        }
        if (left_ez_start != -1 && x >= left_ez_start && x <= left_ez_end)
            continue;
        if (right_ez_start != -1 && x >= right_ez_start && x <= right_ez_end)
            continue;


        // player's middle third
        int skip_hash = 0;
        for (int i = 0; i < 5; i++)
        {
            int pw = players[i].w;
            int ph = players[i].h;

            // horizontally
            int third_w = pw / 3;
            int mid_x_start = players[i].x + third_w;
            int mid_x_end = players[i].x + pw - third_w;

            // vertically
            int third_h = ph / 3;
            int mid_y_start = players[i].y + third_h;
            int mid_y_end = players[i].y + ph - third_h;

            if (x >= mid_x_start - margin && x <= mid_x_end + margin)
            {
                int top_overlaps = (hash_top_y2 >= mid_y_start - margin && hash_top_y1 <= mid_y_end + margin);
                int bot_overlaps = (hash_bot_y2 >= mid_y_start - margin && hash_bot_y1 <= mid_y_end + margin);

                if (top_overlaps || bot_overlaps)
                {
                    skip_hash = 1;
                    break;
                }
            }
        }

        if (!skip_hash)
        {
            display_drawLine(x, hash_top_y1, x, hash_top_y2, WHITE);
            display_drawLine(x, hash_bot_y1, x, hash_bot_y2, WHITE);
        }
    }
}

void Draw_YardDigits(void)
{
    uint16_t WHITE = display_color565(255, 255, 255);

    int textSize = 2;
    display_setTextSize(textSize);
    display_setTextColor(WHITE);

    for (int yard = Field.startYard; yard <= Field.startYard + 40; yard++)
    {
        if (yard % 10 != 0 || yard < 0 || yard > 100)
            continue;

        int label = -1;
        switch (yard)
        {
            case 10: label = 10; break;
            case 20: label = 20; break;
            case 30: label = 30; break;
            case 40: label = 40; break;
            case 50: label = 50; break;
            case 60: label = 40; break;
            case 70: label = 30; break;
            case 80: label = 20; break;
            case 90: label = 10; break;
        }

        if (label < 0) continue;

        float x = Field.left + (yard - Field.startYard) * Field.px_per_yard;

        char tbuf[2], obuf[2];
        sprintf(tbuf, "%d", label / 10);
        sprintf(obuf, "%d", label % 10);

        int leftDigitX  = DIGIT_LEFT_X(x, textSize, tbuf[0]);
        int rightDigitX = DIGIT_RIGHT_X(x, textSize);

        int topY    = Field.top + 5+15;
        int bottomY = Field.top + Field.height - (8 * textSize + 5);

        draw_string(leftDigitX,  topY,    tbuf, WHITE, WHITE, textSize);
        draw_string(rightDigitX, topY,    obuf, WHITE, WHITE, textSize);

        draw_string(leftDigitX,  bottomY, tbuf, WHITE, WHITE, textSize);
        draw_string(rightDigitX, bottomY, obuf, WHITE, WHITE, textSize);
    }
}

void Redraw_Field(void){
    Draw_Grass();
    Draw_HashMarks();
    Draw_YardLines();
    Draw_YardDigits();
    Draw_Endzone();

}

// Patches only the yard lines, hash marks, and yard-number digits that fall
// inside the rectangle [x, y, w, h] that a sprite was just erased out of.
//
// Why this exists: Draw_Screen() used to call Draw_YardLines()/Draw_HashMarks()
// across the WHOLE field every single tick (alternating) just to patch the
// handful of pixels a moving player's green eraser rect punched out of the
// field art. That meant ~40 long SPI line-draws per tick to fix ~5 small
// 10x17 holes. This does the same repair for a fraction of the SPI traffic,
// and also restores yard-number digits, which previously were never
// refreshed after the initial Redraw_Field() and so vanished permanently
// once a player walked over one during a down.
void Redraw_Lines_In_Rect(int x, int y, int w, int h)
{
    uint16_t WHITE = display_color565(255, 255, 255);
    uint16_t LOS_COLOR = 0x497F;

    int rect_left = x, rect_right = x + w;
    int rect_top = y, rect_bottom = y + h;

    // --- vertical yard lines (player-clipped, same as Draw_YardLines) ---
    int line_top = 1;
    int line_bottom = Field.top + Field.height + 5;

    for (int yard = Field.startYard; yard <= Field.startYard + 40; yard++)
    {
        float fx = Field.left + (yard - Field.startYard) * Field.px_per_yard;
        int lx = (int)fx;
        if (lx < rect_left || lx > rect_right) continue;
        if (yard % 5 == 0 && yard != -5 && lx != (int)Field.los)
            draw_vertical_line_clipped(lx, line_top, line_bottom);
    }

    // --- line of scrimmage ---
    if ((int)Field.los >= rect_left && (int)Field.los <= rect_right)
        display_drawLine((int)Field.los, 1, (int)Field.los, 230, LOS_COLOR);

    // --- first-down marker ---
    {
        int fdX = FirstDown_PixelX();
        if (fdX >= rect_left && fdX <= rect_right && fdX >= Field.left && fdX <= Field.left + Field.width)
            display_drawLine(fdX, 1, fdX, 230, 0xFFE0);
    }

    // --- hash marks (same exclusions as Draw_HashMarks) ---
    const int hash_top_y1 = HASH_TOP_Y1, hash_top_y2 = HASH_TOP_Y2;
    const int hash_bot_y1 = HASH_BOT_Y1, hash_bot_y2 = HASH_BOT_Y2;
    float ez_width_px = Field.px_per_yard * 10.0f;

    for (int yard = Field.startYard; yard <= Field.startYard + 40; yard++)
    {
        float fx = Field.left + (yard - Field.startYard) * Field.px_per_yard;
        int hx = (int)fx;
        if (hx < rect_left || hx > rect_right) continue;
        if (hx == (int)Field.los) continue;

        if (Field.startYard <= 0) {
            float x0 = Field.left + (0 - Field.startYard) * Field.px_per_yard;
            int lez_s = (int)(x0 - ez_width_px), lez_e = (int)x0;
            if (hx >= lez_s && hx <= lez_e) continue;
        }
        if (Field.startYard >= 90) {
            float x0 = Field.left + (100 - Field.startYard) * Field.px_per_yard;
            int rez_s = (int)x0, rez_e = (int)(x0 + ez_width_px);
            if (hx >= rez_s && hx <= rez_e) continue;
        }

        if (hash_top_y2 >= rect_top && hash_top_y1 <= rect_bottom)
            display_drawLine(hx, hash_top_y1, hx, hash_top_y2, WHITE);
        if (hash_bot_y2 >= rect_top && hash_bot_y1 <= rect_bottom)
            display_drawLine(hx, hash_bot_y1, hx, hash_bot_y2, WHITE);
    }

    // --- yard-number digits ---
    int textSize = 2;
    for (int yard = Field.startYard; yard <= Field.startYard + 40; yard++)
    {
        if (yard % 10 != 0 || yard < 0 || yard > 100) continue;

        int label = -1;
        switch (yard)
        {
            case 10: label = 10; break;
            case 20: label = 20; break;
            case 30: label = 30; break;
            case 40: label = 40; break;
            case 50: label = 50; break;
            case 60: label = 40; break;
            case 70: label = 30; break;
            case 80: label = 20; break;
            case 90: label = 10; break;
        }
        if (label < 0) continue;

        float dx = Field.left + (yard - Field.startYard) * Field.px_per_yard;
        char tbuf[2], obuf[2];
        sprintf(tbuf, "%d", label / 10);
        sprintf(obuf, "%d", label % 10);

        int leftDigitX  = DIGIT_LEFT_X(dx, textSize, tbuf[0]);
        int rightDigitX = DIGIT_RIGHT_X(dx, textSize);
        int topY    = Field.top + 5 + 15;
        int bottomY = Field.top + Field.height - (8 * textSize + 5);
        int dw = 6 * textSize, dh = 8 * textSize;

        if (leftDigitX  < rect_right && leftDigitX + dw  > rect_left && topY    < rect_bottom && topY+dh    > rect_top)
            draw_string(leftDigitX, topY, tbuf, WHITE, WHITE, textSize);
        if (rightDigitX < rect_right && rightDigitX + dw > rect_left && topY    < rect_bottom && topY+dh    > rect_top)
            draw_string(rightDigitX, topY, obuf, WHITE, WHITE, textSize);
        if (leftDigitX  < rect_right && leftDigitX + dw  > rect_left && bottomY < rect_bottom && bottomY+dh > rect_top)
            draw_string(leftDigitX, bottomY, tbuf, WHITE, WHITE, textSize);
        if (rightDigitX < rect_right && rightDigitX + dw > rect_left && bottomY < rect_bottom && bottomY+dh > rect_top)
            draw_string(rightDigitX, bottomY, obuf, WHITE, WHITE, textSize);
    }
}

void Black_Top(void){
    display_fillRect(0, 241, 240,310-240,0);

}


void Home_Screen(void)
{
    uint16_t GREEN  = display_color565(0, 120, 0);
    uint16_t WHITE  = display_color565(255, 255, 255);
    uint16_t BLUE   = display_color565(0, 70, 180);
    uint16_t BLACK  = display_color565(0, 0, 0);
    uint16_t BROWN = display_color565(139, 69, 19);
    game.MIA_score = 0;
    game.BUF_score = 0;
    game.drive = 1;
    Field.startYard = -10;

    //OLD HOME SCREEN

    // Background
    display_fillRect(0, 0, 240, 310, BLACK);

    //display_fillRect(20, 200, 200, 40, BLUE);
    //display_drawRect(20, 200, 200, 40, WHITE);

    //ST7789_DrawStringStatic("G8RETROS", WHITE, 65, 220);
    //ST7789_DrawStringStatic("BOWL",  WHITE, 145, 220);

    // Start Button
    //display_fillRect(50, 30, 140, 30, BLACK);
    //display_drawRect(50, 30, 140, 30, WHITE);

    //ST7789_DrawStringStatic("PRESS START", WHITE, 75, 45);

    //display_fillRect(60, 110, 120, 30, BROWN);
    //display_fillRect(70, 100, 100, 50, BROWN);
    //display_fillRect(90, 90, 60, 70, BROWN);

    //display_fillRect(75, 120, 90, 10, WHITE);

    //display_fillRect(90, 110, 10, 30, WHITE);
    //display_fillRect(115, 110, 10, 30, WHITE);
    //display_fillRect(140, 110, 10, 30, WHITE);

    display_drawBitmapColor2x(10, 10,
                                 hurdle,
                                 100, 100);
    display_drawBitmapColor(45, 200,
                                 title,
                                 150, 38);



}
void win_screen(void){
    ST7789_Fill(0xFFFF);

    display_drawBitmapColorBLA(30, 40,
                                 ai_baby,
                                 150, 150);
    if (game.MIA_score > game.BUF_score){
        ST7789_DrawStringStatic("YOU WIN", 0, 65, 255-20);

    }
    else if (game.MIA_score == game.BUF_score){
        ST7789_DrawStringStatic("TIE GAME", 0, 65, 255-20);

    }
    else{
        ST7789_DrawStringStatic("YOU LOST", 0, 65, 255-20);

    }

}

void Press_Receive(void){
    uint16_t WHITE  = display_color565(255, 255, 255);
    ST7789_DrawStringStatic("RECEIVE KICKOFF", WHITE, 65, 255);
}

int getRandom15to35(void) {
    static int seeded = 0;
    if (!seeded) {
        srand(time(NULL));
        seeded = 1;
    }
    return (rand() % 21) + 15;
}

int getRandom25to47(void) {
    static int seeded = 0;
    if (!seeded) {
        srand(time(NULL));
        seeded = 1;
    }
    return (rand() % 23) + 25;
}

int getRandom1to100(void) {
    static int seeded = 0;
    if (!seeded) {
        srand(time(NULL));
        seeded = 1;
    }
    return (rand() % 100) + 1;
}


void Field_Goal(void) {
    uint16_t WHITE = display_color565(255, 255, 255);
    uint16_t YELLOW = display_color565(255, 255, 0);

    char buffer[32];

    static int seeded = 0;
    if (!seeded) {
        srand(time(NULL));
        seeded = 1;
    }
    int temp = (rand() % 100) + 1;

    if (temp > 50){
        sprintf(buffer, "FIELD GOAL WAS GOOD", temp);
        game.MIA_score+=3;

    }
    else {
        sprintf(buffer, "FIELD GOAL WAS NO GOOD", temp);

    }
    ST7789_DrawStringStatic(buffer, YELLOW, 20, 50);

}
void Print_Receiving_Yard(void) {
    uint16_t WHITE = display_color565(255, 255, 255);

    uint8_t temp = getRandom25to47();
    Field.startYard = 100- temp - 30;

    char buffer[32];
    sprintf(buffer, "KICKOFF CAUGHT AT %d YARDS", temp);

    ST7789_DrawStringStatic(buffer, WHITE, 20, 255);
}
void Fourth_Down(void) {
    uint16_t WHITE = display_color565(255, 255, 255);

    uint8_t temp = getRandom1to100();


    char buffer[32];
    sprintf(buffer, "FG HAS 50 PERCENT CHANCE", temp);

    ST7789_DrawStringStatic("FOURTH DOWN", WHITE, 10+30, 200);
    ST7789_DrawStringStatic("-----------", WHITE, 10+30, 200-20);

    ST7789_DrawStringStatic("GO FOR IT? (SW1)", WHITE, 10+30, 200-20-20);
    ST7789_DrawStringStatic("FIELD GOAL (SW2)", WHITE, 10+30, 200-40-20);


    ST7789_DrawStringStatic(buffer, WHITE, 20, 30);




}

void UserTeamKicking(void) {
    uint16_t WHITE = display_color565(255, 255, 255);

    uint8_t temp = getRandom15to35();

    char buffer[32];
    sprintf(buffer, "MIAMI IS KICKING OFF", temp);

    ST7789_DrawStringStatic(buffer, WHITE, 40, 200);
}

void Opp_Print_Receiving_Yard2(void) {
    uint16_t WHITE = display_color565(255, 255, 255);

    uint8_t temp = getRandom15to35();

    char buffer[32];
    sprintf(buffer, "BILLS HAVE THE BALL", temp);

    ST7789_DrawStringStatic(buffer, WHITE, 8, 155);
}
void Opp_Print_Receiving_Yard(void) {
    uint16_t WHITE = display_color565(255, 255, 255);

    uint8_t temp = getRandom15to35();

    char buffer[32];
    sprintf(buffer, "BILLS FAIR CATCH AT %d YARDS", temp);

    ST7789_DrawStringStatic(buffer, WHITE, 8, 155);
}
void Opp_Score_Or_Not(void){
    uint16_t WHITE = display_color565(255, 255, 255);
    uint8_t temp2 = getRandom15to35();
    uint8_t temp = getRandom1to100();
    char buffer[32];
    if (temp < 50){
        sprintf(buffer, "BILLS SCORE A %d YARD TD", temp2);
        ST7789_DrawStringStatic(buffer, WHITE, 8, 135);
        game.BUF_score += 7;
    }
    else if(temp >50 && temp < 70){
        sprintf(buffer, "BILLS MAKE A %d YARD FG", temp2);
        ST7789_DrawStringStatic(buffer, WHITE, 8, 135);
        game.BUF_score += 3;
    }
    else{
        sprintf(buffer, "BILLS PUNT THE BALL", temp2);
        ST7789_DrawStringStatic(buffer, WHITE, 8, 135);

    }



}
void Start_Screen(){
    uint16_t WHITE = display_color565(255, 255, 255);
    uint16_t BLUE   = display_color565(0, 70, 180);
    uint16_t CYAN = display_color565(0, 255, 255);

    ST7789_DrawStringStatic("-- WEEK 10 --", WHITE, 70+3, 255-30);

    ST7789_DrawStringStatic("MIAMI", WHITE, 20+10, 100);
    ST7789_DrawStringStatic("DOLPHINS", WHITE, 10+10, 80);
    ST7789_DrawStringStatic("3 - 7", CYAN, 20+10, 60);
    draw_player(20+10, 120, 21);


    ST7789_DrawStringStatic("BUFFALO", WHITE, 173-10, 100);
    ST7789_DrawStringStatic("BILLS", WHITE, 181-10, 80);
    ST7789_DrawStringStatic("6 - 3", BLUE, 181-10, 60);
    display_drawBitmapColor(97, 220-50-20, vs, 50, 31);
   /// ST7789_DrawStringStatic("VS", WHITE, 115, 220-50);
    draw_player(181-10, 120, 22);



}
void Print_Down_Yards(void){
    uint16_t WHITE  = display_color565(255, 255, 255);

    int yardsToGo = Current_LOS_Yard() - Field.firstDownMarkerYard;
    if (yardsToGo < 0) yardsToGo = 0;

    char down_buf[20];
    if (game.down == 1){
        sprintf(down_buf, "1ST & %d", yardsToGo);
    }
    else if (game.down == 2){
        sprintf(down_buf, "2ND & %d", yardsToGo);
    }
    else if (game.down == 3){
        sprintf(down_buf, "3RD & %d", yardsToGo);
    }
    else {
        sprintf(down_buf, "4TH & %d", yardsToGo);
    }
    ST7789_DrawStringStatic(down_buf, WHITE, 15, 255);

    char score_buf[20];
    sprintf(score_buf, "MIA %d | BUF %d", game.MIA_score, game.BUF_score);

    ST7789_DrawStringStatic(score_buf, WHITE, 120, 255);
}

void Print_Time(void){
    uint16_t WHITE  = display_color565(255, 255, 255);
    ST7789_DrawStringStatic("1st & 10", WHITE, 15, 255);
    char score_buf[20];
    sprintf(score_buf, "MIA %d | BUF %d", game.MIA_score, game.BUF_score);

    ST7789_DrawStringStatic(score_buf, WHITE, 120, 255);
}

void Touchdown_Banner(void){
    uint16_t WHITE  = display_color565(255, 255, 255);
    uint16_t YELLOW  = display_color565(255, 215, 0);

    display_fillRect(0, 150, 240,20,0);
    ST7789_DrawStringStatic("TOUCHDOWN", YELLOW, 85, 162);
}

void Tackle_Banner(void){
    uint16_t WHITE  = display_color565(255, 255, 255);
    uint16_t YELLOW  = display_color565(255, 215, 0);

    display_fillRect(0, 150, 240,20,0);
    ST7789_DrawStringStatic("TACKLE", WHITE, 100, 162);
}

void Incomplete_Banner(void){
    uint16_t WHITE  = display_color565(255, 255, 255);
    uint16_t YELLOW  = display_color565(255, 215, 0);

    display_fillRect(0, 150, 240,20,0);
    ST7789_DrawStringStatic("INCOMPLETE", WHITE, 85, 162);
}

void Draw_Football(uint16_t x, uint16_t y)
{

}
void Reset_All_Positions(void)
{
    if (false) {

        qb.x     = 205 - Field.move_left;
        qb.old_x = 205 - Field.move_left;

        wr1.x     = 180 - Field.move_left;
        wr1.old_x = 180 - Field.move_left;

        wr2.x     = 180 - Field.move_left;
        wr2.old_x = 180 - Field.move_left;

        db2.x     = 130 - Field.move_left;
        db2.old_x = 135 - Field.move_left;

        db1.x     = 130 - Field.move_left;
        db1.old_x = 135 - Field.move_left;
    }
    else {

        qb.x     = 205;
        qb.old_x = 205;

        wr1.x     = 180;
        wr1.old_x = 180;

        wr2.x     = 180;
        wr2.old_x = 180;

        db2.x     = 130;
        db2.old_x = 135;

        db1.x     = 130;
        db1.old_x = 135;
    }

    qb.y = 105;
    qb.old_x = 205;
    qb.old_y = 105;
    qb.run = false;

    Field.los = 180-3;
    qb.in_end_zone = false;
    qb.with_ball = true;

    wr1.y = 160;
    wr1.old_x = 180;
    wr1.old_y = 160;

    wr1.waiting = true;
    wr1.scored = false;
    wr1.with_ball = false;

    wr2.y = 50;
    wr2.old_y = 50;

    wr2.waiting = true;
    wr2.scored = false;
    wr2.with_ball = false;


    int r = rand() & 1;

    if (r == 0) {
        db1.speed = 4;
        db2.speed = 1;
    } else {
        db1.speed = 1;
        db2.speed = 4;
    }
    r = rand() % 10;
    if (r < 3) {
        qb.speed = 4;

    }
    else{
        qb.speed = 2;
    }


     db1.y = 150;
    db1.old_y = 150;
    db1.covering = false;
    db1.with_ball = false;

    db2.y = 60;
    db2.old_y = 60;
    db2.covering = false;
    db2.with_ball = false;

    Ball.x = 180;
    Ball.y = 50;
    Ball.old_x = 180;
    Ball.old_y = 50;

    Ball.QB = true;
    Ball.WR = false;
    Ball.inc = false;
    Ball.goto1 = false;
    Ball.goto2 = false;

    game.home_screen = false;
    game.play_start = false;
}


void Update_LineOfScrimmage_FromWR(WR_t* wr)
{
    float yards_from_left = (wr->x - Field.left) / Field.px_per_yard;

    float ball_yard_f = Field.startYard + yards_from_left;
    int   ball_yard   = (int)(ball_yard_f + 0.5f);

    int new_start = ball_yard - 30;


    if (new_start < -10) new_start = -10;
    if (new_start > 60) new_start = 60;

    Field.startYard = new_start;

    //if (Field.startYard==-10){
        //Field.move_left = 180-wr->x;
   // }
}

// The viewport always scrolls so the line of scrimmage sits at the fixed
// pixel Field.los (see Update_LineOfScrimmage_FromWR's "ball_yard - 30"),
// which means the LOS's yard-line number is always Field.startYard + 30.
int Current_LOS_Yard(void)
{
    return Field.startYard + 30;
}

// Call at the start of every new set of downs (after a kickoff is caught,
// or whenever a first down is achieved) to set where the offense needs to
// reach for the *next* first down -- 10 yards ahead, same direction as
// WR_In_Endzone/the run_* routes (toward decreasing yard numbers).
void Set_FirstDown_Marker(void)
{
    Field.firstDownMarkerYard = Current_LOS_Yard() - 10;
}

// Call after Update_LineOfScrimmage_FromWR(), once the new line of
// scrimmage reflects where the ball carrier was stopped. If the offense
// reached or passed the first-down marker, this resets the down count to
// 1st and pushes the marker another 10 yards out; otherwise it just
// advances the down count the way the callers used to do inline.
void Advance_Down_And_Check_FirstDown(void)
{
    if (Current_LOS_Yard() <= Field.firstDownMarkerYard) {
        game.down = 1;
        Set_FirstDown_Marker();
    }
    else {
        game.down++;
    }
}

// Pixel x of the yellow first-down marker line, using the same
// yard-to-pixel mapping as the yard lines/LOS.
int FirstDown_PixelX(void)
{
    float fx = Field.left + (Field.firstDownMarkerYard - Field.startYard) * Field.px_per_yard;
    return (int)fx;
}

bool WR_In_Endzone(WR_t *wr) {
    float yards_from_left = (wr->x - Field.left) / Field.px_per_yard;

    float yard = Field.startYard + yards_from_left;

    return (yard <= 0);
}

void Draw_Plays2(void){
    ST7789_Fill(0);

    display_drawBitmapColor(0, 60,
                                 playscreen,
                                 240, 193);


}

void Draw_Plays(void){
    uint16_t GREEN = display_color565(0, 150, 0);
    uint16_t RED   = display_color565(200, 0, 0);
    uint16_t WHITE = display_color565(255, 255, 255);

    ST7789_Fill(0);

    display_fillRect(5,   145, 105, 90, GREEN); display_drawRect(5,   145, 105, 90, WHITE); // SW1
    display_fillRect(130, 145, 105, 90, GREEN); display_drawRect(130, 145, 105, 90, WHITE); // SW3
    display_fillRect(5,   30,  105, 90, GREEN); display_drawRect(5,   30,  105, 90, WHITE); // SW2
    display_fillRect(130, 30,  105, 90, GREEN); display_drawRect(130, 30,  105, 90, WHITE); // SW4

    draw_string(50,  155-20, "SW1", WHITE, WHITE, 1);
    draw_string(175, 155-20, "SW2", WHITE, WHITE, 1);
    draw_string(50,  20,  "SW3", WHITE, WHITE, 1);
    draw_string(175, 20,  "SW4", WHITE, WHITE, 1);

    int baseX1 = 5;
    int baseY1 = 145;

    int qbX1 = baseX1 + 51;
    int qbY1 = baseY1 + 10;
    display_drawRect(qbX1, qbY1, 4, 4, WHITE);

    int wr1X1 = baseX1 + 20;
    int wr1Y1 = baseY1 + 20;
    display_drawRect(wr1X1, wr1Y1, 4, 4, WHITE);

    int wr2X1 = baseX1 + 82;
    int wr2Y1 = baseY1 + 20;
    display_drawRect(wr2X1, wr2Y1, 4, 4, WHITE);

    // GO route WR1
    display_drawLine(wr1X1+1, wr1Y1+3, wr1X1+1, wr1Y1+40, RED);
    display_drawLine(wr1X1+1, wr1Y1+40, wr1X1-4, wr1Y1+35, RED);
    display_drawLine(wr1X1+1, wr1Y1+40, wr1X1+6, wr1Y1+35, RED);

    // SLANT WR2
    display_drawLine(wr2X1+1, wr2Y1+3, wr2X1-30, wr2Y1+30, RED);
    display_drawLine(wr2X1-30, wr2Y1+30, wr2X1-30+6, wr2Y1+30, RED);
    display_drawLine(wr2X1-30, wr2Y1+30, wr2X1-30, wr2Y1+30-6, RED);


    int baseX2 = 130;
    int baseY2 = 145;

    int qbX2 = baseX2 + 51;
    int qbY2 = baseY2 + 10;
    display_drawRect(qbX2, qbY2, 4, 4, WHITE);

    int wr1X2 = baseX2 + 20;
    int wr1Y2 = baseY2 + 20;
    display_drawRect(wr1X2, wr1Y2, 4, 4, WHITE);

    int wr2X2 = baseX2 + 82;
    int wr2Y2 = baseY2 + 20;
    display_drawRect(wr2X2, wr2Y2, 4, 4, WHITE);

    // GO route WR1
    display_drawLine(wr1X2+1, wr1Y2+3, wr1X2+1, wr1Y2+40, RED);
    display_drawLine(wr1X2+1, wr1Y2+40, wr1X2-4, wr1Y2+35, RED);
    display_drawLine(wr1X2+1, wr1Y2+40, wr1X2+6, wr1Y2+35, RED);

    // IN WR2
    display_drawLine(wr2X2+1, wr2Y2+3, wr2X2+1, wr2Y2+30, RED);
    display_drawLine(wr2X2+1, wr2Y2+30, wr2X2-30, wr2Y2+30, RED);
    display_drawLine(wr2X2-30, wr2Y2+30, wr2X2-30+6, wr2Y2+30+6, RED);
    display_drawLine(wr2X2-30, wr2Y2+30, wr2X2-30+6, wr2Y2+30-6, RED);


    int baseX3 = 5;
    int baseY3 = 30;

    int qbX3 = baseX3 + 51;
    int qbY3 = baseY3 + 10;
    display_drawRect(qbX3, qbY3, 4, 4, WHITE);

    int wr1X3 = baseX3 + 20;
    int wr1Y3 = baseY3 + 20;
    display_drawRect(wr1X3, wr1Y3, 4, 4, WHITE);

    int wr2X3 = baseX3 + 82;
    int wr2Y3 = baseY3 + 20;
    display_drawRect(wr2X3, wr2Y3, 4, 4, WHITE);

    display_drawLine(wr1X3+1, wr1Y3+3, wr1X3+1, wr1Y3+30, RED);
    display_drawLine(wr1X3+1, wr1Y3+30, wr1X3+30, wr1Y3+30, RED);
    display_drawLine(wr1X3+30, wr1Y3+30, wr1X3+30-6, wr1Y3+30+6, RED);
    display_drawLine(wr1X3+30, wr1Y3+30, wr1X3+30-6, wr1Y3+30-6, RED);

    // SLANT WR2 wr2X3
    display_drawLine(wr2X3+1, wr2Y3+3, wr2X3+1, wr2Y3+40, RED);
    display_drawLine(wr2X3+1, wr2Y3+40, wr2X3-4, wr2Y3+35, RED);
    display_drawLine(wr2X3+1, wr2Y3+40, wr2X3+6, wr2Y3+35, RED);

    int baseX4 = 130;
    int baseY4 = 30;

    int qbX4 = baseX4 + 51;
    int qbY4 = baseY4 + 10;
    display_drawRect(qbX4, qbY4, 4, 4, WHITE);

    int wr1X4 = baseX4 + 20;
    int wr1Y4 = baseY4 + 20;
    display_drawRect(wr1X4, wr1Y4, 4, 4, WHITE);

    int wr2X4 = baseX4 + 82;
    int wr2Y4 = baseY4 + 20;
    display_drawRect(wr2X4, wr2Y4, 4, 4, WHITE);

    // GO route WR1
    display_drawLine(wr1X4+1, wr1Y4+3, wr1X4+1, wr1Y4+40, RED);
    display_drawLine(wr1X4+1, wr1Y4+40, wr1X4-4, wr1Y4+35, RED);
    display_drawLine(wr1X4+1, wr1Y4+40, wr1X4+6, wr1Y4+35, RED);

    // SLANT WR2
    display_drawLine(wr2X4+1, wr2Y4+3, wr2X4-30, wr2Y4+30, RED);
    display_drawLine(wr2X4-30, wr2Y4+30, wr2X4-30+6, wr2Y4+30, RED);
    display_drawLine(wr2X4-30, wr2Y4+30, wr2X4-30, wr2Y4+30-6, RED);

    return;
}

void run_in(WR_t *wr, uint8_t start_x)
{
    static int y_dir= 1;

    if (wr->x > start_x - 40)
    {
        wr->x -= wr->speed;
    }
    else
    {
        if (y_dir == 0)
        {
            wr->y += wr->speed;
            if (wr->y >= 170)
                y_dir = 1;
        }
        else
        {
            wr->y -= wr->speed;
            if (wr->y <= 50)
                y_dir = 0;
        }
    }
}

void run_out(WR_t *wr, uint8_t start_x)
{
    static int y_dir= 0;

    if (wr->x > start_x - 40)
    {
        wr->x -= wr->speed;
    }
    else
    {
        if (y_dir == 0)
        {
            wr->y += wr->speed;
            if (wr->y >= 170)
                y_dir = 1;
        }
        else
        {
            wr->y -= wr->speed;
            if (wr->y <= 50)
                y_dir = 0;
        }
    }
}


void run_comeback(WR_t *wr, uint8_t start_x) {
    if (wr->x > start_x - 25)
        wr->x -= wr->speed;
    else
        wr->x += wr->speed;
}

void run_curl(WR_t *wr, uint8_t start_x) {
    static int y_direction = 1;

    if (wr->x >= 71) {
        wr->x -= wr->speed;
    }

    if (y_direction == 0) {
        wr->y -= wr->speed;
        if ( wr->y <= 50) {
            y_direction = 1;
        }
    }
    else {
        wr->y += wr->speed;
        if (wr->y >= 170) {
            y_direction = 0;
        }
    }
}


void run_slant(WR_t *wr) {
    static int y_direction = 1;

    if (wr->x >= 71) {
        wr->x -= wr->speed;
    }

    if (y_direction == 0) {
        wr->y += wr->speed;
        if (wr->y >= 170) {
            y_direction = 1;
        }
    }
    else {
        wr->y -= wr->speed;
        if (wr->y <= 50) {
            y_direction = 0;
        }
    }
}

void run_post(WR_t *wr) {
    wr->x -= wr->speed;
    wr->y -= (wr->speed / 2);
}

void run_corner(WR_t *wr) {
    wr->x -= wr->speed;
    wr->y += (wr->speed / 2);
}

void run_go(WR_t *wr) {
    static int y_direction = 0;

    if ((Field.startYard == -10 && wr->x <= 69) || (wr->x <= 10)){
        if (y_direction == 0) {
            wr->y += wr->speed;
            if (wr->y >= 170) {
                y_direction = 1;
            }
        }
        else {
            wr->y -= wr->speed;
            if (wr->y <= 50) {
                y_direction = 0;
            }
        }
        return;
    }

    wr->x -= (wr->speed + 1);
}

void db_follow(WR_t *wr, DB_t *db, int state) {
    if (state==5){
        db->speed = 4;

    }
    int dx = 0, dy = 0;

    if (db->x < wr->x - 4)      dx =  db->speed;
    else if (db->x > wr->x + 4) dx = -db->speed;

    if (db->y < wr->y - 4)      dy =  db->speed;
    else if (db->y > wr->y + 4) dy = -db->speed;

    db->old_x = db->x;
    db->old_y = db->y;

    db->x += dx;
    db->y += dy;
}

void draw_player(int x, int y, int run){


    if (run == 0){
        display_drawBitmapColor(x, y, W_BALL_10x17_LEG_TOGETHER, 10, 17);

    }
    else if (run == 1){
        display_drawBitmapColor(x, y, W_BALL_10x17_LEG_APART, 10, 17);

    }
    else if (run == 2){
        display_drawBitmapColor(x, y, RUN_10x17_LEG_APART, 10, 17);

    }
    else if (run == 3){
        display_drawBitmapColor(x, y, RUN2_10x17_LEG_APART, 10, 17);

    }
    else if (run == 4){
        display_drawBitmapColor(x, y, BRUN_10x17_LEG_APART, 10, 17);

    }
    else if (run == 5){
        display_drawBitmapColor(x, y, BRUN2_10x17_LEG_APART, 10, 17);

    }
    else if (run == 20){
        display_drawBitmapColor(x, y,BRUN2_20x34_LEG_APART, 20, 34);

    }
    else if (run == 21){
        display_drawBitmapColor(x, y, W_BALL_40x68_LEG_TOGETHER, 40, 68);

    }
    else if (run == 22){
        display_drawBitmapColor(x, y, BRUN2_40x68_LEG_APART, 40, 68);

    }

}


bool player_near_line(int x_line, int px, int py, int pw, int ph){
    int left  = px;
    int right = px + pw;

    int dist = 0;
    if (x_line < left)
        dist = left - x_line;
    else if (x_line > right)
        dist = x_line - right;

    return (dist <= 1);
}

bool db_near_wr(DB_t *db, WR_t *wr, int margin)
{
    int left   = wr->x - margin;
    int right  = wr->x + wr->w + margin;
    int top    = wr->y - margin;
    int bottom = wr->y + wr->h + margin;

    return (db->x >= left && db->x <= right &&
            db->y >= top  && db->y <= bottom);
}


static void draw_vertical_line_clipped(int x, int y_top, int y_bottom)
{
    #define WHITE       display_color565(255,255,255)

    PlayerBox_t players[5];

    players[0].x = qb.x;  players[0].y = qb.y;  players[0].w = qb.w;  players[0].h = qb.h;
    players[1].x = wr1.x; players[1].y = wr1.y; players[1].w = wr1.w; players[1].h = wr1.h;
    players[2].x = wr2.x; players[2].y = wr2.y; players[2].w = wr2.w; players[2].h = wr2.h;
    players[3].x = db1.x; players[3].y = db1.y; players[3].w = db1.w; players[3].h = db1.h;
    players[4].x = db2.x; players[4].y = db2.y; players[4].w = db2.w; players[4].h = db2.h;

    for (int a = 0; a < 5; a++) {
        for (int b = a + 1; b < 5; b++) {
            if (players[b].y < players[a].y) {
                PlayerBox_t tmp = players[a];
                players[a] = players[b];
                players[b] = tmp;
            }
        }
    }

    const int margin = 0;

    int segment_start = y_top;

    for (int i = 0; i < 5; i++)
    {
        int px = players[i].x;
        int py = players[i].y;
        int pw = players[i].w;
        int ph = players[i].h;

        if (x >= px - margin && x <= px + pw + margin)
        {
            int gap_top    = py - margin;
            int gap_bottom = py + ph + margin;

            if (gap_top > segment_start)
                display_drawLine(x, segment_start, x, gap_top, WHITE);

            segment_start = gap_bottom;
        }
    }

    if (segment_start < y_bottom)
        display_drawLine(x, segment_start, x, y_bottom, WHITE);
}


