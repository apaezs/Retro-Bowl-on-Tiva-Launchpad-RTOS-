// threads.h
// Date Created: 2023-07-26
// Date Updated: 2023-07-26
// Threads

#ifndef THREADS_H_
#define THREADS_H_

/************************************Includes***************************************/

#include "./G8RTOS/G8RTOS_Semaphores.h"

#define JOYSTICK_FIFO 0
#define BALL_FIFO 1
#define BUTTON_FIFO 2

/************************************Includes***************************************/

/***********************************Semaphores**************************************/


extern semaphore_t sem_UART;
extern semaphore_t sem_I2CA;
extern semaphore_t sem_SPI;
extern semaphore_t sem_PCA_buttons;
extern semaphore_t sem_Joystick;
extern semaphore_t sem_Thread;
extern semaphore_t sem_Database;
extern semaphore_t sem_buttonFIFO;

extern semaphore_t* ref_UART;
extern semaphore_t* ref_I2CA;
extern semaphore_t* ref_SPI;
extern semaphore_t* ref_PCA_buttons;
extern semaphore_t* ref_Joystick;
extern semaphore_t* ref_Thread;
extern semaphore_t* ref_Database;
extern semaphore_t* ref_buttonFIFO;
/**********************************************************************************/

extern volatile int16_t button1;
extern volatile int16_t button2;


/***********************************Semaphores**************************************/


/********************************Thread Functions***********************************/

void Idle_Thread(void);
void Sound_Thread(void);
void Read_Buttons(void);
void Read_JoystickPress(void);


void Field_Thread(void);

void QB_Thread(void);
void WR_Thread(void);
void DB_Thread(void);

void Ball_Thread(void);
void UI_Thread(void);


void Home_Screen_Thread(void);
void Passing_Thread(void);

void Start_Screen_Thread(void);
void Ready_Receive_Thread(void);
void Play_Select_Thread(void);
void Redraw_Thread(void);
void Tackle_Thread(void);
void Fourth_Down_Thread(void);
void Fail4_Thread(void);
void Incomplete_Thread(void);
void Game_End_Thread(void);

void User_Team_Kicking_Thread(void);
void User_Kick_Thread(void);
void Game_End_Thread(void);
void Game_End2_Thread(void);



/********************************Aperiodic Threads***********************************/
void GPIOE_Handler(void);
void GPIOD_Handler(void);


/********************************Periodic Threads***********************************/
void Draw_Screen(void);
void Get_Joystick(void);



void Read_Buttons(void);




/********************************Thread Functions***********************************/


#endif /* THREADS_H_ */

