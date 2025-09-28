/**
 * @file key_scan.h
 * @brief
 * °´¼üÖµ´æ·ÅÔÚkey_value±äÁ¿ÖÐ
 * °´¼üÉ¨ÃèÐèÒª´ò¿ªTimer1ºÍTimer1ÖÐ¶Ï
 * ÐèÒªÔÚTimer1_ISRº¯ÊýÖÐµ÷ÓÃkey_scan()º¯Êý
 * key_init();
 * Timer1_Init(TIMER1_DIV_8);
 * Timer1_start(10000,0);		//¶¨Ê±10ms
 */

#ifndef _KEY_SCAN_H_
#define _KEY_SCAN_H_

/******************************************************
 *                    Include files
 ******************************************************/
#include <stdio.h>
#include "string.h"
#include "omw_config.h"

/******************************************************
 *                      Macros
 ******************************************************/
//°´¼üÖ®¼äÄÜÎ»ÓÚµÄºê£¬1Îª¿ÉÒÔÎ»ÓÚ
#define CONFIG_KEY_SCAN_BITMAP_ENABLE   0
#define CONFIG_KEY_SCAN_SINGLE_ENABLE   1
//Ó²¼þIOµÄµçÆ½
#define CONFIG_KEY_STATE_IDLE    IO_HIGH
#define CONFIG_KEY_STATE_PRESS   IO_LOW

#define CONFIG_KEY_VALUE_IDLE   1
#define CONFIG_KEY_VALUE_PRESS   0

#if (CONFIG_KEY_SCAN_SINGLE_ENABLE == 0)
#define X0_OUT_L   (TRISC0=0,RC0=0)
#define X0_OUT_H   (TRISC0=0,RC0=1)
#define X0_IN      (TRISC0=1,WPUC0=1)
#define X0         RC0

#define X1_OUT_L   (TRISC1=0,RC1=0)
#define X1_OUT_H   (TRISC1=0,RC1=1)
#define X1_IN      (TRISC1=1,WPUC1=1)
#define X1         RC1

#define X2_OUT_L   (TRISC2=0,RC2=0)
#define X2_OUT_H   (TRISC2=0,RC2=1)
#define X2_IN      (TRISC2=1,WPUC2=1)
#define X2         RC2

#define Y3_IN      (TRISB2=1,WPUB2=1)
#define Y3_OUT_L   (TRISB2=0,RB2=0)
#define Y3_OUT_H   (TRISB2=0,RB2=1)
#define Y3         RB2

#define Y2_IN      (TRISB4=1,WPUB4=1)
#define Y2_OUT_L   (TRISB4=0,RB4=0)
#define Y2_OUT_H   (TRISB4=0,RB4=1)
#define Y2         RB4

#define Y1_IN      (TRISB6=1,WPUB6=1)
#define Y1_OUT_L   (TRISB6=0,RB6=0)
#define Y1_OUT_H   (TRISB6=0,RB6=1)
#define Y1         RB6

#define Y0_IN      (TRISB7=1,WPUB7=1)
#define Y0_OUT_L   (TRISB7=0,RB7=0)
#define Y0_OUT_H   (TRISB7=0,RB7=1)
#define Y0         RB7

#if CONFIG_KEY_SCAN_BITMAP_ENABLE
#define S_KEY_IDLE_VALUE   0x0000
#define KEY_NONE   0x0000
#define KEY_S1     0x0001
#define KEY_S3     0x0002
#define KEY_S2     0x0004
#define KEY_S4     0x0008
#define KEY_S5     0x0010
#define KEY_S6     0x0020
#define KEY_S7     0x0040
#define KEY_S8     0x0080
#define KEY_S9     0x0200
#define KEY_S10    0x0400
#define KEY_S11    0x0800
#define KEY_S12    0x0100
#else /* else of CONFIG_KEY_SCAN_BITMAP_ENABLE */
#define S_KEY_IDLE_VALUE   0x73
#define KEY_NONE   0x00
#define KEY_S1     0x11
#define KEY_S2     0x10
#define KEY_S3     0x12
#define KEY_S4     0x42
#define KEY_S5     0x41
#define KEY_S6     0x21
#define KEY_S7     0x22
#endif /* end of CONFIG_KEY_SCAN_BITMAP_ENABLE */

#else


// #define X0_OUT_L   (PAC.6=IO_DIR_OUTPUT,PA.6=IO_LOW)
// #define X0_OUT_H   (PAC.6=IO_DIR_OUTPUT,PA.6=IO_HIGH)
// #define X0_IN      (PAC.6=IO_DIR_INPUT,PAPH.6 = IO_PULLUP_ENABLE)
//#define X0             PA.6  //GPIO³õÊ¼»¯ÒÑ¾­ÉèÖÃÎªÊäÈëÉÏÀ­ÁË
// bit		LED		:	PA.0		//¶¨ÒåLEDµÆµÄÒý½Å
#endif /* end of (CONFIG_KEY_SCAN_SINGLE_ENABLE == 0) */

/******************************************************
 *                    Constants
 ******************************************************/

/******************************************************
 *                   Enumerations
 ******************************************************/

/******************************************************
 *                 Type Definitions
 ******************************************************/
#if 0
typedef struct
{
    //°´¼üÖµ
    uint16_t value;
    //°´¼üÖµ±ä»¯±êÖ¾
    uint16_t change_flg;
    //°´¼üÁ¬Ðø¼ÆÊý
    uint16_t pressed_cnt;
}key_scan_value_t;
#endif

enum
{
    KEY_IDLE = 0x00,
    KEY_LONG_PRESS,
    KEY_SHORT_PRESS
};


/******************************************************
 *                 Global Variables
 ******************************************************/

extern uint8_t g_key_scan_value_value;
extern uint8_t g_key_scan_value_value_change_flg;
extern uint16_t  g_key_scan_value_value_pressed_cnt;


//extern key_scan_value_t g_key_scan_value;

extern uint8_t g_key_is_pressed;

/******************************************************
 *             Function Declarations
 ******************************************************/

extern void key_init(void);
extern void key_scan(void);
extern void key_is_pressed(void);
extern void key_enter_sleep(void);

extern void key_exit_sleep(void);
extern void key_dump_scan_value(void);
#endif