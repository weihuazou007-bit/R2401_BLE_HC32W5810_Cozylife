/******************************************************
 *                    Include files
 ******************************************************/

#include <stdio.h>
#include "string.h"
#include "jc_key.h"
#include "omw_gpio.h"
#include "t1001_gpio.h"
#include "omw_config.h"

/******************************************************
 *                      Macros
 ******************************************************/

/******************************************************
 *                    Constants
 ******************************************************/

/******************************************************
 *                   Enumerations
 ******************************************************/

/******************************************************
 *                 Type Definitions
 ******************************************************/

/******************************************************
 *                    Structures
 ******************************************************/

/******************************************************
 *           External Variable Declarations
 ******************************************************/

/******************************************************
 *           External Function Declarations
 ******************************************************/

/******************************************************
 *                 Global Variables
 ******************************************************/
 //key_scan_value_t g_key_scan_value;
uint8_t g_key_is_pressed;

uint8_t g_key_scan_value_value;
uint8_t g_key_scan_value_value_change_flg;
uint16_t  g_key_scan_value_value_pressed_cnt;
/******************************************************
 *                 Static Variables
 ******************************************************/
  uint8_t s_last_key_value_temp;
/******************************************************
 *              Static Function Declarations
 ******************************************************/

/******************************************************
 *              Static Function Definitions
 ******************************************************/
#if CONFIG_KEY_SCAN_BITMAP_ENABLE
static uint16_t s_key_scan_get_bitmap_value(void)
{
    uint16_t key_value;
    Y0_IN;
    Y1_IN;
    Y2_IN;
    Y3_IN;
    X0_OUT_L;
    X1_IN;
    X2_IN;
    key_value = KEY_NONE;
    if (Y0 == IO_LOW)
    {
        key_value |= KEY_S1;
    }
    if (Y1 == IO_LOW)
    {
        key_value |= KEY_S3;
    }
    if (Y2 == IO_LOW)
    {
        key_value |= KEY_S2;
    }
    if (Y3 == IO_LOW)
    {
        key_value |= KEY_S4;
    }

    Y0_IN;
    Y1_IN;
    Y2_IN;
    Y3_IN;
    X0_IN;
    X1_OUT_L;
    X2_IN;
    if (Y0 == IO_LOW)
    {
        key_value |= KEY_S5;
    }
    if (Y1 == IO_LOW)
    {
        key_value |= KEY_S6;
    }
    if (Y2 == IO_LOW)
    {
        key_value |= KEY_S7;
    }
    if (Y3 == IO_LOW)
    {
        key_value |= KEY_S8;
    }
    Y0_IN;
    Y1_IN;
    Y2_IN;
    Y3_IN;
    X0_IN;
    X1_IN;
    X2_OUT_L;
    if (Y0 == IO_LOW)
    {
        key_value |= KEY_S12;
    }
    if (Y1 == IO_LOW)
    {
        key_value |= KEY_S9;
    }
    if (Y2 == IO_LOW)
    {
        key_value |= KEY_S10;
    }
    if (Y3 == IO_LOW)
    {
        key_value |= KEY_S11;
    }
#if APP_CONFIG_UART_DEBUG_ENABLE
    if(key_value != KEY_NONE || g_key_scan_value_value_change_flg != KEY_NONE )
    {
        key_dump_scan_value();
    }
#endif
    return key_value;
}
#endif /* end of CONFIG_KEY_SCAN_BITMAP_ENABLE */
/******************************************************
 *               Function Definitions
 ******************************************************/
#if CONFIG_KEY_SCAN_BITMAP_ENABLE
void key_scan(void)
{
    static uint16_t key_unstable_flag;
    static uint16_t s_last_key_value_temp;
    uint16_t key_value_temp;

    key_value_temp = s_key_scan_get_bitmap_value();
    // ??????IDLE¡Á????????¨¬?¨°
    key_value_temp = key_value_temp ^ S_KEY_IDLE_VALUE;

    // ????????????¡¤????¡§???????????¡§?????¡À????????Value???¨¹????¡ã??¨¹????
    key_unstable_flag = key_value_temp ^ s_last_key_value_temp;
    if (key_unstable_flag != 0)
    {
        g_key_scan_value_value = s_last_key_value_temp;
    }
    else
    {
        g_key_scan_value_value = key_value_temp;
    }

    // ?¨¹??¡ã??¨¹¡À???¡À¨º????
    g_key_scan_value_value_change_flg = s_last_key_value_temp ^ key_value_temp;
    last_key_value_temp = key_value_temp;

    // ?¨¹??¡ã??¨¹??¡ã??????¡Â
    if (((g_key_scan_value_value_change_flg == 0x0000)
         ||(g_key_scan_value_value == g_key_scan_value_value_change_flg) )
         && (g_key_scan_value_value != 0x0000))
    {
        g_key_scan_value_value_pressed_cnt++;
    }
    else
    {
        g_key_scan_value_value_pressed_cnt = 0;
    }
}
#else /* else of CONFIG_KEY_SCAN_BITMAP_ENABLE */
#if CONFIG_KEY_SCAN_SINGLE_ENABLE // ¡À????????????????¨®¡ã??¨¹
void key_scan(void)
{
    uint8_t key_unstable_flag;
    uint8_t key_scan_temp;
    uint8_t key_value_temp;

	// X0_IN
    //PAC.6=IO_DIR_INPUT; PAPH.6 = IO_PULLUP_ENABLE;
    //????????????????????key_scan_temp
    if (omw_gpio_read_input_data(OMW_GPIO_PIN19) == CONFIG_KEY_STATE_IDLE)
	{
		key_value_temp = CONFIG_KEY_VALUE_IDLE; //¡ã??¨¹??¡ã???
	}
	else
	{
		key_value_temp = CONFIG_KEY_VALUE_PRESS;//¡ã??¨¹¡ã???
	}

    // key_value_temp = key_scan_temp;

    // ??????IDLE¡Á????????¨¬?¨°??
    // key_value_temp = key_value_temp ^ CONFIG_KEY_STATE_IDLE;//??¡¤?????????¡ã?????1????????0

    // ????????????¡¤????¡§???????????¡§?????¡À????????Value??
    key_unstable_flag = key_value_temp ^ s_last_key_value_temp;//??¡ã??¨¹¡ã???
    if (key_unstable_flag != 0)//????????¡ã??¨¹???????¨´??????¡ã??¨¹????????????¡ã??¨¹??
    {
        g_key_scan_value_value = s_last_key_value_temp;
    }
    else
    {
        g_key_scan_value_value = key_value_temp;
    }

    // ?¨¹??¡ã??¨¹¡À???¡À¨º????,??????¡ã??¨¹???¨¬?¨°?¡À?¡ã¡ã??¨¹???????????¨´¡À¨º??????0???????????¨´??1??
    g_key_scan_value_value_change_flg = s_last_key_value_temp ^ key_value_temp;
    //???¡À?¡ã¡ã??¨¹??????????????¡ã??¨¹??¡À?????
    s_last_key_value_temp = key_value_temp;

    // ?¨¹??¡ã??¨¹??¡ã??????¡Â??¡ã??¨¹???????¨´¡ã??¨¹???????¨¢?¨¦???????¨´?????¡À¡ã?¡Á???¡¤?cnt???¨¢???¡À??
    if ((g_key_scan_value_value_change_flg == 0x0000) && (g_key_scan_value_value != CONFIG_KEY_VALUE_IDLE))
    {
        g_key_scan_value_value_pressed_cnt++;
    }
    else
    {
        g_key_scan_value_value_pressed_cnt = 0;
    }



}
#else /* else of CONFIG_KEY_SCAN_BITMAP_ENABLE */
void key_scan(void)
{
    static uint8_t key_unstable_flag;
    static uint8_t s_last_key_value_temp;
    uint8_t key_scan_temp;
    uint8_t key_value_temp;

    // ???¡§?¨¨??¡Á?????¡À???????????
    Y0_OUT_L; Y1_OUT_L;
    X0_IN; X1_IN; X2_IN;
    key_scan_temp = X0 | X1 << 1 | X2<<2;
    key_value_temp = (key_scan_temp << 4);

    // ???¡§?¨¨??¡Á?????¡À???????????
    X0_OUT_L; X1_OUT_L; X2_OUT_L;
    Y0_IN; Y1_IN;
    key_scan_temp = Y0 | Y1 << 1 | 0<<2;
    key_value_temp = key_value_temp | key_scan_temp;

    // ??????IDLE¡Á????????¨¬?¨°
    key_value_temp = key_value_temp ^ S_KEY_IDLE_VALUE;

    // ????????????¡¤????¡§???????????¡§?????¡À????????Value???¨¹????¡ã??¨¹????
    key_unstable_flag = key_value_temp ^ s_last_key_value_temp;
    if (key_unstable_flag != 0)
    {
        g_key_scan_value_value = s_last_key_value_temp;
    }
    else
    {
        g_key_scan_value_value = key_value_temp;
    }

    // ?¨¹??¡ã??¨¹¡À???¡À¨º????
    g_key_scan_value_value_change_flg = s_last_key_value_temp ^ key_value_temp;
    last_key_value_temp = key_value_temp;

    // ?¨¹??¡ã??¨¹??¡ã??????¡Â
    if ((g_key_scan_value_value_change_flg == 0x00) && (g_key_scan_value_value != 0x00))
    {
        g_key_scan_value_value_pressed_cnt++;
    }
    else
    {
        g_key_scan_value_value_pressed_cnt = 0;
    }
}
#endif /* end of CONFIG_KEY_SCAN_BITMAP_ENABLE */

#endif /* end of CONFIG_KEY_SCAN_BITMAP_ENABLE */

void key_is_pressed(void)
{
    if((g_key_scan_value_value != CONFIG_KEY_VALUE_IDLE) || (g_key_scan_value_value_change_flg != 0x00))
    {
        g_key_is_pressed = TRUE;

    }
    else
    {
        g_key_is_pressed = FALSE;
    }


}


//void key_enter_sleep(void)
//{
//$       X0          in,pull //?¡§????????????
//    // pbder.6 = IO_HIGH;//???¨´?¨¨???????¡Â????????????IO????
//    // RB7, RB6?? RB4, RB2
//    // TODO: ?¨°????????IO????????
//    // PORTB_INT_Init(0xD4);
//}

//void key_exit_sleep(void)
//{
//$       X0          in,pull //?¡§????????????
//    // pbder.6 = IO_LOW;//???¨´?¨¨???????¡Â????????
//    // TODO: ??¡À???????IO????????
//    // PORTB_INT_Disable(0xFF);
//}

/************************************************
*¡ã??¨¹??????
*PAN2416?¡§??????PORTB??¡Á?¡ã??¨¹
*************************************************/
//void key_init(void)
//{
//    //OPTION_REG &= ~0x80; //RBPU=0, ??????WPUB?????¡Â????
//    //ANSELH = 0x00;       //PORTB???¨¨??????¡Á???
//    //PORTB_INT_Disable(0xFF);
//    g_key_scan_value_value_pressed_cnt = 0;
//    g_key_scan_value_value = CONFIG_KEY_VALUE_IDLE;
//    g_key_scan_value_value_change_flg = 0;
//    s_last_key_value_temp = CONFIG_KEY_VALUE_IDLE;
//
//}

#if 0 //APP_CONFIG_UART_DEBUG_ENABLE
void key_dump_scan_value(void)
{

    jc_uart_send_string("Key:");
    jc_uart_send_hex(g_key_scan_value_value >> 8);
    jc_uart_send_hex(g_key_scan_value_value&0xFF);
    jc_uart_send_string(" ");
    jc_uart_send_hex(g_key_scan_value_value_change_flg >> 8);
    jc_uart_send_hex(g_key_scan_value_value_change_flg & 0xFF);
    jc_uart_send_string(" ");
    jc_uart_send_intstring(g_key_scan_value_value_pressed_cnt);
    jc_uart_send_string("\r\n");

}
#endif