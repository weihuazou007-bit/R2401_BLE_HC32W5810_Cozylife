
#include "t1001.h"

#include "omw_dbg.h"
#include "omw_gpio.h"
#include "Inital.h"
#include "omw_flash.h"
#include <stdio.h>
#include "string.h"
#include "jc_key.h"
#include "omw_wdt.h"
#include "t100x_hal_2g4.h"

//only for demo
#define SLEEP_ELAPSE 0xFFFFFFFF   //ms

void RF_2G4_PrepareStart(void);
void RF_2G4_UpdateDesc_TxPkt(void);
void RF_2G4_UpdateDesc_RxPkt(void);

extern omw_2g4_param_t rf_2g4_mgr;

uint8_t num_timer1,num_timer2;
uint32_t Key_1,Key_2,Key_3,Key_4;
uint8_t TX_FLG;
uint8_t Key_success_FLG;
uint8_t Key_status,Sleep_flg;
uint8_t R_LED_TIME;

uint8_t g_app_key_value;
uint8_t g_app_seq;
uint8_t g_app_longpress_flag;
uint8_t g_app_param_wifi;
uint8_t g_app_param_ble;
uint8_t g_app_send_count;
uint8_t omw_device_addr[6];

#define G_APP_SEND_COUNTS        80   //发包次数
#define G_APP_PARAM_WIFI_MATCH_CMD  0XDD
#define G_APP_PARAM_WIFI_TOGGLE_CMD  0XF0
#define G_APP_PARAM_BLE_MATCH_CMD  0XBB
#define G_APP_PARAM_BLE_TOGGLE_CMD  0XC2

uint8_t g_app_key_is_new_key_pressed;
#ifdef OMW_WDT
#define WDT_FEED_THRESHOLD_VALUE    500       // ms
#define WDT_FEED_TIME               500     // ms
#endif
   //滚码处理
#define ROLLING_CODE_ADDR 0x1F803F10
uint8_t Tx_Rolling_Code[8] = {0};
void Get_Rolling_Code(void)
{
    uint8_t sRolling_Code[8] = {0};
    uint32_t sRolling_sum = REG_RD(ROLLING_CODE_ADDR);
    sRolling_Code[0] = (sRolling_sum >> 0);
    sRolling_Code[1] = (sRolling_sum >> 8);
    sRolling_Code[2] = (sRolling_sum >> 16);
    sRolling_Code[3] = (sRolling_sum >> 24);
    sRolling_sum = REG_RD(ROLLING_CODE_ADDR + 4);
    sRolling_Code[4] = (sRolling_sum >> 0);
    sRolling_Code[5] = (sRolling_sum >> 8);
    sRolling_Code[6] = (sRolling_sum >> 16);
    sRolling_Code[7] = (sRolling_sum >> 24);

    memcpy(Tx_Rolling_Code, sRolling_Code, 8);
}

//only for demo
uint8_t tx_ble_adv_data_buf[] = {
    //BLE ADV HDR
    0x42, 0x12,   //ADV TYPE, RFU, TX/RX ADDR, LEN = 6(DEVICE ADDR) + PAYLOAD LEN
    0x66, 0x55, 0x44, 0x33, 0x22, 0x11,  //DEVICE ADDR

    //PAYLOAD
    0x02, 0x01, 0x06, 0x06, 0xAA, 0x78, 0x9F, 0x04, 0x43, 0x08,0xaa,0xbb,
};

//only for demo
#define RX_DATA_LEN  (sizeof(tx_ble_adv_data_buf))
#define MAX_RX_DATA_BUF_LEN  8
uint32_t rx_ble_adv_data_buf[MAX_RX_DATA_BUF_LEN];

int  sync_cnts, crc_ok_cnts;
//if need to call when not wakeup fully, MUST put omw_svc_rx_end into RAM， and DO NOT CALL functions at FLASH SECTION
//otherwise, can put into FLASH(del __RAM_CODE_SECTION)
//when sync ok, this callback will be called
//OP: will call one time per-rxok
__RAM_CODE_SECTION
void omw_svc_24g_sync_end()
{
    sync_cnts++;
}

//if need to call when not wakeup fully, MUST put omw_svc_rx_end into RAM， and DO NOT CALL functions at FLASH SECTION
//otherwise, can put into FLASH(del __RAM_CODE_SECTION)
__RAM_CODE_SECTION
void omw_svc_24g_rx_end(uint8_t is_crc_err)
{
    //TODO: your code start
    if (!is_crc_err)
    {//data is rcved into rx_ble_adv_data_buf
        //only for demo, if call omw_svc_24g_rx_end when not wakeup fully, should not call printf(@flash)
        crc_ok_cnts++;
    }
    //TODO: your code end
}

__RAM_CODE_SECTION
void omw_svc_24g_tx_end()
{
    //TODO: Custom code after TX, should NOT place huge codes here
}

//wkup_type: 0 timeout,  != 0 GPIO trigger, mask
//reture: 0 goto sleep again, 1 fully wake-up
//DO NOT CALL omw_sleep_goto_sleep in omw_sleep_wkup_worker
//DO NOT CALL omw_sleep_goto_sleep in omw_sleep_wkup_worker
//DO NOT CALL omw_sleep_goto_sleep in omw_sleep_wkup_worker
__RAM_CODE_SECTION
uint8_t omw_sleep_wkup_worker(uint32_t wkup_type)
{
    if (wkup_type)  return 1;  //wakeup fully

    return 0; //not wakeup fully
}

void led_on(void)
{
	omw_gpio_set_output(OMW_GPIO_PIN20, HIGH); // LED亮
}

void led_off(void)
{
	omw_gpio_set_output(OMW_GPIO_PIN20, LOW); // LED亮
}
void led_toggle(void)
{
	omw_gpio_set_output(OMW_GPIO_PIN20, TOGGLE); // LED取反显示
}

void tx_packet(void)//三个广播信道各发一个包
{
	omw_svc_2g4_tx_data((uint8_t *)tx_ble_adv_data_buf, sizeof(tx_ble_adv_data_buf), 38, 37);
	while (rf_2g4_mgr.status_WTR == 1)
	{
		__WFI();
	}

	omw_svc_2g4_tx_data((uint8_t *)tx_ble_adv_data_buf, sizeof(tx_ble_adv_data_buf), 62, 38);
	while (rf_2g4_mgr.status_WTR == 1)
	{
		__WFI();
	}

	omw_svc_2g4_tx_data((uint8_t *)tx_ble_adv_data_buf, sizeof(tx_ble_adv_data_buf), 116, 39);
	while (rf_2g4_mgr.status_WTR == 1)
	{
		__WFI();
	}
}

void pn298_ble_tx_demo1(void)
{
	// MAC_ADDR=ROLLING_CODE
	tx_ble_adv_data_buf[2] = Tx_Rolling_Code[5];
	tx_ble_adv_data_buf[3] = Tx_Rolling_Code[4];
	tx_ble_adv_data_buf[4] = Tx_Rolling_Code[3];
	tx_ble_adv_data_buf[5] = Tx_Rolling_Code[2];
	tx_ble_adv_data_buf[6] = Tx_Rolling_Code[1];
	tx_ble_adv_data_buf[7] = Tx_Rolling_Code[0];

	tx_ble_adv_data_buf[8] = 0x0B;
	tx_ble_adv_data_buf[9] = 0xFF;
	tx_ble_adv_data_buf[10] = 0x07;
	tx_ble_adv_data_buf[11] = 0x66;
	tx_ble_adv_data_buf[12] = 0x01;
	tx_ble_adv_data_buf[13] = 0xFF;
	// 滚码id
	tx_ble_adv_data_buf[14] = Tx_Rolling_Code[1];
	tx_ble_adv_data_buf[15] = Tx_Rolling_Code[0];

	tx_ble_adv_data_buf[16] = 0xFF;				// 分组号，默认0xFF
	tx_ble_adv_data_buf[17] = g_app_seq;		// 包次序号，每发一次自增
	tx_ble_adv_data_buf[18] = 0x01;				// 控制指令
	tx_ble_adv_data_buf[19] = g_app_param_wifi; // 开灯指令
	tx_packet();								// 发包
}

void app_rf_send_match_id(void)
{
	g_app_send_count = G_APP_SEND_COUNTS;
	g_app_param_wifi = G_APP_PARAM_WIFI_MATCH_CMD; // 0xDD
	g_app_param_ble = G_APP_PARAM_BLE_MATCH_CMD;   // 0xBB
	// .WDRESET;
	while (g_app_send_count--)
	{
		omw_wdt_feed(WDT_FEED_TIME); // 喂狗
		// pn298_ble_tx_demo();//蓝牙协议
		pn298_ble_tx_demo1(); // WiFi协议
							  //.delay 10000; //5ms延时
	}
}

#define APP_KEY_STATE_UNKOWN   0
#define APP_KEY_STATE_IDLE     1

uint8_t g_app_key_state;
void app_key_is_new_key_pressed(void)
{
	if (g_app_key_state == APP_KEY_STATE_UNKOWN)
		g_app_key_is_new_key_pressed = FALSE;
	{
		if (omw_gpio_read_input_data(OMW_GPIO_PIN19) == CONFIG_KEY_STATE_IDLE)
		{
			g_app_key_state = APP_KEY_STATE_IDLE;
		}
	}
	if (g_app_key_state == APP_KEY_STATE_IDLE)
	{
		if (omw_gpio_read_input_data(OMW_GPIO_PIN19) == CONFIG_KEY_STATE_PRESS)
		{
			g_app_key_is_new_key_pressed = TRUE;
		}
	}
}

void app_rf_send_toggle(void)
{
	g_app_send_count = G_APP_SEND_COUNTS;
	g_app_param_ble = G_APP_PARAM_BLE_TOGGLE_CMD;	// 0xC2
	g_app_param_wifi = G_APP_PARAM_WIFI_TOGGLE_CMD; // 0xF0
	// .WDRESET;
	g_app_key_is_new_key_pressed = FALSE;
	g_app_key_state = APP_KEY_STATE_UNKOWN;
	while (g_app_send_count--)
	{
		omw_wdt_feed(WDT_FEED_TIME); // 喂狗
		// pn298_ble_tx_demo();//蓝牙协议
		pn298_ble_tx_demo1(); // WiFi协议
							  //.delay 10000; //5ms延时

		app_key_is_new_key_pressed();
		if (g_app_key_is_new_key_pressed == TRUE)
		{
			g_app_send_count = 0;
			// break;
		}
	}
}

void app_key_process(void)
{
	if (g_app_key_value == KEY_LONG_PRESS)
	{
		led_on(); // 添加LED熄灭
		app_rf_send_match_id();
		led_off(); // 添加LED熄灭
	}
	else if (g_app_key_value == KEY_SHORT_PRESS)
	{
		led_on(); // 添加LED熄灭
		app_rf_send_toggle();
		led_off(); // 添加LED熄灭
	}
}

int main(void)
{
	omw_dbg_init();
	omw_rf_init();
	omw_2g4_param_t tmp_rf_cfg = {
        .channel = 38,
        .phy_mode = RF_RATE_1M,  //2M: RF_RATE_2M
        .preamble_len = 1, //2M: 2
        .access_code = { 0xD6, 0xBE, 0x89, 0x8E },
        .access_len = 4,

        .white_en = 0,
        .white_init = 37,

        .crc_en = 1,
        .crc_len = 3,
        .crc_init = 0x555555,
        .crc_poly = 0x100065b,

       //only for demo
        .rx_timeout = 0x5000,
        .fifo_len   = RX_DATA_LEN,
		
    };
	/**BLE广播信道为37，38，39
	 *对应的channel为38，62，116
	  以tx_data为例：omw_svc_2g4_tx_data()**/
    omw_svc_2g4_init(&tmp_rf_cfg);

    omw_rf_set_tx_power(10);   // 0 dbm, int: -25 ~ 12

    RF_2G4_PrepareStart();
    RF_2G4_UpdateDesc_TxPkt();
    RF_2G4_UpdateDesc_RxPkt();

    //RETENTION RAM CFG: 0x7A=16KB,  0x3A=8KB,  0x1A=4KB
    AON_CTRL->AON_CTRL0 = 0x7A;

    omw_svc_2g4_en_whiten_tx(1);
    omw_svc_2g4_en_whiten_rx(1);

	hc_gpio_init();
	hc_Timer_init();
    //set sleep len and goto sleep
    omw_sleep_set_sleep_len(SLEEP_ELAPSE);
	omw_svc_2g4_set_idle(); // 2.4G进入idle模式
	omw_wdt_en(ENABLE);
	while (1)
	{
		omw_wdt_feed(WDT_FEED_TIME); //喂狗
        //TODO: do your bussiness		
//		KEY_statusswitch();
		omw_timer_it_en(TIMER0, ENABLE);
#if 1
		if (Key_status) // 中断每10ms清除一次，作为按键消抖
		{
			Key_status = 0;
			// led_toggle();//测试定时时长为10ms
			g_app_key_value = KEY_IDLE;
			key_scan();

			key_is_pressed();
			if (g_key_is_pressed == TRUE) // 有按键按下
			{
				// led_off(); 
				// 检测到长按时，持续发包
				if (g_key_scan_value_value_pressed_cnt >= 200) // 2S 算长按
				{
					if (g_key_scan_value_value_pressed_cnt == 200)
					{
						g_app_seq++;
						g_app_longpress_flag = 1;
					}
					g_app_key_value = KEY_LONG_PRESS;
				}
				else // 不是长按时，松手时发包
				{
					// 检测到松手
					if ((g_key_scan_value_value != CONFIG_KEY_VALUE_IDLE) && (g_key_scan_value_value_change_flg == 1))
					{
						if (g_app_longpress_flag == 1)
						{
							g_app_longpress_flag = 0;
						}
						else
						{
							g_app_seq++;
							g_app_key_value = KEY_SHORT_PRESS;
						}
					}
				}
				app_key_process();
			}
			else // 无按键按下
			{
				//               app_enter_sleep();
				omw_sleep_goto_sleep();
				omw_svc_2g4_set_idle(); // 2.4G进入idle模式
			}
		}
#else
		if(TX_FLG)//按键按下标志位
		{
			TX_FLG = 0;
			omw_gpio_set_output(OMW_GPIO_PIN20,HIGH);//LED亮
			omw_svc_2g4_tx_data((uint8_t*)tx_ble_adv_data_buf, sizeof(tx_ble_adv_data_buf), 38, 37);
			while(rf_2g4_mgr.status_WTR == 1){
				__WFI();
			}
			
			omw_svc_2g4_tx_data((uint8_t*)tx_ble_adv_data_buf, sizeof(tx_ble_adv_data_buf), 62, 38);
			while(rf_2g4_mgr.status_WTR == 1){
				__WFI();
			}
			
			omw_svc_2g4_tx_data((uint8_t*)tx_ble_adv_data_buf, sizeof(tx_ble_adv_data_buf), 116, 39);
			while(rf_2g4_mgr.status_WTR == 1){
				__WFI();
			}
			//以上为三个广播信道一起发送的示例，跳频操作需要修改tx_data第三个参数与第四参数
			//第三参数->"t100x_hal_2g4.h"。第四参数0-39对应BLE的40个信道，40-63供2.4G私有协议使用，收发需要一致
			
			Sleep_flg = 0;
			num_timer2 = 0;
		}
#endif
#if 0
        // omw_svc_2g4_rx_data((uint8_t*)rx_ble_adv_data_buf, RX_DATA_LEN, 38, 37);
		while(rf_2g4_mgr.status_WTR == 1) {
            __WFI();
        }
		if(rx_ble_adv_data_buf[3] == 0x049F78AA)
		{
			R_LED_TIME = 0;
			omw_gpio_set_output(OMW_GPIO_PIN20,LOW);//led标志
		}
		else
		{
			R_LED_TIME++;
			if(R_LED_TIME>20)
			{
				R_LED_TIME = 0;
				omw_gpio_set_output(OMW_GPIO_PIN20,HIGH);//led标志
			}
		}
#endif//收发一体，改代码主要是等待发送完毕后切换为接收模式并判断接收数据进行led指示
		// if(Sleep_flg == 1)
		// {
		// 	Sleep_flg = 0;
		// 	KEY_off_status();
		// 	if(Key_success_FLG==1)
		// 	{
		// 		omw_sleep_goto_sleep();
		// 		omw_svc_2g4_set_idle();	//2.4G进入idle模式
		// 	}
		// }
		
    }
}
