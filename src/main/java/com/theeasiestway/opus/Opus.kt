package com.theeasiestway.opus

import android.util.Log


//
// Created by Loboda Alexey on 21.05.2020.
//

/**
 * An Opus encoder and decoder. Each object has its own, and it can be used from
 * several threads: releasing waits for the frame in progress, and after that
 * nothing is encoded or decoded (null, or a negative code).
 */
class Opus {

    companion object {

        val TAG = "CodecOpus"

        private const val NOT_INITIALIZED = -1

        init {
            try { System.loadLibrary("easyopus") }
            catch (e: Exception) { Log.e(TAG, "Couldn't load opus library: $e") }
        }
    }

    // Two locks: encoding doesn't wait for decoding
    private val encoderLock = Any()
    private val decoderLock = Any()

    /** Address of the native encoder, or 0. Guarded by encoderLock. */
    private var encoder = 0L

    /** Address of the native decoder, or 0. Guarded by decoderLock. */
    private var decoder = 0L

    //
    // Encoder
    //

    fun encoderInit(sampleRate: Constants.SampleRate, channels: Constants.Channels, application: Constants.Application): Int =
        synchronized(encoderLock) {
            encoderRelease()
            encoder = nativeEncoderCreate(sampleRate.v, channels.v, application.v)
            if (encoder == 0L) NOT_INITIALIZED else 0
        }

    fun encoderSetBitrate(bitrate: Constants.Bitrate): Int = synchronized(encoderLock) {
        if (encoder == 0L) NOT_INITIALIZED else nativeEncoderSetBitrate(encoder, bitrate.v)
    }

    fun encoderSetComplexity(complexity: Constants.Complexity): Int = synchronized(encoderLock) {
        if (encoder == 0L) NOT_INITIALIZED else nativeEncoderSetComplexity(encoder, complexity.v)
    }

    fun encoderSetVbr(vbr: Int): Int = synchronized(encoderLock) {
        if (encoder == 0L) NOT_INITIALIZED else nativeEncoderSetVbr(encoder, vbr)
    }

    fun encoderSetDtx(dtx: Int): Int = synchronized(encoderLock) {
        if (encoder == 0L) NOT_INITIALIZED else nativeEncoderSetDtx(encoder, dtx)
    }

    fun encoderSetFec(fec: Int): Int = synchronized(encoderLock) {
        if (encoder == 0L) NOT_INITIALIZED else nativeEncoderSetFec(encoder, fec)
    }

    fun encode(bytes: ByteArray, frameSize: Constants.FrameSize): ByteArray? = synchronized(encoderLock) {
        if (encoder == 0L) null else nativeEncodeBytes(encoder, bytes, frameSize.v)
    }

    fun encode(shorts: ShortArray, frameSize: Constants.FrameSize): ShortArray? = synchronized(encoderLock) {
        if (encoder == 0L) null else nativeEncodeShorts(encoder, shorts, frameSize.v)
    }

    fun encoderRelease() {
        synchronized(encoderLock) {
            val handle = encoder
            encoder = 0L
            if (handle != 0L) nativeDestroy(handle)
        }
    }

    //
    // Decoder
    //

    fun decoderInit(sampleRate: Constants.SampleRate, channels: Constants.Channels): Int = synchronized(decoderLock) {
        decoderRelease()
        decoder = nativeDecoderCreate(sampleRate.v, channels.v)
        if (decoder == 0L) NOT_INITIALIZED else 0
    }

    fun decode(bytes: ByteArray, frameSize: Constants.FrameSize, fec: Int = 0): ByteArray? = synchronized(decoderLock) {
        if (decoder == 0L) null else nativeDecodeBytes(decoder, bytes, frameSize.v, fec)
    }

    fun decode(shorts: ShortArray, frameSize: Constants.FrameSize, fec: Int = 0): ShortArray? = synchronized(decoderLock) {
        if (decoder == 0L) null else nativeDecodeShorts(decoder, shorts, frameSize.v, fec)
    }

    fun decoderRelease() {
        synchronized(decoderLock) {
            val handle = decoder
            decoder = 0L
            if (handle != 0L) nativeDestroy(handle)
        }
    }

    //
    // Utils
    //

    external fun convert(bytes: ByteArray): ShortArray?
    external fun convert(shorts: ShortArray): ByteArray?

    //
    // Native side (jni/easyopus.cpp)
    //

    private external fun nativeEncoderCreate(sampleRate: Int, numChannels: Int, application: Int): Long
    private external fun nativeEncoderSetBitrate(handle: Long, bitrate: Int): Int
    private external fun nativeEncoderSetComplexity(handle: Long, complexity: Int): Int
    private external fun nativeEncoderSetVbr(handle: Long, vbr: Int): Int
    private external fun nativeEncoderSetDtx(handle: Long, dtx: Int): Int
    private external fun nativeEncoderSetFec(handle: Long, fec: Int): Int
    private external fun nativeEncodeBytes(handle: Long, bytes: ByteArray, frameSize: Int): ByteArray?
    private external fun nativeEncodeShorts(handle: Long, shorts: ShortArray, frameSize: Int): ShortArray?
    private external fun nativeDecoderCreate(sampleRate: Int, numChannels: Int): Long
    private external fun nativeDecodeBytes(handle: Long, bytes: ByteArray, frameSize: Int, fec: Int): ByteArray?
    private external fun nativeDecodeShorts(handle: Long, shorts: ShortArray, frameSize: Int, fec: Int): ShortArray?
    private external fun nativeDestroy(handle: Long)
}
