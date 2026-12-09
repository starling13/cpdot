#ifndef GODOTPP_OPENAL_HPP
#define GODOTPP_OPENAL_HPP

// Minimal OpenAL declarations for the OpenAL-Soft build installed on this
// machine (libopenal.so.1). That build exports only the generic property API
// (alSourcef / alSourcei / alGetSourcei / alGenBuffers / alBufferData /
// alSourcePlay / ...) and the ALC context API (alcOpenDevice /
// alcCreateContext / ...). The convenience functions (alOpen, alCreateBuffer,
// alCreateSource, alSetSourceGain, alBindBuffer, alGetMixRate, ...) are NOT
// exported, so we declare only what is actually available and drive everything
// through the generic property API.
//
// This header mirrors the subset of the standard <OpenAL/al.h> that the
// installed library provides. All declarations are wrapped in extern "C"
// because they are C functions.

extern "C" {

typedef int ALint;
typedef float ALfloat;
typedef int ALbool;
typedef int ALenum;

// Opaque ALC (OpenAL Context) types.
struct ALCdevice;
struct ALCcontext;

// --- ALC context lifecycle -------------------------------------------------
ALCdevice* alcOpenDevice(const char* p_device_name, const char* p_mixer_name);
ALCcontext* alcCreateContext(ALCdevice* p_device, unsigned int p_buffer_size);
void alcMakeContextCurrent(ALCcontext* p_context);
void alcDestroyContext(ALCcontext* p_context);
void alcCloseDevice(ALCdevice* p_device);
int alcGetError(void);
void alcGetIntegerv(ALCcontext* p_context, int p_property, int* p_value);

// --- Object generation / deletion -----------------------------------------
void alGenBuffers(ALint p_num, ALint* p_buffers);
void alGenSources(ALint p_num, ALint* p_sources);
void alDeleteBuffers(ALint p_num, const ALint* p_buffers);
void alDeleteSources(ALint p_num, const ALint* p_sources);

// --- Buffer data -----------------------------------------------------------
void alBufferData(ALint p_buffer, ALenum p_format, ALint p_channels,
                 ALint p_size, const void* p_data);

// --- Source property accessors (generic API) -------------------------------
void alSourcei(ALint p_source, ALenum p_property, ALint p_value);
void alSourcef(ALint p_source, ALenum p_property, ALfloat p_value);
void alSource3i(ALint p_source, ALenum p_property, ALint p_x, ALint p_y, ALint p_z);
void alSource3f(ALint p_source, ALenum p_property, ALfloat p_x, ALfloat p_y, ALfloat p_z);
ALint alGetSourcei(ALint p_source, ALenum p_property);
ALfloat alGetSourcef(ALint p_source, ALenum p_property);

// --- Source playback -------------------------------------------------------
void alSourcePlay(ALint p_source);
void alSourceStop(ALint p_source);
void alSourcePause(ALint p_source);
void alSourceRewind(ALint p_source);

// --- Listener property accessors (the listener is always object 0) ---------
void alListeneri(ALint p_listener, ALenum p_property, ALint p_value);
void alListenerf(ALint p_listener, ALenum p_property, ALfloat p_value);
void alListener3i(ALint p_listener, ALenum p_property, ALint p_x, ALint p_y, ALint p_z);
void alListener3f(ALint p_listener, ALenum p_property, ALfloat p_x, ALfloat p_y, ALfloat p_z);
void alListenerfv(ALint p_listener, ALenum p_property, const ALfloat* p_values);

// --- Misc ------------------------------------------------------------------
void alEnable(ALenum p_property);
void alDisable(ALenum p_property);
ALenum alGetError(void);

} // extern "C"

// --- Constants (values from the standard OpenAL spec) ----------------------
// Error codes.
#define AL_NO_ERROR 0x0000

// Channel counts.
#define AL_NONE 0
#define AL_MONO 1
#define AL_STEREO 2

// Sample formats.
#define AL_UBYTE 0x0000
#define AL_SHORT 0x0001
#define AL_USHORT 0x0002
#define AL_INT 0x0003
#define AL_UINT 0x0004
#define AL_FLOAT 0x0005

// Source / buffer play modes.
#define AL_NORMAL 0
#define AL_LOOP_FORWARD 1
#define AL_LOOP_BACKWARD 2

// Source / listener properties (generic API).
#define AL_BUFFER 0x1101
#define AL_GAIN 0x1102
#define AL_PITCH 0x1103
#define AL_POSITION 0x1104
#define AL_PLAYMODE 0x1105
#define AL_ORIENTATION 0x1106
#define AL_DISTANCE_MODEL 0x1107
#define AL_DOPPLER_FACTOR 0x1108
#define AL_DOPPLER_VELOCITY 0x1109
#define AL_SPEED_OF_SOUND 0x1110
#define AL_PLAYSTATE 0x1111

// ALC properties.
#define ALC_MIX_RATE 0x0106

#endif // GODOTPP_OPENAL_HPP
