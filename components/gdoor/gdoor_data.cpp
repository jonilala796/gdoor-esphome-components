/* 
 * This file is part of the GDoor distribution (https://github.com/gdoor-org).
 * Copyright (c) 2024 GDoor authors.
 * 
 * This program is free software: you can redistribute it and/or modify  
 * it under the terms of the GNU General Public License as published by  
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but 
 * WITHOUT ANY WARRANTY; without even the implied warranty of 
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU 
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License 
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#include "defines.h"
#include "gdoor_data.h"
#include "gdoor_utils.h"

static const char *lookup_hwtype(uint8_t code) {
    switch (code) {
        case 0xA0: return "OUTDOOR";
        case 0xA1: return "INDOOR";
        case 0xA2: return "INDOOR_RECEIVER";
        case 0xA3: return "CONTROLLER";
        case 0xA4: return "ACTUATOR";
        case 0xA5: return "GATEWAY_TK";
        case 0xA6: return "CHIME";
        case 0xA7: return "BUTTON_IF";
        case 0xA8: return "GATEWAY_IP";
        default:   return nullptr;
    }
}

static const char *lookup_action(uint8_t code) {
    switch (code) {
        case 0x42: return "BUTTON";
        case 0x41: return "BUTTON_LIGHT";
        case 0x31: return "DOOR_OPEN";
        case 0x28: return "VIDEO_REQUEST";
        case 0x21: return "AUDIO_REQUEST";
        case 0x20: return "AUDIO_VIDEO_END";
        case 0x13: return "BUTTON_FLOOR";
        case 0x12: return "CALL_INTERNAL";
        case 0x11: return "BUTTON_RING";
        case 0x0F: return "CTRL_DOOROPENER_ACK";
        case 0x08: return "CTRL_RESET";
        case 0x05: return "CTRL_DOORSTATION_ACK";
        case 0x04: return "CTRL_BUTTONS_TRAINING_START";
        case 0x03: return "CTRL_DOOROPENER_TRAINING_START";
        case 0x02: return "CTRL_DOOROPENER_TRAINING_STOP";
        case 0x01: return "CTRL_PROGRAMMING_START";
        case 0x00: return "CTRL_PROGRAMMING_STOP";
        default:   return nullptr;
    }
}

/**
 * Parse function, reading in the raw timer count values,
 * populating the GDOOR_DATA class elements.
 *
 * @param counts Array with pulse counts of bits
 * @param len Number of elements in array
 * @return true if parsing was successful
*/
bool GDOOR_DATA::parse(uint16_t *counts, uint16_t len) {
    uint8_t wordcounter = 0; //Current word index
    uint8_t current_pulsetrain_valid = 1; //If parity or crc fails, this is set to 0
    uint16_t bit_one_thres = 0; //Dynamic Bit 1/0 threshold, based on length of startpulse

    uint8_t is_startbit = 1; // Flag to indicate current bit is start bit to determine 1/0 threshold based on its width
    uint8_t bitindex = 0; //Current bit index inside current word, loops from 0 to 8 (9bits per word)

    bool success=false;

    for (uint8_t i=0; i<len; i++) {
        uint16_t cnt = counts[i];
        uint8_t bit = 0;
        this->raw[i] = cnt;

        // Filter out smaller pulses, just ignore them
        if (cnt < BIT_MIN_LEN) {
            continue;
        }

        // Check that first start bit is at least roughly in our expected range
        if(is_startbit && cnt < STARTBIT_MIN_LEN) {
            continue;
        }

        // First bit is start bit and we use it to determine
        // length of one bit and zero bit
        if (is_startbit) {
            bit_one_thres = cnt/BIT_ONE_DIV;
            is_startbit = 0;
        } else { //Normal bit

            // We start new receive word so preset the word with value 0
            if (bitindex == 0) {
                this->data[wordcounter] = 0;
            }

            //Detect zero or one bit value
            if (cnt < bit_one_thres) {
                bit = 1;
            }

            // Parity Bit
            if (bitindex == 8) {
                // Check if parity bit is as expected
                if (GDOOR_UTILS::parity_odd(this->data[wordcounter]) != bit) {
                    current_pulsetrain_valid = 0;
                }
                bitindex = 0;
                wordcounter = wordcounter + 1;
            } else { // Normal Bits from 0 to 7
                this->data[wordcounter] |= (uint8_t)(bit << bitindex);
                bitindex = bitindex + 1;
            }

        } //End normal bit
    } //End for

    if(wordcounter != 0) {
        //Check last word for crc value
        if (GDOOR_UTILS::crc(this->data, wordcounter-1) != this->data[wordcounter-1]) {
            current_pulsetrain_valid = 0;
        }
        this->len = wordcounter;
        this->valid = current_pulsetrain_valid;
        success = true;
    }
    return success;
}


/*
* Constructor for GDOOR_DATA_PROTOCOL,
* parses the bus data based on GDOOR_DATA,
* and stores a human readable form in its class elements.
*
* @param data GDOOR_DATA element, with parsed bus data.
* @param idle true: generate idle message
*/
GDOOR_DATA_PROTOCOL::GDOOR_DATA_PROTOCOL(GDOOR_DATA* data, bool idle) {
    if(idle) {
        this->type = "TYPE_GDOOR";
        this->action = "BUS_IDLE";
    } else {
        this->type = "TYPE_UNKNOWN";
        this->action = "ACTION_UNKNOWN";
    }
    this->raw = data;

    this->source[0] = 0x00;
    this->source[1] = 0x00;
    this->source[2] = 0x00;

    this->destination[0] = 0x00;
    this->destination[1] = 0x00;
    this->destination[2] = 0x00;

    this->parameters[0] = 0x00;
    this->parameters[1] = 0x00;

    if(data != NULL && data->valid && data->len >= 9) {
        const char *hw = lookup_hwtype(data->data[8]);
        if (hw != nullptr) {
            this->type = hw;
        }
        const char *act = lookup_action(data->data[2]);
        if (act != nullptr) {
            this->action = act;
        }

        this->parameters[0] = data->data[6];
        this->parameters[1] = data->data[7];

        this->source[0] = data->data[3];
        this->source[1] = data->data[4];
        this->source[2] = data->data[5];

        if(data->len >= 12) {
            this->destination[0] = data->data[9];
            this->destination[1] = data->data[10];
            this->destination[2] = data->data[11];
        }
    }
}