//
// Created by Loboda Alexey on 22.05.2020.
//

#ifndef OPUS_SAMPLESCONVERTER_H
#define OPUS_SAMPLESCONVERTER_H

#include <cstddef>
#include <cstdint>
#include <vector>

/** 16-bit samples to little-endian bytes, and back. */
class SamplesConverter {

public:
    static std::vector<uint8_t> convert(const std::vector<short> &shorts);
    /** If the length is odd, the missing last byte is taken as 0. */
    static std::vector<short> convert(const std::vector<uint8_t> &bytes);
};

#endif //OPUS_SAMPLESCONVERTER_H
