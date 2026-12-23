// Binding between our C++ and the client.dll 1.69. Every name carries the address (VA, base 0x38000000) it stands for;
// scripts/reverse/client_source/native.py resolves it. Addresses, sizes and conventions come from the generated source
// (.cache/client-source/v169), never from guesses.
//
//   REPLACE(38123450, int, __fastcall, (Entity* self, void*, int value)) { ... }   our body takes over the function
//   ORIGINAL(38123450, int, __fastcall, (Entity* self, void*, int value));         the body it had, still callable
//   SLOT(38b12340, void, __fastcall, (Entity* self, void*)) { ... }                takes over the pointer stored there
//   CLIENT(38234560, void, __cdecl, (const char* text));                           any other function of the client
//   CLIENT_DATA(38c8a000, float);                                                  a variable: data_38c8a000
//
// A method (`__thiscall`) is declared `__fastcall` with an unused second parameter: `this` comes in ECX, EDX is ignored
// and the callee pops the stack, which is the same contract.
#pragma once

#define REPLACE(address, result, convention, arguments) extern "C" result convention replace_##address arguments
#define ORIGINAL(address, result, convention, arguments) extern "C" result convention original_##address arguments
#define SLOT(address, result, convention, arguments) extern "C" result convention slot_##address arguments
#define CLIENT(address, result, convention, arguments) extern "C" result convention client_##address arguments
#define CLIENT_DATA(address, type) extern "C" type data_##address

extern "C" void __movsb(unsigned char*, const unsigned char*, unsigned int);
#pragma intrinsic(__movsb)

namespace client {

// There is no run-time library to call: a loop the compiler would turn into memcpy uses this.
inline void copy(void* to, const void* from, unsigned bytes) {
    __movsb(static_cast<unsigned char*>(to), static_cast<const unsigned char*>(from), bytes);
}

// Whole part of a number, without the run-time library the cast may call.
inline int whole(float value) {
    __asm cvttss2si eax, value
}

// Square root, for the same reason.
inline float root(float value) {
    __asm sqrtss xmm0, value
    __asm movss value, xmm0
    return value;
}

// Field of a client structure whose full layout is not known yet.
template <typename T>
inline T& field(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}

// Virtual method by slot: client::method<int(__fastcall*)(void*, void*, int)>(self, 12)(self, nullptr, 5).
template <typename Function>
inline Function method(void* object, unsigned slot) {
    return reinterpret_cast<Function>((*static_cast<void***>(object))[slot]);
}

}  // namespace client
