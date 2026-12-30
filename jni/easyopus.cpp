//
// Created by Loboda Alexey on 21.05.2020.
//

#include <jni.h>
#include "CodecOpus.h"
#include "SamplesConverter.h"

//
// Each Opus object of Kotlin owns its codecs, through a handle: the address of
// a CodecOpus, or 0. Opus.kt never uses a handle from two threads at once, nor
// after it is destroyed.
//

static CodecOpus *codecOf(jlong handle) {
    return reinterpret_cast<CodecOpus *>(static_cast<intptr_t>(handle));
}

static jlong handleOf(CodecOpus *codec) {
    return static_cast<jlong>(reinterpret_cast<intptr_t>(codec));
}

static std::vector<uint8_t> toVector(JNIEnv *env, jbyteArray array) {
    std::vector<uint8_t> result((size_t) env->GetArrayLength(array));
    if (!result.empty())
        env->GetByteArrayRegion(array, 0, (jsize) result.size(), (jbyte *) result.data());
    return result;
}

static std::vector<short> toVector(JNIEnv *env, jshortArray array) {
    std::vector<short> result((size_t) env->GetArrayLength(array));
    if (!result.empty())
        env->GetShortArrayRegion(array, 0, (jsize) result.size(), result.data());
    return result;
}

/** Null if there is nothing in it. */
static jbyteArray toArray(JNIEnv *env, const std::vector<uint8_t> &bytes) {
    if (bytes.empty()) return nullptr;
    jbyteArray result = env->NewByteArray((jsize) bytes.size());
    if (result)
        env->SetByteArrayRegion(result, 0, (jsize) bytes.size(), (const jbyte *) bytes.data());
    return result;
}

/** Null if there is nothing in it. */
static jshortArray toArray(JNIEnv *env, const std::vector<short> &shorts) {
    if (shorts.empty()) return nullptr;
    jshortArray result = env->NewShortArray((jsize) shorts.size());
    if (result) env->SetShortArrayRegion(result, 0, (jsize) shorts.size(), shorts.data());
    return result;
}

//
// Encoding
//

extern "C" JNIEXPORT jlong JNICALL
Java_com_theeasiestway_opus_Opus_nativeEncoderCreate(JNIEnv *, jobject, jint sample_rate, jint num_channels, jint application) {
    CodecOpus *codec = new CodecOpus();
    if (codec->encoderInit(sample_rate, num_channels, application) != 0) {
        delete codec;
        return 0;
    }
    return handleOf(codec);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_theeasiestway_opus_Opus_nativeEncoderSetBitrate(JNIEnv *, jobject, jlong handle, jint bitrate) {
    return codecOf(handle)->encoderSetBitrate(bitrate);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_theeasiestway_opus_Opus_nativeEncoderSetComplexity(JNIEnv *, jobject, jlong handle, jint complexity) {
    return codecOf(handle)->encoderSetComplexity(complexity);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_theeasiestway_opus_Opus_nativeEncoderSetVbr(JNIEnv *, jobject, jlong handle, jint vbr) {
    return codecOf(handle)->encoderSetVbr(vbr);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_theeasiestway_opus_Opus_nativeEncoderSetDtx(JNIEnv *, jobject, jlong handle, jint dtx) {
    return codecOf(handle)->encoderSetDtx(dtx);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_theeasiestway_opus_Opus_nativeEncoderSetFec(JNIEnv *, jobject, jlong handle, jint fec) {
    return codecOf(handle)->encoderSetFec(fec);
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_theeasiestway_opus_Opus_nativeEncodeBytes(JNIEnv *env, jobject, jlong handle, jbyteArray bytes, jint frame_size) {
    std::vector<short> pcm = SamplesConverter::convert(toVector(env, bytes));
    return toArray(env, codecOf(handle)->encode(pcm, frame_size));
}

extern "C" JNIEXPORT jshortArray JNICALL
Java_com_theeasiestway_opus_Opus_nativeEncodeShorts(JNIEnv *env, jobject, jlong handle, jshortArray shorts, jint frame_size) {
    std::vector<uint8_t> packet = codecOf(handle)->encode(toVector(env, shorts), frame_size);
    return toArray(env, SamplesConverter::convert(packet));
}

//
// Decoding
//

extern "C" JNIEXPORT jlong JNICALL
Java_com_theeasiestway_opus_Opus_nativeDecoderCreate(JNIEnv *, jobject, jint sample_rate, jint num_channels) {
    CodecOpus *codec = new CodecOpus();
    if (codec->decoderInit(sample_rate, num_channels) != 0) {
        delete codec;
        return 0;
    }
    return handleOf(codec);
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_theeasiestway_opus_Opus_nativeDecodeBytes(JNIEnv *env, jobject, jlong handle, jbyteArray bytes, jint frame_size, jint fec) {
    std::vector<short> pcm = codecOf(handle)->decode(toVector(env, bytes), frame_size, fec);
    return toArray(env, SamplesConverter::convert(pcm));
}

extern "C" JNIEXPORT jshortArray JNICALL
Java_com_theeasiestway_opus_Opus_nativeDecodeShorts(JNIEnv *env, jobject, jlong handle, jshortArray shorts, jint frame_size, jint fec) {
    std::vector<uint8_t> packet = SamplesConverter::convert(toVector(env, shorts));
    return toArray(env, codecOf(handle)->decode(packet, frame_size, fec));
}

/** For a handle of nativeEncoderCreate or nativeDecoderCreate, once. */
extern "C" JNIEXPORT void JNICALL
Java_com_theeasiestway_opus_Opus_nativeDestroy(JNIEnv *, jobject, jlong handle) {
    delete codecOf(handle);
}

//
// Utils
//

extern "C" JNIEXPORT jshortArray JNICALL
Java_com_theeasiestway_opus_Opus_convert___3B(JNIEnv *env, jobject, jbyteArray bytes) {
    return toArray(env, SamplesConverter::convert(toVector(env, bytes)));
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_theeasiestway_opus_Opus_convert___3S(JNIEnv *env, jobject, jshortArray shorts) {
    return toArray(env, SamplesConverter::convert(toVector(env, shorts)));
}
