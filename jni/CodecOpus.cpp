//
// Created by Loboda Alexey on 21.05.2020.
//

#include "CodecOpus.h"
#include "logger.h"

//
// Encoder
//

int CodecOpus::encoderInit(int sampleRate, int numChannels, int application) {
    encoderRelease();

    int error = OPUS_OK;
    encoder = opus_encoder_create(sampleRate, numChannels, application, &error);
    if (error != OPUS_OK || !encoder) {
        LOGE(TAG, "[encoderInit] couldn't init encoder: %s", opus_strerror(error));
        encoder = nullptr;
        return -1;
    }
    encoderNumChannels = numChannels;
    return 0;
}

int CodecOpus::encoderSetBitrate(int bitrate) {
    int ret = checkForNull("encoderSetBitrate", true);
    if (ret < 0) return ret;
    return opus_encoder_ctl(encoder, OPUS_SET_BITRATE(bitrate));
}

int CodecOpus::encoderSetComplexity(int complexity) {
    int ret = checkForNull("encoderSetComplexity", true);
    if (ret < 0) return ret;
    return opus_encoder_ctl(encoder, OPUS_SET_COMPLEXITY(complexity));
}

int CodecOpus::encoderSetVbr(int vbr) {
    int ret = checkForNull("encoderSetVbr", true);
    if (ret < 0) return ret;
    return opus_encoder_ctl(encoder, OPUS_SET_VBR(vbr));
}

int CodecOpus::encoderSetDtx(int dtx) {
    int ret = checkForNull("encoderSetDtx", true);
    if (ret < 0) return ret;
    return opus_encoder_ctl(encoder, OPUS_SET_DTX(dtx));
}

int CodecOpus::encoderSetFec(int fec) {
    int ret = checkForNull("encoderSetFec", true);
    if (ret < 0) return ret;
    opus_encoder_ctl(encoder, OPUS_SET_INBAND_FEC(fec));
    return opus_encoder_ctl(encoder, OPUS_SET_PACKET_LOSS_PERC(10));
}

std::vector<uint8_t> CodecOpus::encode(const std::vector<short> &pcm, int frameSize) {
    if (checkForNull("encode", true) < 0) return {};

    // opus_encode reads frameSize samples per channel, whatever it is given
    if (frameSize <= 0 || frameSize > MAX_FRAME_SIZE
            || pcm.size() < (size_t) frameSize * encoderNumChannels) {
        LOGE(TAG, "[encode] wrong frame: %d samples, frame size %d", (int) pcm.size(), frameSize);
        return {};
    }

    std::vector<uint8_t> packet(MAX_PACKET_SIZE);
    int length = opus_encode(encoder, pcm.data(), frameSize, packet.data(), MAX_PACKET_SIZE);
    if (length <= 0) {
        LOGE(TAG, "[encode] error: %s", opus_strerror(length));
        return {};
    }
    packet.resize((size_t) length);
    return packet;
}

void CodecOpus::encoderRelease() {
    if (encoder) opus_encoder_destroy(encoder);
    encoder = nullptr;
    encoderNumChannels = 0;
}

//
// Decoder
//

int CodecOpus::decoderInit(int sampleRate, int numChannels) {
    decoderRelease();

    int error = OPUS_OK;
    decoder = opus_decoder_create(sampleRate, numChannels, &error);
    if (error != OPUS_OK || !decoder) {
        LOGE(TAG, "[decoderInit] couldn't init decoder: %s", opus_strerror(error));
        decoder = nullptr;
        return -1;
    }
    decoderNumChannels = numChannels;
    return 0;
}

std::vector<short> CodecOpus::decode(const std::vector<uint8_t> &packet, int frameSize, int fec) {
    if (checkForNull("decode", false) < 0) return {};

    if (frameSize <= 0 || frameSize > MAX_FRAME_SIZE) {
        LOGE(TAG, "[decode] wrong frame size: %d", frameSize);
        return {};
    }

    // opus_decode writes up to frameSize samples per channel
    std::vector<short> pcm((size_t) frameSize * decoderNumChannels);
    int samples = opus_decode(decoder, packet.data(), (opus_int32) packet.size(), pcm.data(),
                              frameSize, fec);
    if (samples <= 0) {
        LOGE(TAG, "[decode] error: %s", opus_strerror(samples));
        return {};
    }
    pcm.resize((size_t) samples * decoderNumChannels);
    return pcm;
}

void CodecOpus::decoderRelease() {
    if (decoder) opus_decoder_destroy(decoder);
    decoder = nullptr;
    decoderNumChannels = 0;
}

int CodecOpus::checkForNull(const char *methodName, bool isEncoder) {
    if (isEncoder ? encoder != nullptr : decoder != nullptr) return 0;
    const char *typeName = isEncoder ? "encoder" : "decoder";
    LOGE(TAG, "[%s] %s wasn't initialized you must call %sInit() first", methodName, typeName, typeName);
    return -1;
}

CodecOpus::~CodecOpus() {
    encoderRelease();
    decoderRelease();
}
