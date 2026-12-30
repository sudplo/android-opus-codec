//
// Created by Loboda Alexey on 22.05.2020.
//

#include "SamplesConverter.h"

std::vector<uint8_t> SamplesConverter::convert(const std::vector<short> &shorts) {
    std::vector<uint8_t> result(shorts.size() * 2);
    for (size_t i = 0; i < shorts.size(); ++i) {
        result[2 * i] = (uint8_t) (shorts[i] & 0xFF);
        result[2 * i + 1] = (uint8_t) ((shorts[i] >> 8) & 0xFF);
    }
    return result;
}

std::vector<short> SamplesConverter::convert(const std::vector<uint8_t> &bytes) {
    std::vector<short> result((bytes.size() + 1) / 2);
    for (size_t i = 0; i < result.size(); ++i) {
        uint8_t low = bytes[2 * i];
        uint8_t high = 2 * i + 1 < bytes.size() ? bytes[2 * i + 1] : (uint8_t) 0;
        result[i] = (short) (high << 8 | low);
    }
    return result;
}
