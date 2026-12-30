// Runs on a computer with AddressSanitizer: see run.sh.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "CodecOpus.h"
#include "SamplesConverter.h"

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)

static std::vector<short> tone(int frameSize, int channels, int frame) {
    std::vector<short> pcm((size_t) frameSize * channels);
    for (int i = 0; i < frameSize; ++i)
        for (int c = 0; c < channels; ++c)
            pcm[i * channels + c] = (short) (8000 * sin((frame * frameSize + i) * 0.0288));
    return pcm;
}

static double energy(const std::vector<short> &pcm) {
    double sum = 0;
    for (short s : pcm) sum += (double) s * s;
    return sum;
}

/** What goes in comes out, with its size and its volume. */
static void roundTrip(int frameSize, int channels) {
    CodecOpus codec, recovering;
    CHECK(codec.encoderInit(48000, channels, OPUS_APPLICATION_VOIP) == 0);
    CHECK(codec.decoderInit(48000, channels) == 0);
    CHECK(recovering.decoderInit(48000, channels) == 0);
    CHECK(codec.encoderSetBitrate(24000 * channels) == 0);
    CHECK(codec.encoderSetFec(1) == 0);
    double in = 0, out = 0;
    for (int f = 0; f < 200; ++f) {
        std::vector<short> pcm = tone(frameSize, channels, f);
        std::vector<uint8_t> packet = codec.encode(pcm, frameSize);
        CHECK(!packet.empty());
        std::vector<short> decoded = codec.decode(packet, frameSize, 0);
        CHECK(decoded.size() == pcm.size());
        CHECK(recovering.decode(packet, frameSize, 1).size() == pcm.size());
        in += energy(pcm);
        out += energy(decoded);
    }
    CHECK(out / in > 0.5 && out / in < 1.5);
}

static void wrongInput() {
    CodecOpus codec;
    // not initialised
    CHECK(codec.encode(tone(1920, 1, 0), 1920).empty());
    CHECK(codec.decode({1, 2, 3}, 1920, 0).empty());
    CHECK(codec.encoderSetBitrate(24000) < 0);
    CHECK(codec.encoderInit(12345, 1, OPUS_APPLICATION_VOIP) != 0);
    CHECK(codec.decoderInit(48000, 7) != 0);

    CHECK(codec.encoderInit(48000, 1, OPUS_APPLICATION_VOIP) == 0);
    CHECK(codec.decoderInit(48000, 1) == 0);
    // fewer samples than the frame says
    CHECK(codec.encode(tone(960, 1, 0), 1920).empty());
    CHECK(codec.encode(tone(1920, 1, 0), 0).empty());
    // a packet longer than the frame expected
    std::vector<uint8_t> packet = codec.encode(tone(1920, 1, 0), 1920);
    CHECK(codec.decode(packet, 960, 0).empty());
    CHECK(codec.decode(packet, 1 << 30, 0).empty());
    CHECK(codec.decode(packet, -1, 0).empty());
    // garbage from the network
    srand(1);
    for (int i = 0; i < 20000; ++i) {
        std::vector<uint8_t> garbage((size_t) (1 + rand() % 400));
        for (uint8_t &b : garbage) b = (uint8_t) rand();
        CHECK(codec.decode(garbage, 1920, i % 2).size() <= 1920);
    }
}

/** Releasing one codec leaves the others alone, and twice is harmless. */
static void eachHasItsOwn() {
    CodecOpus a, b;
    CHECK(a.encoderInit(48000, 1, OPUS_APPLICATION_VOIP) == 0);
    CHECK(b.encoderInit(48000, 1, OPUS_APPLICATION_VOIP) == 0);
    CHECK(a.encoderInit(48000, 1, OPUS_APPLICATION_VOIP) == 0);
    a.encoderRelease();
    a.encoderRelease();
    CHECK(a.encode(tone(1920, 1, 0), 1920).empty());
    CHECK(!b.encode(tone(1920, 1, 0), 1920).empty());
}

static void conversions() {
    std::vector<short> shorts = {0, 1, -1, 32767, -32768, 258};
    CHECK(SamplesConverter::convert(SamplesConverter::convert(shorts)) == shorts);
    CHECK(SamplesConverter::convert(std::vector<uint8_t>{2, 1, 5})
            == (std::vector<short>{258, 5}));
    CHECK(SamplesConverter::convert(std::vector<uint8_t>()).empty());
}

int main() {
    for (int channels = 1; channels <= 2; ++channels)
        for (int frameSize : {120, 240, 480, 960, 1920, 2880})
            roundTrip(frameSize, channels);
    wrongInput();
    eachHasItsOwn();
    conversions();
    printf("OK\n");
}
