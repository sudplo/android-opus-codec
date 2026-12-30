//
// Created by Loboda Alexey on 21.05.2020.
//

#ifndef OPUS_CODECOPUS_H
#define OPUS_CODECOPUS_H

#include <cstddef>
#include <cstdint>
#include <vector>
#include <opus.h>

/**
 * An Opus encoder and an Opus decoder. Not thread safe: the caller must not
 * use, or release, the same half (encoder or decoder) from two threads at once.
 */
class CodecOpus {

private:
    const char *TAG = "CodecOpus";
    OpusEncoder *encoder = nullptr;
    OpusDecoder *decoder = nullptr;

    int encoderNumChannels = 0;
    int decoderNumChannels = 0;

    int checkForNull(const char *methodName, bool isEncoder);

public:
    /** The longest frame of Opus: 120 ms at 48 kHz, in samples per channel. */
    static const int MAX_FRAME_SIZE = 5760;
    /** Room for one encoded packet, in bytes. */
    static const int MAX_PACKET_SIZE = 4000;

    CodecOpus() = default;
    CodecOpus(const CodecOpus &) = delete;
    CodecOpus &operator=(const CodecOpus &) = delete;
    ~CodecOpus();

    int encoderInit(int sampleRate, int numChannels, int application);
    int encoderSetBitrate(int bitrate);
    int encoderSetComplexity(int complexity);
    int encoderSetVbr(int vbr);
    int encoderSetDtx(int dtx);
    int encoderSetFec(int fec);
    /** Encodes one frame of 16-bit PCM. Empty if it can't be encoded. */
    std::vector<uint8_t> encode(const std::vector<short> &pcm, int frameSize);
    void encoderRelease();

    int decoderInit(int sampleRate, int numChannels);
    /** Decodes one packet to 16-bit PCM. Empty if it can't be decoded. */
    std::vector<short> decode(const std::vector<uint8_t> &packet, int frameSize, int fec);
    void decoderRelease();
};

#endif //OPUS_CODECOPUS_H
