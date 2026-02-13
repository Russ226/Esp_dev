#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "sdkconfig.h"
#include "nvs_flash.h"
#include "soc/rtc_cntl_reg.h"  

//{0x38,0x18,0x2b,0xb3,0xac,0x4c};
const unsigned char sendToAddr[] =  {0x38,0x18,0x2b,0xb3,0xac,0x4c};

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
    char *s = status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail";
    printf("message attempt to send was a %s\n", s);
}

void onRecvMessage(const uint8_t * mac, const uint8_t *incomingData, int len){
    int recvNum = -1;
    memcpy(&recvNum, incomingData, sizeof(recvNum));
    printf("bytes recieved : %d\n", len);
    
    printf("random number received : %d", recvNum);
    
}

void app_main(void)
{
    printf("starting\n");
    nvs_flash_init();
    wifi_init_config_t wifi_config = WIFI_INIT_CONFIG_DEFAULT();
    esp_now_peer_info_t peerInfo = {};

    if (esp_wifi_init(&wifi_config) != ESP_OK) {
        printf("Error initializing ESP-WIFI\n");
        return;
    }
    printf("wifi initialized\n");
    esp_wifi_set_mode(WIFI_MODE_STA);
    vTaskDelay(500 / portTICK_PERIOD_MS);
    uint32_t reg = READ_PERI_REG(RTC_CNTL_BROWN_OUT_REG);  
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);        
    if (esp_wifi_start() != ESP_OK){
        printf("Failed to start wifi\n");
        return;
    }
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, reg);
    vTaskDelay(500 / portTICK_PERIOD_MS);
    printf("wifi started\n");
    
    if (esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE) != ESP_OK) {
        printf("Error setting ESP-WIFI channel\n");
        return;
    }
    vTaskDelay(500 / portTICK_PERIOD_MS);
    printf("wifi channel set\n");
    if (esp_now_init() != ESP_OK) {
        printf("Error initializing ESP-NOW\n");
        return;
    }

    esp_now_register_send_cb((esp_now_send_cb_t)onDataSent);
    esp_now_register_recv_cb((esp_now_recv_cb_t)onRecvMessage);

    memcpy(peerInfo.peer_addr, sendToAddr, 6);
    peerInfo.channel = 1;  
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK){
        printf("Failed to add peer\n");
        return;
    }
    printf("peer added\n");
    srand(time(NULL));
    while (1) {
        int random_number_to_send = (rand() % 1000) + 1;
        printf("sending: %d\n", random_number_to_send);
        
        if(!esp_now_is_peer_exist(sendToAddr)){
            printf("peer not found\n");
        }else{
            esp_err_t result = esp_now_send(sendToAddr, (uint8_t *)&random_number_to_send, sizeof(int));
            if (result == ESP_OK) {
                printf("Sent with success\n");
            }
            else {
                 printf("Error sending the data (code %d)\n", result);
            }

        }

        vTaskDelay(30000 / portTICK_PERIOD_MS);
    }
}
