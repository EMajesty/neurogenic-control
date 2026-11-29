/* Production binary CDC descriptors. Based on TinyUSB's MIT-licensed examples. */
#include "pico/unique_id.h"
#include "tusb.h"
#include <string.h>

enum { ITF_CDC=0, ITF_CDC_DATA, ITF_COUNT };
enum { STR_LANG=0, STR_MANUFACTURER, STR_PRODUCT, STR_SERIAL, STR_INTERFACE };
/* 0xCAFE is TinyUSB's development VID. This prototype PID is stable for the
 * reference-controller build but is not a globally assigned commercial ID. */
static tusb_desc_device_t const device={
 sizeof(tusb_desc_device_t),TUSB_DESC_DEVICE,0x0200,TUSB_CLASS_MISC,
 MISC_SUBCLASS_COMMON,MISC_PROTOCOL_IAD,CFG_TUD_ENDPOINT0_SIZE,
 0xcafe,0x4011,0x0100,STR_MANUFACTURER,STR_PRODUCT,STR_SERIAL,1};
uint8_t const*tud_descriptor_device_cb(void){return (uint8_t const*)&device;}
#define CONFIG_LEN (TUD_CONFIG_DESC_LEN+TUD_CDC_DESC_LEN)
static uint8_t const configuration[]={
 TUD_CONFIG_DESCRIPTOR(1,ITF_COUNT,0,CONFIG_LEN,0,100),
 TUD_CDC_DESCRIPTOR(ITF_CDC,STR_INTERFACE,0x81,8,0x02,0x82,64)};
uint8_t const*tud_descriptor_configuration_cb(uint8_t index){(void)index;return configuration;}
static char const*strings[]={"","NEUROGENIC","Reference Controller V2 (Production)","","Binary protocol 1.3/1.4"};
static uint16_t descriptor[33];
uint16_t const*tud_descriptor_string_cb(uint8_t index,uint16_t langid){
 (void)langid;uint8_t count=0;if(index==STR_LANG){descriptor[1]=0x0409;count=1;}
 else {char serial[2*PICO_UNIQUE_BOARD_ID_SIZE_BYTES+1]={0};char const*source=0;if(index==STR_SERIAL){pico_get_unique_board_id_string(serial,sizeof(serial));source=serial;}else if(index<sizeof(strings)/sizeof(strings[0]))source=strings[index];if(!source)return 0;count=(uint8_t)strlen(source);if(count>31)count=31;for(uint8_t i=0;i<count;++i)descriptor[1+i]=(uint8_t)source[i];}
 descriptor[0]=(uint16_t)((TUSB_DESC_STRING<<8)|(2*count+2));return descriptor;
}
