#pragma once
#include <Arduino.h>
#include <driver/i2s.h>
#include "config.h"
#include "logger.h"

class AudioCapture {
  public:
    bool begin() {
        // Driver config — INMP441 outputs I2S standard, mono, 16-bit.
        i2s_config_t cfg = {
            .mode                 = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
            .sample_rate          = config::SAMPLE_RATE_HZ,
            .bits_per_sample      = (i2s_bits_per_sample_t)config::I2S_SAMPLE_BITS,
            .channel_format       = I2S_CHANNEL_FMT_ONLY_LEFT,
            .communication_format = I2S_COMM_FORMAT_STAND_I2S,
            .intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1,
            .dma_buf_count        = 8,
            .dma_buf_len          = 256,
            .use_apll             = false,
            .tx_desc_auto_clear   = false,
            .fixed_mclk           = 0,
        };

        i2s_pin_config_t pins = {
            .bck_io_num   = config::I2S_MIC_BCLK,
            .ws_io_num    = config::I2S_MIC_LRC,
            .data_out_num = I2S_PIN_NO_CHANGE,
            .data_in_num  = config::I2S_MIC_DIN,
        };

        esp_err_t err = i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr);
        if (err != ESP_OK) {
            logger::logError(config::LOG_TAG, "i2s_driver_install failed: %d", err);
            return false;
        }
        err = i2s_set_pin(I2S_NUM_0, &pins);
        if (err != ESP_OK) {
            logger::logError(config::LOG_TAG, "i2s_set_pin failed: %d", err);
            i2s_driver_uninstall(I2S_NUM_0);
            return false;
        }
        i2s_zero_dma_buffer(I2S_NUM_0);
        logger::logInfo(config::LOG_TAG, "INMP441 ready on BCLK=%d LRC=%d DIN=%d",
                        config::I2S_MIC_BCLK, config::I2S_MIC_LRC, config::I2S_MIC_DIN);
        return true;
    }

    void end() {
        i2s_driver_uninstall(I2S_NUM_0);
    }

    size_t read(int16_t* buf, size_t samples, uint32_t timeout_ms = 100) {
        size_t bytes_read = 0;
        const esp_err_t err = i2s_read(
            I2S_NUM_0, buf, samples * sizeof(int16_t),
            &bytes_read, pdMS_TO_TICKS(timeout_ms));
        if (err != ESP_OK) {
            logger::logWarn(config::LOG_TAG, "i2s_read error: %d", err);
            return 0;
        }
        return bytes_read;
    }
};