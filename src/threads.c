// G8RTOS_Threads.c
// Date Created: 2023-07-25
// Date Updated: 2025-07-09
// Defines for thread functions.

/************************************Includes***************************************/
#include "G8RTOS/G8RTOS.h"
#include "./threads.h"
#include "./extra.h"



#include "./MultimodDrivers/multimod.h"
#include "./MultimodDrivers/multimod_uart.h"
#include "./MultimodDrivers/multimod_LaunchpadLED.h"
#include "./MultimodDrivers/multimod_joystick.h"
#include "./MultimodDrivers/multimod_ST7789.h"
#include "./MultimodDrivers/GFX_Library.h"
#include "./MultimodDrivers/multimod_spi.h"


#include "./MultimodDrivers/multimod_buttons.h"
#include "./MultimodDrivers/multimod_ST7789.h"
#include "./MultimodDrivers/multimod_LaunchpadButtons.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
/************************************Includes***************************************/
/*********************************Global Variables**********************************/


// y-axis controls z or y
uint8_t joystick_y = 1;

uint8_t Joystick_flag = 0;
uint8_t xy_flag = 0;
volatile uint8_t to_kill = 0;
volatile uint8_t draw_flag = 0;
volatile bool every_other = true;

volatile GameState_t game_state = BOOTUP;//BOOTUP;

/*************************************Defines***************************************/
// Assumes that the system clock is 16 MHz.
#define delay_0_1_s     (1600000/3)




/*************************************Defines***************************************/
semaphore_t sem_UART;
semaphore_t sem_I2CA;
semaphore_t sem_SPI;
semaphore_t sem_PCA_buttons;
semaphore_t sem_Joystick;
semaphore_t sem_Thread;
semaphore_t sem_Database;
semaphore_t sem_buttonFIFO;

semaphore_t* ref_UART = &sem_UART;
semaphore_t* ref_I2CA = &sem_I2CA;
semaphore_t* ref_SPI = &sem_SPI;
semaphore_t* ref_PCA_buttons = &sem_PCA_buttons;
semaphore_t* ref_Joystick = &sem_Joystick;
semaphore_t* ref_Thread = &sem_Thread;
semaphore_t* ref_Database = &sem_Database;
semaphore_t* ref_buttonFIFO = &sem_buttonFIFO;


/**********************************************************************************/


volatile int16_t button1 = 1;
volatile int16_t button2 = 1;
volatile int8_t qb_run =0;
volatile int8_t wr1_run =3;
volatile int8_t wr2_run =3;
volatile int8_t db1_run =5;
volatile int8_t db2_run =5;
volatile bool animate_players = false;
volatile int8_t inc_flag = 1;
// True from the moment Passing_Thread is spawned until it actually exits.
// Needed so the "unstick" dummy FIFO write (below, where a tackle/incomplete
// spawns the next banner thread) only fires when Passing_Thread might
// genuinely still be blocked in ReadFIFO(BUTTON_FIFO) waiting for a throw
// button -- if a pass was already thrown and caught, Passing_Thread exited
// long ago and there's nothing left to "unstick"; writing a dummy value
// anyway would leave a stray extra press sitting in the FIFO that the
// *next* down's Play_Select_Thread/Redraw_Thread would wrongly consume
// instead of the player's real next press.
volatile bool passing_thread_pending = false;
volatile bool paused = false;
volatile char sound = 'T';



/********************************Public Functions***********************************/


void Idle_Thread(void) {
    while(1){


    }
}
void Sound_Thread(void) {
    while(1){
        G8RTOS_WaitSemaphore(&sem_UART);
        UARTprintf("%c", sound);
        G8RTOS_SignalSemaphore(&sem_UART);
        sleep(100);
    }
}

void Home_Screen_Thread(){
    Home_Screen();
    int temp;

    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if (temp != 0){
            G8RTOS_WaitSemaphore(&sem_SPI);

            ST7789_Fill(0);
            Start_Screen();

            G8RTOS_SignalSemaphore(&sem_SPI);
            G8RTOS_AddThread(Start_Screen_Thread, 10, "RR");
            G8RTOS_KillSelf();

        }
    }
}
void Start_Screen_Thread(){
    int temp;
    Field.los = 178;

    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);

        if (temp != 0){
            sound='A';
            G8RTOS_WaitSemaphore(&sem_SPI);

            Redraw_Field();

            Black_Top();
            display_drawLine(0, 240, 240, 240, 0xFFFF);

            Press_Receive();
            G8RTOS_SignalSemaphore(&sem_SPI);

            G8RTOS_AddThread(Ready_Receive_Thread, 10, "RR");
            game.down = 1;
            G8RTOS_KillSelf();

        }
    }


}
void Ready_Receive_Thread(){
    int temp;
    bool state =false;
    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if (temp != 0){
            if (!state){
                G8RTOS_WaitSemaphore(&sem_SPI);

                Black_Top();
                display_drawLine(0, 240, 240, 240, 0xFFFF);
                Print_Receiving_Yard();
                Set_FirstDown_Marker();
                G8RTOS_SignalSemaphore(&sem_SPI);
                state = true;
            }
            else{
                G8RTOS_WaitSemaphore(&sem_SPI);

                Black_Top();
                display_drawLine(0, 240, 240, 240, 0xFFFF);
                G8RTOS_SignalSemaphore(&sem_SPI);

                G8RTOS_AddThread(Play_Select_Thread, 10, "RR");
                G8RTOS_KillSelf();
            }





        }
}


}

void Play_Select_Thread(){
    sound ='A';
    Draw_Plays2();

    int temp;
    while(1){

        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);

        if ((temp & 2) == 2){
            wr1.route = in;

            wr2.route = curl;
        }
        else if ((temp & 4) == 4) {
            wr1.route = go;
            wr2.route = out;

        }
        else if ((temp & 8) == 8) {
            wr1.route = slant;
            wr2.route = out;
        }
        else if ((temp & 16) == 16) {
            wr1.route = go;
            wr2.route = curl;
        }

        G8RTOS_AddThread(Redraw_Thread, 10, "RR");
        G8RTOS_KillSelf();
    }
}
void Redraw_Thread(){
    Black_Top();
    animate_players = false;

    Redraw_Field();
    display_drawLine(0, 240, 240, 240, 0xFFFF);
    display_drawLine(Field.los, 1,Field.los, 230, 0x497F);
    {
        int fdX = FirstDown_PixelX();
        if (fdX >= Field.left && fdX <= Field.left + Field.width)
            display_drawLine(fdX, 1, fdX, 230, 0xFFE0);
    }
    Print_Down_Yards();
    draw_player(wr1.x, wr1.y, 3);
    draw_player(wr2.x, wr2.y, 3);
    draw_player(db1.x, db1.y, 5);
    draw_player(db2.x, db2.y, 5);
    draw_player(qb.x, qb.y, 0);






    draw_flag = 1;
    int temp;
    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);

        if (temp!=0) {
            sound ='O';

            G8RTOS_AddThread(QB_Thread, 10, "QB");
            G8RTOS_AddThread(WR_Thread, 10, "WR");
            G8RTOS_AddThread(DB_Thread, 10, "DB");
            game.play_start = true;
            game_state = QB_WBALL;
            passing_thread_pending = true;
            G8RTOS_AddThread(Passing_Thread, 10, "RR");
            G8RTOS_KillSelf();


        }
    }

}

void Tackle_Thread(void){
    sound = 'Y';
    Tackle_Banner();
    int temp;
    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if (temp != 0) {

            if (wr1.with_ball){
                wr1.with_ball = false;
                Update_LineOfScrimmage_FromWR(&wr1);
            }
            else if (wr2.with_ball){
                wr2.with_ball = false;
                Update_LineOfScrimmage_FromWR(&wr2);
            }
            else if (qb.run){
                qb.run = false;
                Update_LineOfScrimmage_FromWR(&qb);

            }
            Advance_Down_And_Check_FirstDown();
            inc_flag = 1;
            Reset_All_Positions();
            if (game.down <4){
                G8RTOS_AddThread(Play_Select_Thread, 10, "Ball");
                G8RTOS_KillSelf();


            }
            else if (game.down==4){
                G8RTOS_WaitSemaphore(&sem_SPI);

                ST7789_Fill(0);
                Fourth_Down();
                G8RTOS_SignalSemaphore(&sem_SPI);

                G8RTOS_AddThread(Fourth_Down_Thread, 10, "Ball");
                G8RTOS_KillSelf();

            }
            else{
                sound ='D';
                G8RTOS_WaitSemaphore(&sem_SPI);

                ST7789_Fill(0);
                Opp_Print_Receiving_Yard2();
                G8RTOS_SignalSemaphore(&sem_SPI);

                G8RTOS_AddThread(Fail4_Thread, 10, "Ball");
                G8RTOS_KillSelf();

            }
        }
    }
}

void Fail4_Thread(void){
    int temp;
    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if (temp!=0) {
            game.drive ++;
            G8RTOS_WaitSemaphore(&sem_SPI);

            Opp_Score_Or_Not();
            G8RTOS_SignalSemaphore(&sem_SPI);

            if (game.drive < 4){
                Field.startYard = -10;
                G8RTOS_AddThread(Start_Screen_Thread, 10, "Ball");
                G8RTOS_KillSelf();

            }
            else {
                G8RTOS_AddThread(Game_End_Thread, 10, "Ball");

                G8RTOS_KillSelf();

            }
        }
    }
}

void Incomplete_Thread(void){
    sound = 'F';
    Incomplete_Banner();
    game_state = TACKLE_INC_WAIT;
    int temp;
    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if (temp != 0) {

            if (wr1.with_ball){
                wr1.with_ball = false;
                Update_LineOfScrimmage_FromWR(&wr1);
            }
            else if (wr2.with_ball){
                wr2.with_ball = false;
                Update_LineOfScrimmage_FromWR(&wr2);
            }
            Advance_Down_And_Check_FirstDown();
            inc_flag = 1;
            Reset_All_Positions();
            if (game.down <4){
                G8RTOS_AddThread(Play_Select_Thread, 10, "Ball");
                G8RTOS_KillSelf();


            }
            else if (game.down==4){
                G8RTOS_WaitSemaphore(&sem_SPI);

                ST7789_Fill(0);
                Fourth_Down();
                G8RTOS_SignalSemaphore(&sem_SPI);

                G8RTOS_AddThread(Fourth_Down_Thread, 10, "Ball");
                G8RTOS_KillSelf();


            }
            else{
                sound ='D';
                G8RTOS_WaitSemaphore(&sem_SPI);

                ST7789_Fill(0);
                Opp_Print_Receiving_Yard2();
                G8RTOS_SignalSemaphore(&sem_SPI);

                G8RTOS_AddThread(Fail4_Thread, 10, "Ball");
                G8RTOS_KillSelf();

            }
        }
    }
}

void Fourth_Down_Thread(void){
    int temp;
    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if ((temp & 2) == 2){
            G8RTOS_AddThread(Play_Select_Thread, 10, "Ball");
            G8RTOS_KillSelf();

        }
        else if ((temp & 4) == 4) {
            G8RTOS_WaitSemaphore(&sem_SPI);

            Field_Goal();
            G8RTOS_SignalSemaphore(&sem_SPI);

            game.drive ++;
            G8RTOS_AddThread(User_Team_Kicking_Thread, 10, "Ball");
            G8RTOS_KillSelf();

        }
    }
}

void User_Team_Kicking_Thread(void){
    int temp;
    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if (temp!=0) {
            sound ='D';
            G8RTOS_WaitSemaphore(&sem_SPI);

            ST7789_Fill(0);
            UserTeamKicking();
            G8RTOS_SignalSemaphore(&sem_SPI);

            G8RTOS_AddThread(User_Kick_Thread, 10, "Ball");
            G8RTOS_KillSelf();

        }
    }
}
void User_Kick_Thread(void){
    int temp;
    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if (temp!=0) {
            G8RTOS_WaitSemaphore(&sem_SPI);

            Opp_Print_Receiving_Yard();
            sleep(1000);
            Opp_Score_Or_Not();
            G8RTOS_SignalSemaphore(&sem_SPI);

            sleep(1000);
            if (game.drive < 4){
                G8RTOS_AddThread(Start_Screen_Thread, 10, "RR");
                G8RTOS_KillSelf();

            }
            else {
                G8RTOS_AddThread(Game_End_Thread, 10, "RR");
                G8RTOS_KillSelf();

            }
        }
    }
}

void Game_End_Thread(void){
    int temp;



    while(1){
        sound = 'Z';

        win_screen();
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if (temp!=0) {
            G8RTOS_AddThread(Home_Screen_Thread, 10, "RR");
            G8RTOS_KillSelf();

        }
    }
}

void Touchdown_Thread(void){

    draw_flag = 0;
    game.drive ++;
    game.MIA_score += 7;
    sound = 'B';
    Reset_All_Positions();
    Touchdown_Banner();
    game_state = IDLE_TD;
    int temp;
    while(1){
        temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
        if (temp!=0) {
            sound ='D';
            G8RTOS_WaitSemaphore(&sem_SPI);

            ST7789_Fill(0);
            UserTeamKicking();
            G8RTOS_SignalSemaphore(&sem_SPI);

            G8RTOS_AddThread(User_Kick_Thread, 10, "Ball");
            G8RTOS_KillSelf();

        }
    }
}

void Passing_Thread(){

    int temp;

    while(1){
        while(paused){}

            if (wr1.with_ball || wr2.with_ball || Ball.goto1 || Ball.goto2 || inc_flag ==0){
                passing_thread_pending = false;
                G8RTOS_KillSelf();

            }
            animate_players = true;
            if (qb.run){
                passing_thread_pending = false;
                G8RTOS_KillSelf();

            }
            temp = G8RTOS_ReadFIFO(BUTTON_FIFO);
            if ((temp & 2) == 2 && !paused){
                Ball.goto1 = true;
                passing_thread_pending = false;
                G8RTOS_AddThread(Ball_Thread, 10, "Ball");
                G8RTOS_KillSelf();

            }
            else if ((temp & 4) == 4 && !paused) {
                Ball.goto2 = true;
                passing_thread_pending = false;
                G8RTOS_AddThread(Ball_Thread, 10, "Ball");
                G8RTOS_KillSelf();

            }

        }
}


void Read_Buttons() {
    while(1) {
        G8RTOS_WaitSemaphore(&sem_PCA_buttons);
        int value = MultimodButtons_Get();
        if (value != 0){
            sleep(30);
            G8RTOS_WriteFIFO(BUTTON_FIFO, value);
            G8RTOS_SignalSemaphore(&sem_buttonFIFO);
        }
        sleep(150);
        }
    }


void QB_Thread(void){

    while(1){
        while(paused){}
        if (game_state == QB_WBALL){
            int joyX = JOYSTICK_GetX();
            int joyY = JOYSTICK_GetY();
            int dx = 0, dy = 0;

            if (joyX < 1000){
                dx = -qb.speed;
            }
            else if (joyX > 3000){
                dx = qb.speed;
            }
            if (joyY < 1000){
                dy = qb.speed;
            }
            else if (joyY > 3000){
                dy = -qb.speed;
            }

            qb.x += dx;
            qb.y += dy;
        }
        else if (draw_flag == 0){
            G8RTOS_KillSelf();
        }

        sleep(100);

    }
}
void WR_Thread(void){
    static uint8_t sx1 = 0;
    static uint8_t sx2 = 0;

    while(1){
        while(paused){}

        if (draw_flag == 0){
            G8RTOS_KillSelf();
        }

        if (game_state == QB_WBALL){
            if (game.play_start && sx1 == 0){
                sx1 = wr1.x;
                sx2 = wr2.x;
            }

            if (game.play_start){
                switch (wr1.route) {
                    case in:       run_in(&wr1,  sx1); break;
                    case out:      run_out(&wr1, sx1); break;
                    case slant:    run_slant(&wr1); break;
                    case post:     run_post(&wr1); break;
                    case corner:   run_corner(&wr1); break;
                    case go:       run_go(&wr1); break;
                    case comeback: run_comeback(&wr1, sx1); break;
                    case curl:     run_curl(&wr1, sx1); break;
                }

                switch (wr2.route) {
                    case in:       run_in(&wr2,  sx2); break;
                    case out:      run_out(&wr2, sx2); break;
                    case slant:    run_slant(&wr2); break;
                    case post:     run_post(&wr2); break;
                    case corner:   run_corner(&wr2); break;
                    case go:       run_go(&wr2); break;
                    case comeback: run_comeback(&wr2, sx2); break;
                    case curl:     run_curl(&wr2, sx2); break;
                }
            }
        }
        else if (game_state == WR1_WBALL){
            if (wr1.with_ball && WR_In_Endzone(&wr1)) {
                draw_flag =0;
                G8RTOS_AddThread(Touchdown_Thread, 10, "RR");
                wr1.scored = true;
                G8RTOS_KillSelf();
            }

            if (wr1.y <=4 || wr1.y >= 230){
                game_state = OOB;
                G8RTOS_KillSelf();
            }
            int joyX = JOYSTICK_GetX();
            int joyY = JOYSTICK_GetY();
            int dx = 0, dy = 0;

            if (joyX < 1000){
                dx = -2;
            }
            else if (joyX > 3000){
                dx = 2;
            }
            if (joyY < 1000){
                dy = 2;
            }
            else if (joyY > 3000){
                dy = -2;
            }

            wr1.x += dx;
            wr1.y += dy;
        }
        else if (game_state == WR2_WBALL){
            if (wr2.with_ball && WR_In_Endzone(&wr2)) {
                G8RTOS_AddThread(Touchdown_Thread, 10, "RR");
                draw_flag =0;

                wr2.scored = true;
                G8RTOS_KillSelf();

            }
            if (wr2.y <=4 || wr2.y >= 230){
                game_state = OOB;
            }
            int joyX = JOYSTICK_GetX();
            int joyY = JOYSTICK_GetY();
            int dx = 0, dy = 0;

            if (joyX < 1000){
                dx = -2;
            }
            else if (joyX > 3000){
                dx = 2;
            }
            if (joyY < 1000){
                dy = 2;
            }
            else if (joyY > 3000){
                dy = -2;
            }


            wr2.x += dx;
            wr2.y += dy;


        }


        sleep(100);
    }
}
void DB_Thread(void){
    while(1){
        while(paused){}

        if (draw_flag==0){
            G8RTOS_KillSelf();

        }
        if (qb.x <= 180 ){
            db_follow(&qb, &db1, 1);
            db_follow(&qb, &db2,1);
            qb.run = true;

        }
        if (qb.run == true){
            if ( (abs(db1.x - qb.x) < 6 && abs(db1.y - qb.y) < 6) ||
                 (abs(db2.x - qb.x) < 6 && abs(db2.y - qb.y) < 6) )
            {
                draw_flag = 0;
                // Passing_Thread is almost always still blocked inside its
                // own ReadFIFO(BUTTON_FIFO) call waiting for a throw button
                // (it only re-checks "should I exit?" *after* a press wakes
                // it up). Without this, the player's next press after the
                // tackle gets silently consumed by that stale thread instead
                // of by Tackle_Thread's "press any button to continue" read,
                // which is why it used to take two presses. Writing one
                // dummy value here wakes/drains it immediately, before
                // Tackle_Thread starts reading, so the player's real next
                // press reaches the banner.
                //
                // Only do this if Passing_Thread is actually still pending --
                // if a pass was already thrown and caught earlier this down,
                // it already exited on its own and there's nothing to drain;
                // writing a dummy value anyway would leave a stray extra
                // press sitting in the FIFO for some *later* read (like the
                // next down's play-select or snap) to wrongly consume
                // instead of the player's real press there.
                if (passing_thread_pending) {
                    G8RTOS_WriteFIFO(BUTTON_FIFO, 1);
                    passing_thread_pending = false;
                }
                G8RTOS_AddThread(Tackle_Thread, 10, "RR");
                G8RTOS_KillSelf();
            }
        }
        else if (game_state == QB_WBALL){
            db_follow(&wr1, &db1, 1);
            db_follow(&wr2, &db2,1);
        }

        if (game_state == WR1_WBALL){
            db_follow(&wr1, &db1, 5);
            db_follow(&wr1, &db2, 5);

            if ( (abs(db1.x - wr1.x) < 6 && abs(db1.y - wr1.y) < 6) ||
                 (abs(db2.x - wr1.x) < 6 && abs(db2.y - wr1.y) < 6) )
            {
                draw_flag = 0;
                if (passing_thread_pending) { // see note in the qb.run tackle branch above
                    G8RTOS_WriteFIFO(BUTTON_FIFO, 1);
                    passing_thread_pending = false;
                }
                G8RTOS_AddThread(Tackle_Thread, 10, "RR");
                G8RTOS_KillSelf();
            }

        }

        if (game_state == WR2_WBALL){
            db_follow(&wr2, &db1, 5);
            db_follow(&wr2, &db2, 5);

            if ( (abs(db2.x - wr2.x) < 6 && abs(db2.y - wr2.y) < 6) ||
                 (abs(db1.x - wr2.x) < 6 && abs(db1.y - wr2.y) < 6) )
            {
                draw_flag = 0;

                if (passing_thread_pending) { // see note in the qb.run tackle branch above
                    G8RTOS_WriteFIFO(BUTTON_FIFO, 1);
                    passing_thread_pending = false;
                }
                G8RTOS_AddThread(Tackle_Thread, 10, "RR");
                G8RTOS_KillSelf();
            }

        }
        if (game_state==INCOMPLETE || game_state==TACKLE_INC_WAIT ){
            G8RTOS_KillSelf();
        }

        sleep(100);
    }
}


void Ball_Thread(void){
    while(1){
        if (!Ball.goto1 && !Ball.goto2){
            sleep(10);
            continue;
        }

        uint8_t sx = qb.x;
        uint8_t sy = qb.y;

        uint8_t tx, ty;
        if (Ball.goto1){
            tx = wr1.x;
            ty = wr1.y;
        }
        else {
            tx = wr2.x;
            ty = wr2.y;
        }

        static int dx, dy, adx, ady;
        float ratio;

        if (!Ball.inc) {
            Ball.x = sx;
            Ball.y = sy;
            Ball.old_x = Ball.x;
            Ball.old_y = Ball.y;
            Ball.inc = true;

            dx = tx - sx;
            dy = ty - sy;
            adx = abs(dx);
            ady = abs(dy);
        }

        dx = tx - Ball.x;
        dy = ty - Ball.y;
        adx = abs(dx);
        ady = abs(dy);

        if (adx >= ady) {
            ratio = (ady == 0 ? 0 : (float)ady / (float)adx);
            Ball.x += (dx > 0 ? 1 : -1);
            Ball.y += (dy > 0 ? ratio : -ratio);
        }
        else {
            ratio = (adx == 0 ? 0 : (float)adx / (float)ady);
            Ball.y += (dy > 0 ? 1 : -1);
            Ball.x += (dx > 0 ? ratio : -ratio);
        }

        if ((int)Ball.x == tx && (int)Ball.y == ty)
        {
            bool incomplete = false;

            if (Ball.goto1) {
                // check dbs around WR1
                if (db_near_wr(&db1, &wr1, 5) || db_near_wr(&db2, &wr1, 5)) {
                    incomplete = true;
                }
            }
            else {
                // check dbs around WR2
                if (db_near_wr(&db1, &wr2, 5) || db_near_wr(&db2, &wr2, 5)) {
                    incomplete = true;
                }
            }

            if (incomplete) {
                // ball hits WR but DB breaks it up
                draw_flag = 0;
                inc_flag = 0;

                Ball.goto1 = false;
                Ball.goto2 = false;
                Ball.inc   = false;
                game_state = INCOMPLETE;
                // Note: by the time Ball_Thread runs at all, Passing_Thread
                // already set passing_thread_pending=false and killed itself
                // (it does that right before spawning Ball_Thread in the
                // first place), so this is never actually pending here --
                // this guard just matches the other call sites for safety.
                if (passing_thread_pending) {
                    G8RTOS_WriteFIFO(BUTTON_FIFO, 1);
                    passing_thread_pending = false;
                }
                G8RTOS_AddThread(Incomplete_Thread, 10, "Ball");

                G8RTOS_KillSelf();
            }

            // otherwise WR catches
            if (Ball.goto1){
                wr1.with_ball = true;
                game_state = WR1_WBALL;
                G8RTOS_KillSelf();
            }
            else {
                wr2.with_ball = true;
                game_state = WR2_WBALL;
                G8RTOS_KillSelf();
            }

            Ball.goto1 = false;
            Ball.goto2 = false;
            Ball.inc = false;
        }


        sleep(8);
    }
}


void Read_JoystickPress() {
    int count =0;
    while(1) {
        G8RTOS_WaitSemaphore(&sem_Joystick);
        count++;
        Joystick_flag = JOYSTICK_GetPress();
        if (Joystick_flag == 0){
           paused = !paused;
           if (paused){
               animate_players = false;

           }
           else{
               animate_players = true;
           }

            Joystick_flag = 1;
            if (joystick_y == 1){
                joystick_y = 0;
            }
            else {
                joystick_y = 1;
            }

        }
        else {
            Joystick_flag = 0;
        }
        //UARTprintf("Joystick Button Press: %d\n", Joystick_flag);
        sleep(100);


    }
}
/********************************Periodic Threads***********************************/


void Draw_Screen(void){

    uint16_t BROWN = display_color565(70, 35, 10);
    uint16_t GREEN = display_color565(0, 120, 0);

    if (draw_flag==0){
        return;
    }

    // Field art (yard lines, hash marks, LOS, first-down marker, yard
    // digits) is no longer redrawn in full every tick -- instead each
    // player/ball erase below calls Redraw_Lines_In_Rect() to patch back
    // only the handful of pixels its own green eraser rect just punched a
    // hole in. See Redraw_Lines_In_Rect()'s comment in extra.c for why.
    display_fillRect(Ball.old_x, Ball.old_y, Ball.w, Ball.h, GREEN);
    Redraw_Lines_In_Rect(Ball.old_x, Ball.old_y, Ball.w, Ball.h);

    if ((game_state == WR1_WBALL && wr1.with_ball) ||
        (game_state == WR2_WBALL && wr2.with_ball))
    {
        display_fillRect(Ball.x, Ball.y, Ball.w, Ball.h, GREEN);
        Redraw_Lines_In_Rect(Ball.x, Ball.y, Ball.w, Ball.h);
    }
    else if (Ball.goto1 || Ball.goto2)
    {
        display_fillRect(Ball.old_x, Ball.old_y, Ball.w, Ball.h, GREEN);
        Redraw_Lines_In_Rect(Ball.old_x, Ball.old_y, Ball.w, Ball.h);
        Ball.old_x = Ball.x;
        Ball.old_y = Ball.y;
        display_fillRect(Ball.x, Ball.y, Ball.w, Ball.h, BROWN);
    }

    //Redraw QB
    if (qb.old_x != qb.x || qb.old_y != qb.y){

    display_fillRect(qb.old_x, qb.old_y, qb.w, qb.h, GREEN);
    Redraw_Lines_In_Rect(qb.old_x, qb.old_y, qb.w, qb.h);
    qb.old_x = qb.x;
    qb.old_y = qb.y;
    if(qb_run ==0 && game_state == QB_WBALL && animate_players){
        qb_run = 1;

    }
    else{
        qb_run = 0;
    }
    draw_player(qb.x, qb.y, qb_run);
    }

    //Redraw WR1
    if (game.play_start){
        if (WR_In_Endzone(&wr1)){
            Draw_Endzone();
        }
        else{
            display_fillRect(wr1.old_x, wr1.old_y, wr1.w, wr1.h, GREEN);
            Redraw_Lines_In_Rect(wr1.old_x, wr1.old_y, wr1.w, wr1.h);
        }
        wr1.old_x = wr1.x;
        wr1.old_y = wr1.y;
        if(wr1_run == 3 && (animate_players)){
            wr1_run = 2;

        }
        else{
            wr1_run = 3;
        }
        draw_player(wr1.x, wr1.y, wr1_run);
    }

    //Redraw WR2

    if (game.play_start){

    if (WR_In_Endzone(&wr2)){
        Draw_Endzone();
    }
    else{
        display_fillRect(wr2.old_x, wr2.old_y, wr2.w, wr2.h, GREEN);
        Redraw_Lines_In_Rect(wr2.old_x, wr2.old_y, wr2.w, wr2.h);
    }
    wr2.old_x = wr2.x;
    wr2.old_y = wr2.y;
    if(wr2_run == 3 && (animate_players)){
        wr2_run = 2;

    }
    else{
        wr2_run = 3;
    }
    draw_player(wr2.x, wr2.y, wr2_run);
    }

    //Redraw DB1
    if (game.play_start){

    display_fillRect(db1.old_x, db1.old_y, db1.w, db1.h, GREEN);
    Redraw_Lines_In_Rect(db1.old_x, db1.old_y, db1.w, db1.h);
    db1.old_x = db1.x;
    db1.old_y = db1.y;
    if(db1_run == 5 && (animate_players)){
        db1_run = 4;

    }
    else{
        db1_run = 5;
    }
    draw_player(db1.x, db1.y, db1_run);
    }


    //Redraw DB2
    if (game.play_start){

    display_fillRect(db2.old_x, db2.old_y, db2.w, db2.h, GREEN);
    Redraw_Lines_In_Rect(db2.old_x, db2.old_y, db2.w, db2.h);
    db2.old_x = db2.x;
    db2.old_y = db2.y;
    if(db2_run == 5 && (animate_players)){
        db2_run = 4;

    }
    else{
        db2_run = 5;
    }
    draw_player(db2.x, db2.y, db2_run);
    }



}


/********************************Periodic Threads***********************************/


/*******************************Aperiodic Threads***********************************/

void GPIOE_Handler() {

    //clear interrupt
    GPIOIntClear(GPIO_PORTE_BASE, BUTTONS_INT_PIN);

    //signal semaphore to read buttons from I2C expander
    G8RTOS_SignalSemaphore(&sem_PCA_buttons);

}

void GPIOD_Handler() {

    //clear interrupt
    GPIOIntClear(GPIO_PORTD_BASE, JOYSTICK_INT_PIN);

    //signal semaphore to read joystick button
    G8RTOS_SignalSemaphore(&sem_Joystick);
}

/*******************************Aperiodic Threads***********************************/






