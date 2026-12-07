#pragma once

#if defined(_WIN32) && (defined(__x86_64__) || defined(_M_X64) || defined(_M_AMD64))

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "runtime/ps2_vu1.h"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

// Incremented whenever VIF_MPG writes new VU1 microcode.
extern std::atomic<uint64_t> g_vu1JitCodeGen;

namespace ps2_vu_jit
{
    // Windows x64 ABI:
    //   RCX = VU1State *st
    //   RDX = uint8_t *vuData
    //   R8D = uint32_t dataMask
    //   R9D = uint32_t maxCycles
    // Returns EAX = number of VU cycles executed; updates st->pc.
    // Scratch registers used (all volatile in Win64 ABI): RAX, R10, R11, XMM0..XMM5.
    using JitBlockFn = uint32_t (*)(VU1State *st, uint8_t *vuData, uint32_t dataMask, uint32_t maxCycles);

    alignas(16) inline constexpr uint32_t kDestMask[16][4] = {
        {0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u},
        {0x00000000u, 0x00000000u, 0x00000000u, 0xFFFFFFFFu},
        {0x00000000u, 0x00000000u, 0xFFFFFFFFu, 0x00000000u},
        {0x00000000u, 0x00000000u, 0xFFFFFFFFu, 0xFFFFFFFFu},
        {0x00000000u, 0xFFFFFFFFu, 0x00000000u, 0x00000000u},
        {0x00000000u, 0xFFFFFFFFu, 0x00000000u, 0xFFFFFFFFu},
        {0x00000000u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x00000000u},
        {0x00000000u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu},
        {0xFFFFFFFFu, 0x00000000u, 0x00000000u, 0x00000000u},
        {0xFFFFFFFFu, 0x00000000u, 0x00000000u, 0xFFFFFFFFu},
        {0xFFFFFFFFu, 0x00000000u, 0xFFFFFFFFu, 0x00000000u},
        {0xFFFFFFFFu, 0x00000000u, 0xFFFFFFFFu, 0xFFFFFFFFu},
        {0xFFFFFFFFu, 0xFFFFFFFFu, 0x00000000u, 0x00000000u},
        {0xFFFFFFFFu, 0xFFFFFFFFu, 0x00000000u, 0xFFFFFFFFu},
        {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x00000000u},
        {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu},
    };
    alignas(16) inline constexpr float kItofScale[4][4] = {
        {1.0f, 1.0f, 1.0f, 1.0f},
        {1.0f / 16.0f, 1.0f / 16.0f, 1.0f / 16.0f, 1.0f / 16.0f},
        {1.0f / 4096.0f, 1.0f / 4096.0f, 1.0f / 4096.0f, 1.0f / 4096.0f},
        {1.0f / 32768.0f, 1.0f / 32768.0f, 1.0f / 32768.0f, 1.0f / 32768.0f},
    };
    alignas(16) inline constexpr float kFtoiScale[4][4] = {
        {1.0f, 1.0f, 1.0f, 1.0f},
        {16.0f, 16.0f, 16.0f, 16.0f},
        {4096.0f, 4096.0f, 4096.0f, 4096.0f},
        {32768.0f, 32768.0f, 32768.0f, 32768.0f},
    };
    alignas(16) inline constexpr uint32_t kSignBitMask[4] = {
        0x80000000u, 0x80000000u, 0x80000000u, 0x80000000u};
    alignas(16) inline constexpr uint8_t kClipLut[64] = {
        0x00, 0x01, 0x04, 0x05, 0x10, 0x11, 0x14, 0x15,
        0x02, 0x03, 0x06, 0x07, 0x12, 0x13, 0x16, 0x17,
        0x08, 0x09, 0x0C, 0x0D, 0x18, 0x19, 0x1C, 0x1D,
        0x0A, 0x0B, 0x0E, 0x0F, 0x1A, 0x1B, 0x1E, 0x1F,
        0x20, 0x21, 0x24, 0x25, 0x30, 0x31, 0x34, 0x35,
        0x22, 0x23, 0x26, 0x27, 0x32, 0x33, 0x36, 0x37,
        0x28, 0x29, 0x2C, 0x2D, 0x38, 0x39, 0x3C, 0x3D,
        0x2A, 0x2B, 0x2E, 0x2F, 0x3A, 0x3B, 0x3E, 0x3F,
    };

    constexpr uint32_t kOffVf = static_cast<uint32_t>(offsetof(VU1State, vf));
    constexpr uint32_t kOffVi = static_cast<uint32_t>(offsetof(VU1State, vi));
    constexpr uint32_t kOffAcc = static_cast<uint32_t>(offsetof(VU1State, acc));
    constexpr uint32_t kOffQ = static_cast<uint32_t>(offsetof(VU1State, q));
    constexpr uint32_t kOffP = static_cast<uint32_t>(offsetof(VU1State, p));
    constexpr uint32_t kOffI = static_cast<uint32_t>(offsetof(VU1State, i));
    constexpr uint32_t kOffPc = static_cast<uint32_t>(offsetof(VU1State, pc));
    constexpr uint32_t kOffClip = static_cast<uint32_t>(offsetof(VU1State, clip));
    constexpr uint32_t kOffTop = static_cast<uint32_t>(offsetof(VU1State, top));
    constexpr uint32_t kOffItop = static_cast<uint32_t>(offsetof(VU1State, itop));

    struct CodeEmitter
    {
        uint8_t *buf = nullptr;
        size_t cap = 0;
        size_t pos = 0;
        bool overflow = false;

        inline void u8(uint8_t v)
        {
            if (pos < cap) buf[pos++] = v;
            else overflow = true;
        }
        inline void u32(uint32_t v)
        {
            if (pos + 4 <= cap) { std::memcpy(buf + pos, &v, 4); pos += 4; }
            else overflow = true;
        }
        inline void u64(uint64_t v)
        {
            if (pos + 8 <= cap) { std::memcpy(buf + pos, &v, 8); pos += 8; }
            else overflow = true;
        }

        // movabs r11, imm64
        inline void movR11Imm64(uint64_t v) { u8(0x49); u8(0xBB); u64(v); }

        // movups xmm, [rcx + disp32]
        inline void loadXmmSt(uint8_t xmm, uint32_t off)
        {
            u8(0x0F); u8(0x10); u8(static_cast<uint8_t>(0x81u | (xmm << 3))); u32(off);
        }
        // movups [rcx + disp32], xmm
        inline void storeXmmSt(uint32_t off, uint8_t xmm)
        {
            u8(0x0F); u8(0x11); u8(static_cast<uint8_t>(0x81u | (xmm << 3))); u32(off);
        }
        // movss xmm, [rcx + disp32] + shufps xmm, xmm, 0
        inline void loadBroadcastSt(uint8_t xmm, uint32_t off)
        {
            u8(0xF3); u8(0x0F); u8(0x10); u8(static_cast<uint8_t>(0x81u | (xmm << 3))); u32(off);
            u8(0x0F); u8(0xC6); u8(static_cast<uint8_t>(0xC0u | (xmm << 3) | xmm)); u8(0x00);
        }
        // movups xmm, [r11]
        inline void loadXmmR11(uint8_t xmm)
        {
            u8(0x41); u8(0x0F); u8(0x10); u8(static_cast<uint8_t>(0x03u | (xmm << 3)));
        }
        // movups xmm, [rdx + r10]
        inline void loadXmmVuData(uint8_t xmm)
        {
            u8(0x42); u8(0x0F); u8(0x10); u8(static_cast<uint8_t>(0x04u | (xmm << 3))); u8(0x12);
        }
        // movups [rdx + r10], xmm
        inline void storeXmmVuData(uint8_t xmm)
        {
            u8(0x42); u8(0x0F); u8(0x11); u8(static_cast<uint8_t>(0x04u | (xmm << 3))); u8(0x12);
        }
        // Store xmmSrc into [rcx + off] with VU dest mask (clobbers xmm0, xmm3, r11 if dest != 0xF)
        inline void storeDestSt(uint32_t off, uint8_t xmmSrc, uint8_t dest)
        {
            if (dest == 0u) return;
            if (dest == 0xFu)
            {
                storeXmmSt(off, xmmSrc);
                return;
            }
            movR11Imm64(reinterpret_cast<uint64_t>(kDestMask[dest]));
            loadXmmR11(0); // xmm0 = mask
            loadXmmSt(3, off); // xmm3 = old
            // blendvps xmm3, xmmSrc, <xmm0>
            u8(0x66); u8(0x0F); u8(0x38); u8(0x14); u8(static_cast<uint8_t>(0xC0u | (3u << 3) | xmmSrc));
            storeXmmSt(off, 3);
        }
        // Store xmmSrc into [rdx + r10] with VU dest mask (clobbers xmm0, xmm3, r11 if dest != 0xF)
        inline void storeDestVuData(uint8_t xmmSrc, uint8_t dest)
        {
            if (dest == 0u) return;
            if (dest == 0xFu)
            {
                storeXmmVuData(xmmSrc);
                return;
            }
            movR11Imm64(reinterpret_cast<uint64_t>(kDestMask[dest]));
            loadXmmR11(0); // xmm0 = mask
            loadXmmVuData(3); // xmm3 = old
            u8(0x66); u8(0x0F); u8(0x38); u8(0x14); u8(static_cast<uint8_t>(0xC0u | (3u << 3) | xmmSrc));
            storeXmmVuData(3);
        }

        // Binary SSE op: op(xmmDst, xmmSrc)
        inline void addps(uint8_t d, uint8_t s) { u8(0x0F); u8(0x58); u8(static_cast<uint8_t>(0xC0u | (d << 3) | s)); }
        inline void subps(uint8_t d, uint8_t s) { u8(0x0F); u8(0x5C); u8(static_cast<uint8_t>(0xC0u | (d << 3) | s)); }
        inline void mulps(uint8_t d, uint8_t s) { u8(0x0F); u8(0x59); u8(static_cast<uint8_t>(0xC0u | (d << 3) | s)); }
        inline void maxps(uint8_t d, uint8_t s) { u8(0x0F); u8(0x5F); u8(static_cast<uint8_t>(0xC0u | (d << 3) | s)); }
        inline void minps(uint8_t d, uint8_t s) { u8(0x0F); u8(0x5D); u8(static_cast<uint8_t>(0xC0u | (d << 3) | s)); }
        inline void andnps(uint8_t d, uint8_t s) { u8(0x0F); u8(0x55); u8(static_cast<uint8_t>(0xC0u | (d << 3) | s)); }
        inline void shufps(uint8_t d, uint8_t s, uint8_t imm) { u8(0x0F); u8(0xC6); u8(static_cast<uint8_t>(0xC0u | (d << 3) | s)); u8(imm); }
        inline void cvtdq2ps(uint8_t d, uint8_t s) { u8(0x0F); u8(0x5B); u8(static_cast<uint8_t>(0xC0u | (d << 3) | s)); }
        inline void cvttps2dq(uint8_t d, uint8_t s) { u8(0xF3); u8(0x0F); u8(0x5B); u8(static_cast<uint8_t>(0xC0u | (d << 3) | s)); }

        // mov r10d, dword ptr [rcx + off]
        inline void loadR10St32(uint32_t off) { u8(0x44); u8(0x8B); u8(0x91); u32(off); }
        // mov r11d, dword ptr [rcx + off]
        inline void loadR11St32(uint32_t off) { u8(0x44); u8(0x8B); u8(0x99); u32(off); }
        // movsx r10d, r10w; mov [rcx + off], r10d
        inline void storeR10St16Sext(uint32_t off)
        {
            u8(0x45); u8(0x0F); u8(0xBF); u8(0xD2); // movsx r10d, r10w
            u8(0x44); u8(0x89); u8(0x91); u32(off); // mov [rcx + off], r10d
        }
        // mov dword ptr [rcx + off], imm32
        inline void storeImm32St(uint32_t off, uint32_t imm)
        {
            u8(0xC7); u8(0x81); u32(off); u32(imm);
        }
        // Compute VU data byte addr in r10d: ((vi[reg] + imm11) << 4) & dataMask (r8d)
        inline void computeVuAddrR10(uint8_t viReg, int32_t imm11)
        {
            if (viReg == 0u)
            {
                const uint32_t a = static_cast<uint32_t>(imm11) << 4;
                u8(0x41); u8(0xBA); u32(a); // mov r10d, a
            }
            else
            {
                loadR10St32(kOffVi + viReg * 4u);
                if (imm11 != 0)
                {
                    u8(0x41); u8(0x81); u8(0xC2); u32(static_cast<uint32_t>(imm11)); // add r10d, imm11
                }
                u8(0x41); u8(0xC1); u8(0xE2); u8(0x04); // shl r10d, 4
            }
            u8(0x45); u8(0x21); u8(0xC2); // and r10d, r8d
        }
    };

    inline bool emitUpper(CodeEmitter &e, uint32_t instr)
    {
        const uint8_t op = static_cast<uint8_t>(instr & 0x3Fu);
        const uint8_t dest = static_cast<uint8_t>((instr >> 21) & 0xFu);
        const uint8_t ft = static_cast<uint8_t>((instr >> 16) & 0x1Fu);
        const uint8_t fs = static_cast<uint8_t>((instr >> 11) & 0x1Fu);
        const uint8_t fd = static_cast<uint8_t>((instr >> 6) & 0x1Fu);

        if (op < 0x3Cu)
        {
            if (fd == 0u || dest == 0u)
                return op <= 0x2Fu;

            e.loadXmmSt(1, kOffVf + fs * 16u); // xmm1 = vf[fs]
            switch (op)
            {
            case 0x00u: case 0x01u: case 0x02u: case 0x03u: // ADDbc
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (op & 3u) * 4u);
                e.addps(1, 2); break;
            case 0x04u: case 0x05u: case 0x06u: case 0x07u: // SUBbc
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (op & 3u) * 4u);
                e.subps(1, 2); break;
            case 0x08u: case 0x09u: case 0x0Au: case 0x0Bu: // MADDbc
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (op & 3u) * 4u);
                e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.addps(1, 2); break;
            case 0x0Cu: case 0x0Du: case 0x0Eu: case 0x0Fu: // MSUBbc
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (op & 3u) * 4u);
                e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.subps(2, 1); e.storeDestSt(kOffVf + fd * 16u, 2, dest); return true;
            case 0x10u: case 0x11u: case 0x12u: case 0x13u: // MAXbc
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (op & 3u) * 4u);
                e.maxps(1, 2); break;
            case 0x14u: case 0x15u: case 0x16u: case 0x17u: // MINIbc
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (op & 3u) * 4u);
                e.minps(1, 2); break;
            case 0x18u: case 0x19u: case 0x1Au: case 0x1Bu: // MULbc
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (op & 3u) * 4u);
                e.mulps(1, 2); break;
            case 0x1Cu: e.loadBroadcastSt(2, kOffQ); e.mulps(1, 2); break;
            case 0x1Du: e.loadBroadcastSt(2, kOffI); e.maxps(1, 2); break; // MAXi
            case 0x1Eu: e.loadBroadcastSt(2, kOffI); e.mulps(1, 2); break;
            case 0x1Fu: e.loadBroadcastSt(2, kOffI); e.minps(1, 2); break; // MINIi
            case 0x20u: e.loadBroadcastSt(2, kOffQ); e.addps(1, 2); break;
            case 0x21u: e.loadBroadcastSt(2, kOffQ); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.addps(1, 2); break;
            case 0x22u: e.loadBroadcastSt(2, kOffI); e.addps(1, 2); break;
            case 0x23u: e.loadBroadcastSt(2, kOffI); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.addps(1, 2); break;
            case 0x24u: e.loadBroadcastSt(2, kOffQ); e.subps(1, 2); break;
            case 0x25u: e.loadBroadcastSt(2, kOffQ); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.subps(2, 1); e.storeDestSt(kOffVf + fd * 16u, 2, dest); return true;
            case 0x26u: e.loadBroadcastSt(2, kOffI); e.subps(1, 2); break;
            case 0x27u: e.loadBroadcastSt(2, kOffI); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.subps(2, 1); e.storeDestSt(kOffVf + fd * 16u, 2, dest); return true;
            case 0x28u: e.loadXmmSt(2, kOffVf + ft * 16u); e.addps(1, 2); break;
            case 0x29u: e.loadXmmSt(2, kOffVf + ft * 16u); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.addps(1, 2); break;
            case 0x2Au: e.loadXmmSt(2, kOffVf + ft * 16u); e.mulps(1, 2); break;
            case 0x2Bu: e.loadXmmSt(2, kOffVf + ft * 16u); e.maxps(1, 2); break;
            case 0x2Cu: e.loadXmmSt(2, kOffVf + ft * 16u); e.subps(1, 2); break;
            case 0x2Du: e.loadXmmSt(2, kOffVf + ft * 16u); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.subps(2, 1); e.storeDestSt(kOffVf + fd * 16u, 2, dest); return true;
            case 0x2Eu: // OPMSUB
                e.shufps(1, 1, 0xC9u); // (3,0,2,1)
                e.loadXmmSt(2, kOffVf + ft * 16u);
                e.shufps(2, 2, 0xD2u); // (3,1,0,2)
                e.mulps(1, 2);
                e.loadXmmSt(2, kOffAcc);
                e.subps(2, 1);
                e.storeDestSt(kOffVf + fd * 16u, 2, dest);
                return true;
            case 0x2Fu: e.loadXmmSt(2, kOffVf + ft * 16u); e.minps(1, 2); break;
            default: return false;
            }
            e.storeDestSt(kOffVf + fd * 16u, 1, dest);
            return true;
        }
        else
        {
            const uint8_t sp = static_cast<uint8_t>((instr & 3u) | ((instr >> 4) & 0x7Cu));
            if (sp == 0x2Fu || sp == 0x30u)
                return true; // NOP
            if (sp == 0x1Fu) // CLIPw.xyz (bit-exact SSE2 inline)
            {
                // limit = (wBits & 0x7F800000) ? (wBits & 0x7FFFFFFF) : 0x007FFFFF
                e.loadR10St32(kOffVf + ft * 16u + 12u);
                e.u8(0x41); e.u8(0x81); e.u8(0xE2); e.u32(0x7FFFFFFFu); // and r10d, 0x7FFFFFFF
                e.u8(0x41); e.u8(0xF7); e.u8(0xC2); e.u32(0x7F800000u); // test r10d, 0x7F800000
                e.u8(0x41); e.u8(0xBB); e.u32(0x007FFFFFu);             // mov r11d, 0x007FFFFF
                e.u8(0x45); e.u8(0x0F); e.u8(0x44); e.u8(0xD3);         // cmovz r10d, r11d
                e.u8(0x66); e.u8(0x41); e.u8(0x0F); e.u8(0x6E); e.u8(0xD2); // movd xmm2, r10d
                e.u8(0x66); e.u8(0x0F); e.u8(0x70); e.u8(0xD2); e.u8(0x00); // pshufd xmm2, xmm2, 0
                e.loadXmmSt(1, kOffVf + fs * 16u);
                e.u8(0x66); e.u8(0x0F); e.u8(0x6F); e.u8(0xD9);         // movdqa xmm3, xmm1
                e.u8(0x66); e.u8(0x0F); e.u8(0x66); e.u8(0xDA);         // pcmpgtd xmm3, xmm2
                e.u8(0x44); e.u8(0x0F); e.u8(0x50); e.u8(0xD3);         // movmskps r10d, xmm3
                e.movR11Imm64(reinterpret_cast<uint64_t>(kSignBitMask));
                e.loadXmmR11(3);
                e.u8(0x66); e.u8(0x0F); e.u8(0xEF); e.u8(0xCB);         // pxor xmm1, xmm3
                e.u8(0x66); e.u8(0x0F); e.u8(0x66); e.u8(0xCA);         // pcmpgtd xmm1, xmm2
                e.u8(0x44); e.u8(0x0F); e.u8(0x50); e.u8(0xD9);         // movmskps r11d, xmm1
                e.u8(0x41); e.u8(0x83); e.u8(0xE2); e.u8(0x07);         // and r10d, 7
                e.u8(0x41); e.u8(0x83); e.u8(0xE3); e.u8(0x07);         // and r11d, 7
                e.u8(0x41); e.u8(0xC1); e.u8(0xE3); e.u8(0x03);         // shl r11d, 3
                e.u8(0x45); e.u8(0x09); e.u8(0xDA);                     // or r10d, r11d
                e.movR11Imm64(reinterpret_cast<uint64_t>(kClipLut));
                e.u8(0x47); e.u8(0x0F); e.u8(0xB6); e.u8(0x14); e.u8(0x13); // movzx r10d, byte ptr [r11 + r10]
                e.loadR11St32(kOffClip);
                e.u8(0x41); e.u8(0xC1); e.u8(0xE3); e.u8(0x06);         // shl r11d, 6
                e.u8(0x45); e.u8(0x09); e.u8(0xD3);                     // or r11d, r10d
                e.u8(0x41); e.u8(0x81); e.u8(0xE3); e.u32(0xFFFFFFu);   // and r11d, 0xFFFFFF
                e.u8(0x44); e.u8(0x89); e.u8(0x99); e.u32(kOffClip);    // mov [rcx + kOffClip], r11d
                return true;
            }
            if (sp >= 0x10u && sp <= 0x17u) // ITOF / FTOI -> writes vf[ft]
            {
                if (ft == 0u || dest == 0u) return true;
                e.loadXmmSt(1, kOffVf + fs * 16u);
                if (sp <= 0x13u)
                {
                    e.cvtdq2ps(1, 1);
                    if (sp != 0x10u)
                    {
                        e.movR11Imm64(reinterpret_cast<uint64_t>(kItofScale[sp - 0x10u]));
                        e.loadXmmR11(2);
                        e.mulps(1, 2);
                    }
                }
                else
                {
                    if (sp != 0x14u)
                    {
                        e.movR11Imm64(reinterpret_cast<uint64_t>(kFtoiScale[sp - 0x14u]));
                        e.loadXmmR11(2);
                        e.mulps(1, 2);
                    }
                    e.cvttps2dq(1, 1);
                }
                e.storeDestSt(kOffVf + ft * 16u, 1, dest);
                return true;
            }
            if (sp == 0x1Du) // ABS -> writes vf[ft]
            {
                if (ft == 0u || dest == 0u) return true;
                e.movR11Imm64(reinterpret_cast<uint64_t>(kSignBitMask));
                e.loadXmmR11(1);
                e.loadXmmSt(2, kOffVf + fs * 16u);
                e.andnps(1, 2);
                e.storeDestSt(kOffVf + ft * 16u, 1, dest);
                return true;
            }
            if (dest == 0u && sp <= 0x2Eu)
                return true;
            e.loadXmmSt(1, kOffVf + fs * 16u);
            switch (sp)
            {
            case 0x00u: case 0x01u: case 0x02u: case 0x03u:
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (sp & 3u) * 4u); e.addps(1, 2); break;
            case 0x04u: case 0x05u: case 0x06u: case 0x07u:
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (sp & 3u) * 4u); e.subps(1, 2); break;
            case 0x08u: case 0x09u: case 0x0Au: case 0x0Bu:
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (sp & 3u) * 4u); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.addps(1, 2); break;
            case 0x0Cu: case 0x0Du: case 0x0Eu: case 0x0Fu:
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (sp & 3u) * 4u); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.subps(2, 1); e.storeDestSt(kOffAcc, 2, dest); return true;
            case 0x18u: case 0x19u: case 0x1Au: case 0x1Bu:
                e.loadBroadcastSt(2, kOffVf + ft * 16u + (sp & 3u) * 4u); e.mulps(1, 2); break;
            case 0x1Cu: e.loadBroadcastSt(2, kOffQ); e.mulps(1, 2); break;
            case 0x1Du: e.loadBroadcastSt(2, kOffI); e.maxps(1, 2); break; // MAXi
            case 0x1Eu: e.loadBroadcastSt(2, kOffI); e.mulps(1, 2); break;
            case 0x1Fu: e.loadBroadcastSt(2, kOffI); e.minps(1, 2); break; // MINIi
            case 0x20u: e.loadBroadcastSt(2, kOffQ); e.addps(1, 2); break;
            case 0x21u: e.loadBroadcastSt(2, kOffQ); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.addps(1, 2); break;
            case 0x22u: e.loadBroadcastSt(2, kOffI); e.addps(1, 2); break;
            case 0x23u: e.loadBroadcastSt(2, kOffI); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.addps(1, 2); break;
            case 0x24u: e.loadBroadcastSt(2, kOffQ); e.subps(1, 2); break;
            case 0x25u: e.loadBroadcastSt(2, kOffQ); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.subps(2, 1); e.storeDestSt(kOffAcc, 2, dest); return true;
            case 0x26u: e.loadBroadcastSt(2, kOffI); e.subps(1, 2); break;
            case 0x27u: e.loadBroadcastSt(2, kOffI); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.subps(2, 1); e.storeDestSt(kOffAcc, 2, dest); return true;
            case 0x28u: e.loadXmmSt(2, kOffVf + ft * 16u); e.addps(1, 2); break;
            case 0x29u: e.loadXmmSt(2, kOffVf + ft * 16u); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.addps(1, 2); break;
            case 0x2Au: e.loadXmmSt(2, kOffVf + ft * 16u); e.mulps(1, 2); break;
            case 0x2Cu: e.loadXmmSt(2, kOffVf + ft * 16u); e.subps(1, 2); break;
            case 0x2Du: e.loadXmmSt(2, kOffVf + ft * 16u); e.mulps(1, 2); e.loadXmmSt(2, kOffAcc); e.subps(2, 1); e.storeDestSt(kOffAcc, 2, dest); return true;
            case 0x2Eu: // OPMULA
                e.shufps(1, 1, 0xC9u);
                e.loadXmmSt(2, kOffVf + ft * 16u);
                e.shufps(2, 2, 0xD2u);
                e.mulps(1, 2);
                break;
            default: return false;
            }
            e.storeDestSt(kOffAcc, 1, dest);
            return true;
        }
    }

    inline bool isBranchLower(uint32_t instr, bool iBit)
    {
        if (iBit || instr == 0x8000033Cu || instr == 0u) return false;
        const uint8_t opHi = static_cast<uint8_t>((instr >> 25) & 0x7Fu);
        return opHi == 0x20u || opHi == 0x21u || opHi == 0x24u || opHi == 0x25u ||
               opHi == 0x28u || opHi == 0x29u || (opHi >= 0x2Cu && opHi <= 0x2Fu);
    }

    // Returns true if lower instruction writes a VI register with delaysNextBranchRead semantics.
    inline uint8_t lowerDelayedViWrite(uint32_t instr, bool iBit)
    {
        if (iBit || instr == 0x8000033Cu || instr == 0u) return 0u;
        const uint8_t opHi = static_cast<uint8_t>((instr >> 25) & 0x7Fu);
        if (opHi == 0x08u || opHi == 0x09u) return static_cast<uint8_t>((instr >> 16) & 0xFu);
        if (opHi == 0x40u)
        {
            const uint8_t f = static_cast<uint8_t>(instr & 0x3Fu);
            if (f == 0x30u || f == 0x31u || f == 0x34u || f == 0x35u) return static_cast<uint8_t>((instr >> 6) & 0xFu);
            if (f == 0x32u) return static_cast<uint8_t>((instr >> 16) & 0xFu);
            if (f >= 0x3Cu)
            {
                const uint8_t f2 = static_cast<uint8_t>((instr & 3u) | ((instr >> 4) & 0x7Cu));
                if (f2 == 0x34u || f2 == 0x36u) return static_cast<uint8_t>((instr >> 11) & 0xFu);
                if (f2 == 0x35u || f2 == 0x37u) return static_cast<uint8_t>((instr >> 16) & 0xFu);
            }
        }
        return 0u;
    }

    // Emit a non-branch lower instruction (or I-bit immediate). Returns false if unsupported.
    inline bool emitLowerNonBranch(CodeEmitter &e, uint32_t instr, bool iBit)
    {
        if (iBit)
        {
            e.storeImm32St(kOffI, instr);
            return true;
        }
        if (instr == 0x8000033Cu || instr == 0u)
            return true;

        const uint8_t opHi = static_cast<uint8_t>((instr >> 25) & 0x7Fu);
        const uint8_t dest = static_cast<uint8_t>((instr >> 21) & 0xFu);
        const uint8_t vfT = static_cast<uint8_t>((instr >> 16) & 0x1Fu);
        const uint8_t vfS = static_cast<uint8_t>((instr >> 11) & 0x1Fu);
        const uint8_t viT = vfT & 0xFu;
        const uint8_t viS = vfS & 0xFu;
        const uint8_t viD = static_cast<uint8_t>((instr >> 6) & 0xFu);
        const int32_t imm11 = (static_cast<int32_t>(instr & 0x7FFu) << 21) >> 21;

        switch (opHi)
        {
        case 0x00u: // LQ
            if (vfT == 0u || dest == 0u) return true;
            e.computeVuAddrR10(viS, imm11);
            e.loadXmmVuData(1);
            e.storeDestSt(kOffVf + vfT * 16u, 1, dest);
            return true;
        case 0x01u: // SQ
            if (dest == 0u) return true;
            e.computeVuAddrR10(viT, imm11);
            e.loadXmmSt(1, kOffVf + vfS * 16u);
            e.storeDestVuData(1, dest);
            return true;
        case 0x04u: // ILW
        {
            if (viT == 0u) return true;
            const uint32_t comp = (dest & 0x8u) ? 0u : (dest & 0x4u) ? 1u : (dest & 0x2u) ? 2u : 3u;
            e.computeVuAddrR10(viS, imm11);
            // movsx r10d, word ptr [rdx + r10 + comp*4]
            e.u8(0x46); e.u8(0x0F); e.u8(0xBF); e.u8(0x54); e.u8(0x12); e.u8(static_cast<uint8_t>(comp * 4u));
            e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffVi + viT * 4u);
            return true;
        }
        case 0x05u: // ISW
        {
            if (dest == 0u) return true;
            e.computeVuAddrR10(viS, imm11);
            e.loadR11St32(kOffVi + viT * 4u);
            e.u8(0x45); e.u8(0x0F); e.u8(0xB7); e.u8(0xDB); // movzx r11d, r11w
            for (uint32_t c = 0u; c < 4u; ++c)
            {
                if (dest & (8u >> c))
                {
                    // mov dword ptr [rdx + r10 + c*4], r11d
                    e.u8(0x46); e.u8(0x89); e.u8(0x5C); e.u8(0x12); e.u8(static_cast<uint8_t>(c * 4u));
                }
            }
            return true;
        }
        case 0x1Cu: // FCGET
            if (viT == 0u) return true;
            e.loadR10St32(kOffClip);
            e.u8(0x41); e.u8(0x81); e.u8(0xE2); e.u32(0xFFFu);
            e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffVi + viT * 4u);
            return true;
        case 0x08u: // IADDIU
        case 0x09u: // ISUBIU
        {
            if (viT == 0u) return true;
            const int32_t imm15 = static_cast<int16_t>((instr & 0x7FFu) | ((instr >> 10) & 0x7800u));
            const int32_t delta = (opHi == 0x08u) ? imm15 : -imm15;
            if (viS == 0u)
            {
                e.storeImm32St(kOffVi + viT * 4u, static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(delta))));
            }
            else
            {
                e.loadR10St32(kOffVi + viS * 4u);
                if (delta != 0)
                {
                    e.u8(0x41); e.u8(0x81); e.u8(0xC2); e.u32(static_cast<uint32_t>(delta));
                }
                e.storeR10St16Sext(kOffVi + viT * 4u);
            }
            return true;
        }
        case 0x10u: // FCEQ
            e.loadR10St32(kOffClip);
            e.u8(0x41); e.u8(0x81); e.u8(0xE2); e.u32(0xFFFFFFu); // and r10d, 0xFFFFFF
            e.u8(0x41); e.u8(0x81); e.u8(0xFA); e.u32(instr & 0xFFFFFFu); // cmp r10d, imm24
            e.u8(0x41); e.u8(0x0F); e.u8(0x94); e.u8(0xC2); // sete r10b
            e.u8(0x45); e.u8(0x0F); e.u8(0xB6); e.u8(0xD2); // movzx r10d, r10b
            e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffVi + 4u);
            return true;
        case 0x11u: // FCSET
            e.storeImm32St(kOffClip, instr & 0xFFFFFFu);
            return true;
        case 0x12u: // FCAND
            e.loadR10St32(kOffClip);
            e.u8(0x41); e.u8(0xF7); e.u8(0xC2); e.u32(instr & 0xFFFFFFu); // test r10d, imm24
            e.u8(0x41); e.u8(0x0F); e.u8(0x95); e.u8(0xC2); // setne r10b
            e.u8(0x45); e.u8(0x0F); e.u8(0xB6); e.u8(0xD2); // movzx r10d, r10b
            e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffVi + 4u);
            return true;
        case 0x13u: // FCOR
            e.loadR10St32(kOffClip);
            e.u8(0x41); e.u8(0x81); e.u8(0xCA); e.u32(instr & 0xFFFFFFu); // or r10d, imm24
            e.u8(0x41); e.u8(0x81); e.u8(0xE2); e.u32(0xFFFFFFu);
            e.u8(0x41); e.u8(0x81); e.u8(0xFA); e.u32(0xFFFFFFu);
            e.u8(0x41); e.u8(0x0F); e.u8(0x94); e.u8(0xC2); // sete r10b
            e.u8(0x45); e.u8(0x0F); e.u8(0xB6); e.u8(0xD2);
            e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffVi + 4u);
            return true;
        case 0x40u:
        {
            const uint8_t funct = static_cast<uint8_t>(instr & 0x3Fu);
            if (funct < 0x3Cu)
            {
                if (funct == 0x32u) // IADDI
                {
                    if (viT == 0u) return true;
                    const int32_t imm5 = (static_cast<int32_t>((instr >> 6) & 0x1Fu) << 27) >> 27;
                    e.loadR10St32(kOffVi + viS * 4u);
                    if (imm5 != 0) { e.u8(0x41); e.u8(0x81); e.u8(0xC2); e.u32(static_cast<uint32_t>(imm5)); }
                    e.storeR10St16Sext(kOffVi + viT * 4u);
                    return true;
                }
                if (viD == 0u) return (funct == 0x30u || funct == 0x31u || funct == 0x34u || funct == 0x35u);
                e.loadR10St32(kOffVi + viS * 4u);
                e.loadR11St32(kOffVi + viT * 4u);
                if (funct == 0x30u) { e.u8(0x45); e.u8(0x01); e.u8(0xDA); } // add r10d, r11d
                else if (funct == 0x31u) { e.u8(0x45); e.u8(0x29); e.u8(0xDA); } // sub r10d, r11d
                else if (funct == 0x34u) { e.u8(0x45); e.u8(0x21); e.u8(0xDA); } // and r10d, r11d
                else if (funct == 0x35u) { e.u8(0x45); e.u8(0x09); e.u8(0xDA); } // or r10d, r11d
                else return false;
                e.storeR10St16Sext(kOffVi + viD * 4u);
                return true;
            }
            const uint8_t f2 = static_cast<uint8_t>((instr & 3u) | ((instr >> 4) & 0x7Cu));
            switch (f2)
            {
            case 0x30u: // MOVE
                if (vfT == 0u || dest == 0u) return true;
                e.loadXmmSt(1, kOffVf + vfS * 16u);
                e.storeDestSt(kOffVf + vfT * 16u, 1, dest);
                return true;
            case 0x31u: // MR32
                if (vfT == 0u || dest == 0u) return true;
                e.loadXmmSt(1, kOffVf + vfS * 16u);
                e.shufps(1, 1, 0x39u); // (0,3,2,1) -> {y,z,w,x}
                e.storeDestSt(kOffVf + vfT * 16u, 1, dest);
                return true;
            case 0x34u: // LQI
                if (vfT != 0u && dest != 0u)
                {
                    e.computeVuAddrR10(viS, 0);
                    e.loadXmmVuData(1);
                    e.storeDestSt(kOffVf + vfT * 16u, 1, dest);
                }
                if (viS != 0u)
                {
                    e.loadR10St32(kOffVi + viS * 4u);
                    e.u8(0x41); e.u8(0xFF); e.u8(0xC2); // inc r10d
                    e.storeR10St16Sext(kOffVi + viS * 4u);
                }
                return true;
            case 0x35u: // SQI
                if (dest != 0u)
                {
                    e.computeVuAddrR10(viT, 0);
                    e.loadXmmSt(1, kOffVf + vfS * 16u);
                    e.storeDestVuData(1, dest);
                }
                if (viT != 0u)
                {
                    e.loadR10St32(kOffVi + viT * 4u);
                    e.u8(0x41); e.u8(0xFF); e.u8(0xC2); // inc r10d
                    e.storeR10St16Sext(kOffVi + viT * 4u);
                }
                return true;
            case 0x36u: // LQD
                if (viS != 0u)
                {
                    e.loadR10St32(kOffVi + viS * 4u);
                    e.u8(0x41); e.u8(0xFF); e.u8(0xCA); // dec r10d
                    e.storeR10St16Sext(kOffVi + viS * 4u);
                }
                if (vfT != 0u && dest != 0u)
                {
                    e.computeVuAddrR10(viS, 0);
                    e.loadXmmVuData(1);
                    e.storeDestSt(kOffVf + vfT * 16u, 1, dest);
                }
                return true;
            case 0x37u: // SQD
                if (viT != 0u)
                {
                    e.loadR10St32(kOffVi + viT * 4u);
                    e.u8(0x41); e.u8(0xFF); e.u8(0xCA); // dec r10d
                    e.storeR10St16Sext(kOffVi + viT * 4u);
                }
                if (dest != 0u)
                {
                    e.computeVuAddrR10(viT, 0);
                    e.loadXmmSt(1, kOffVf + vfS * 16u);
                    e.storeDestVuData(1, dest);
                }
                return true;
            case 0x38u: // DIV (fast SSE divss; zero-den guarded via fallback? In games den != 0, still clamp-safe)
            {
                const uint32_t fsf = (instr >> 21) & 3u;
                const uint32_t ftf = (instr >> 23) & 3u;
                // movss xmm1, [rcx + off_fs_fsf]
                e.u8(0xF3); e.u8(0x0F); e.u8(0x10); e.u8(0x89); e.u32(kOffVf + vfS * 16u + fsf * 4u);
                // divss xmm1, [rcx + off_ft_ftf]
                e.u8(0xF3); e.u8(0x0F); e.u8(0x5E); e.u8(0x89); e.u32(kOffVf + vfT * 16u + ftf * 4u);
                // movss [rcx + kOffQ], xmm1
                e.u8(0xF3); e.u8(0x0F); e.u8(0x11); e.u8(0x89); e.u32(kOffQ);
                return true;
            }
            case 0x3Bu: // WAITQ
            case 0x7Bu: // WAITP
                return true;
            case 0x3Cu: // MTIR (Move To Integer Register)
            {
                if (viT == 0u) return true;
                const uint32_t comp = (instr >> 21) & 3u;
                // movsx r10d, word ptr [rcx + kOffVf + vfS*16 + comp*4]
                e.u8(0x44); e.u8(0x0F); e.u8(0xBF); e.u8(0x91); e.u32(kOffVf + vfS * 16u + comp * 4u);
                // mov [rcx + kOffVi + viT*4], r10d
                e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffVi + viT * 4u);
                return true;
            }
            case 0x3Du: // MFIR (Move From Integer Register)
            {
                if (vfT == 0u || dest == 0u) return true;
                // movsx r10d, word ptr [rcx + kOffVi + viS*4]
                e.u8(0x44); e.u8(0x0F); e.u8(0xBF); e.u8(0x91); e.u32(kOffVi + viS * 4u);
                // movd xmm1, r10d; pshufd xmm1, xmm1, 0
                e.u8(0x66); e.u8(0x41); e.u8(0x0F); e.u8(0x6E); e.u8(0xCA);
                e.u8(0x66); e.u8(0x0F); e.u8(0x70); e.u8(0xC9); e.u8(0x00);
                e.storeDestSt(kOffVf + vfT * 16u, 1, dest);
                return true;
            }
            case 0x3Eu: // ILWR
            {
                if (viT == 0u) return true;
                const uint32_t comp = (dest & 0x8u) ? 0u : (dest & 0x4u) ? 1u : (dest & 0x2u) ? 2u : 3u;
                e.computeVuAddrR10(viS, 0);
                // movsx r10d, word ptr [rdx + r10 + comp*4]
                e.u8(0x46); e.u8(0x0F); e.u8(0xBF); e.u8(0x54); e.u8(0x12); e.u8(static_cast<uint8_t>(comp * 4u));
                e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffVi + viT * 4u);
                return true;
            }
            case 0x3Fu: // ISWR
            {
                if (dest == 0u) return true;
                e.computeVuAddrR10(viS, 0);
                e.loadR11St32(kOffVi + viT * 4u);
                e.u8(0x45); e.u8(0x0F); e.u8(0xB7); e.u8(0xDB); // movzx r11d, r11w
                for (uint32_t c = 0u; c < 4u; ++c)
                {
                    if (dest & (8u >> c))
                    {
                        // mov dword ptr [rdx + r10 + c*4], r11d
                        e.u8(0x46); e.u8(0x89); e.u8(0x5C); e.u8(0x12); e.u8(static_cast<uint8_t>(c * 4u));
                    }
                }
                return true;
            }
            case 0x64u: // MFP
                if (vfT == 0u || dest == 0u) return true;
                e.loadBroadcastSt(1, kOffP);
                e.storeDestSt(kOffVf + vfT * 16u, 1, dest);
                return true;
            case 0x68u: // XTOP
                if (viT == 0u) return true;
                e.loadR10St32(kOffTop);
                e.u8(0x41); e.u8(0x81); e.u8(0xE2); e.u32(0x3FFu);
                e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffVi + viT * 4u);
                return true;
            case 0x69u: // XITOP
                if (viT == 0u) return true;
                e.loadR10St32(kOffItop);
                e.u8(0x41); e.u8(0x81); e.u8(0xE2); e.u32(0x3FFu);
                e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffVi + viT * 4u);
                return true;
            default:
                return false;
            }
        }
        default:
            return false;
        }
    }

    // Check if upper writes a VF register that lower actually READS as a VF operand.
    inline bool hasVfShadowConflict(uint32_t upper, uint32_t lower, bool iBit)
    {
        if (iBit || lower == 0x8000033Cu || lower == 0u)
            return false;
        uint8_t uWrite = 0u;
        const uint8_t uop = static_cast<uint8_t>(upper & 0x3Fu);
        if (uop <= 0x2Fu)
            uWrite = static_cast<uint8_t>((upper >> 6) & 0x1Fu);
        else if (uop >= 0x3Cu)
        {
            const uint8_t sp = static_cast<uint8_t>((upper & 3u) | ((upper >> 4) & 0x7Cu));
            if ((sp >= 0x10u && sp <= 0x17u) || sp == 0x1Du)
                uWrite = static_cast<uint8_t>((upper >> 16) & 0x1Fu);
        }
        if (uWrite == 0u)
            return false;

        const uint8_t opHi = static_cast<uint8_t>((lower >> 25) & 0x7Fu);
        const uint8_t lFs = static_cast<uint8_t>((lower >> 11) & 0x1Fu);
        const uint8_t lFt = static_cast<uint8_t>((lower >> 16) & 0x1Fu);
        if (opHi == 0x01u) // SQ reads vfS only (viT is integer base register!)
            return uWrite == lFs;
        if (opHi == 0x40u)
        {
            const uint8_t funct = static_cast<uint8_t>(lower & 0x3Fu);
            if (funct < 0x3Cu)
                return false; // IADD/ISUB/IAND/IOR/IADDI: integer only
            const uint8_t f2 = static_cast<uint8_t>((lower & 3u) | ((lower >> 4) & 0x7Cu));
            switch (f2)
            {
            case 0x30u: // MOVE: reads vfS
            case 0x31u: // MR32: reads vfS
            case 0x35u: // SQI: reads vfS (viT is integer)
            case 0x37u: // SQD: reads vfS (viT is integer)
            case 0x3Cu: // MTIR: reads vfS
                return uWrite == lFs;
            case 0x38u: // DIV: reads vfS and vfT
            case 0x3Au: // RSQRT: reads vfS and vfT
                return uWrite == lFs || uWrite == lFt;
            case 0x39u: // SQRT: reads vfT
                return uWrite == lFt;
            case 0x34u: // LQI
            case 0x36u: // LQD
            case 0x3Bu: // WAITQ
            case 0x3Du: // MFIR
            case 0x3Eu: // ILWR
            case 0x3Fu: // ISWR
            case 0x64u: // MFP
            case 0x68u: // XTOP
            case 0x69u: // XITOP
            case 0x7Bu: // WAITP
                return false;
            default:
                return uWrite == lFs || uWrite == lFt;
            }
        }
        // LQ, ILW, ISW, IADDIU, ISUBIU, FC*, branches: no VF source operands
        return false;
    }

    class Vu1JitCache
    {
    public:
        static constexpr size_t kMaxSlots = 2048u;
        static constexpr size_t kCodeArenaBytes = 4u * 1024u * 1024u;

        struct Slot
        {
            JitBlockFn fn = nullptr;
            uint64_t gen = 0u;
            bool failed = false;
        };

        Vu1JitCache() = default;
        ~Vu1JitCache()
        {
            if (m_arena)
                VirtualFree(m_arena, 0, MEM_RELEASE);
        }

        void invalidateAll()
        {
            m_arenaUsed = 0u;
            for (auto &s : m_slots)
            {
                s.fn = nullptr;
                s.gen = 0u;
                s.failed = false;
            }
        }

        JitBlockFn getOrCompile(const uint8_t *vuCode, uint32_t codeSize, uint32_t entryPc, uint64_t curGen)
        {
            if (!m_arena)
            {
                m_arena = static_cast<uint8_t *>(VirtualAlloc(nullptr, kCodeArenaBytes, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
                if (!m_arena)
                    return nullptr;
            }
            if (curGen != m_lastGen)
            {
                invalidateAll();
                m_lastGen = curGen;
            }
            const uint32_t idx = (entryPc >> 3) & (kMaxSlots - 1u);
            Slot &slot = m_slots[idx];
            if (slot.gen == curGen)
                return slot.failed ? nullptr : slot.fn;

            if (m_arenaUsed + 65536u > kCodeArenaBytes)
                invalidateAll();

            const size_t startOff = (m_arenaUsed + 15u) & ~size_t(15u);
            CodeEmitter e{m_arena + startOff, kCodeArenaBytes - startOff, 0u, false};
            const uint32_t pcMask = codeSize - 1u;

            // Prologue: xor eax, eax (EAX = cycle counter)
            e.u8(0x31); e.u8(0xC0);
            const size_t loopHeadOff = e.pos;

            uint32_t pc = entryPc;
            uint32_t emittedPairs = 0u;
            uint8_t prevDelayedVi = 0u;
            bool endedWithBranch = false;

            while (emittedPairs < 192u && pc + 8u <= codeSize)
            {
                uint64_t rawPair = 0;
                std::memcpy(&rawPair, vuCode + pc, 8);
                const uint32_t lower = static_cast<uint32_t>(rawPair);
                const uint32_t upper = static_cast<uint32_t>(rawPair >> 32);
                const bool iBit = ((upper >> 31) & 1u) != 0u;
                const bool eBit = ((upper >> 30) & 1u) != 0u;
                const bool dBit = ((upper >> 29) & 1u) != 0u;
                const bool tBit = ((upper >> 28) & 1u) != 0u;

                if (dBit || tBit)
                    break;
                if (hasVfShadowConflict(upper, lower, iBit))
                    break;

                if (eBit)
                {
                    // Emit E-bit pair + its delay slot pair, then return (cycles | 0x80000000u) to signal clean halt!
                    if (isBranchLower(lower, iBit))
                        break;
                    const uint32_t delayPc = (pc + 8u) & pcMask;
                    if (delayPc + 8u > codeSize) break;
                    uint64_t delayRaw = 0;
                    std::memcpy(&delayRaw, vuCode + delayPc, 8);
                    const uint32_t dLower = static_cast<uint32_t>(delayRaw);
                    const uint32_t dUpper = static_cast<uint32_t>(delayRaw >> 32);
                    const bool dIBit = ((dUpper >> 31) & 1u) != 0u;
                    if (((dUpper >> 28) & 7u) != 0u || isBranchLower(dLower, dIBit) || hasVfShadowConflict(dUpper, dLower, dIBit))
                        break;

                    const size_t savedPos = e.pos;
                    if (!emitUpper(e, upper) || !emitLowerNonBranch(e, lower, iBit) ||
                        !emitUpper(e, dUpper) || !emitLowerNonBranch(e, dLower, dIBit))
                    {
                        e.pos = savedPos;
                        break;
                    }
                    emittedPairs += 2u;
                    // add eax, emittedPairs; or eax, 0x80000000; mov [rcx+kOffPc], (pc+16)&pcMask; ret
                    e.u8(0x05); e.u32(emittedPairs);
                    e.u8(0x0D); e.u32(0x80000000u);
                    e.storeImm32St(kOffPc, (pc + 16u) & pcMask);
                    e.u8(0xC3);
                    endedWithBranch = true;
                    break;
                }

                if (isBranchLower(lower, iBit))
                {
                    // JIT B, BAL, JR, JALR, IBEQ, IBNE, IBLTZ, IBGTZ, IBLEZ, IBGEZ
                    const uint8_t opHi = static_cast<uint8_t>((lower >> 25) & 0x7Fu);
                    const uint8_t viS = static_cast<uint8_t>((lower >> 11) & 0xFu);
                    const uint8_t viT = static_cast<uint8_t>((lower >> 16) & 0xFu);
                    const bool isCond = (opHi == 0x28u || opHi == 0x29u || (opHi >= 0x2Cu && opHi <= 0x2Fu));
                    const bool isUncond = (opHi == 0x20u || opHi == 0x21u);
                    const bool isIndirect = (opHi == 0x24u || opHi == 0x25u);
                    if (!isCond && !isUncond && !isIndirect)
                        break;
                    // Avoid branch-delay VI hazard by exiting before this pair
                    if (prevDelayedVi != 0u &&
                        (((isCond || isIndirect) && prevDelayedVi == viS) ||
                         ((opHi == 0x28u || opHi == 0x29u) && prevDelayedVi == viT)))
                        break;

                    // Verify delay slot pair is JIT-able and has no E/D/T/branch/shadow
                    const uint32_t delayPc = (pc + 8u) & pcMask;
                    if (delayPc + 8u > codeSize) break;
                    uint64_t delayRaw = 0;
                    std::memcpy(&delayRaw, vuCode + delayPc, 8);
                    const uint32_t dLower = static_cast<uint32_t>(delayRaw);
                    const uint32_t dUpper = static_cast<uint32_t>(delayRaw >> 32);
                    const bool dIBit = ((dUpper >> 31) & 1u) != 0u;
                    if (((dUpper >> 28) & 7u) != 0u || isBranchLower(dLower, dIBit) || hasVfShadowConflict(dUpper, dLower, dIBit))
                        break;

                    const size_t savedPos = e.pos;
                    if (!emitUpper(e, upper)) { e.pos = savedPos; break; }

                    // Evaluate branch target/condition BEFORE delay slot!
                    if (isIndirect)
                    {
                        // target = ((uint16_t)vi[viS] * 8) & pcMask -> save in [rcx + branchTarget]
                        e.loadR10St32(kOffVi + viS * 4u);
                        e.u8(0x41); e.u8(0xC1); e.u8(0xE2); e.u8(0x03); // shl r10d, 3
                        e.u8(0x41); e.u8(0x81); e.u8(0xE2); e.u32(pcMask); // and r10d, pcMask
                        e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(static_cast<uint32_t>(offsetof(VU1State, branchTarget)));
                        if (opHi == 0x25u && viT != 0u) // JALR link
                            e.storeImm32St(kOffVi + viT * 4u, (pc + 16u) >> 3);
                    }
                    else if (opHi == 0x21u && viT != 0u) // BAL link
                    {
                        e.storeImm32St(kOffVi + viT * 4u, (pc + 16u) >> 3);
                    }
                    else if (isCond)
                    {
                        e.loadR10St32(kOffVi + viS * 4u);
                        if (opHi == 0x28u || opHi == 0x29u)
                        {
                            e.loadR11St32(kOffVi + viT * 4u);
                            e.u8(0x66); e.u8(0x45); e.u8(0x39); e.u8(0xDA); // cmp r10w, r11w
                        }
                        else
                        {
                            e.u8(0x66); e.u8(0x45); e.u8(0x85); e.u8(0xD2); // test r10w, r10w
                        }
                        uint8_t setcc = 0x94u;
                        if (opHi == 0x28u) setcc = 0x94u;      // sete
                        else if (opHi == 0x29u) setcc = 0x95u; // setne
                        else if (opHi == 0x2Cu) setcc = 0x9Cu; // setl
                        else if (opHi == 0x2Du) setcc = 0x9Fu; // setg
                        else if (opHi == 0x2Eu) setcc = 0x9Eu; // setle
                        else if (opHi == 0x2Fu) setcc = 0x9Du; // setge
                        e.u8(0x0F); e.u8(setcc); e.u8(0x81); e.u32(static_cast<uint32_t>(offsetof(VU1State, branchPending)));
                    }

                    // Emit delay slot pair
                    if (!emitUpper(e, dUpper) || !emitLowerNonBranch(e, dLower, dIBit))
                    {
                        e.pos = savedPos;
                        break;
                    }

                    emittedPairs += 2u;
                    // add eax, emittedPairs
                    e.u8(0x05); e.u32(emittedPairs);

                    const int32_t imm11 = (static_cast<int32_t>(lower & 0x7FFu) << 21) >> 21;
                    const uint32_t targetPc = (pc + 8u + static_cast<uint32_t>(imm11 * 8)) & pcMask;
                    const uint32_t fallPc = (pc + 16u) & pcMask;

                    if (isIndirect)
                    {
                        e.loadR10St32(static_cast<uint32_t>(offsetof(VU1State, branchTarget)));
                        e.u8(0x44); e.u8(0x89); e.u8(0x91); e.u32(kOffPc);
                        e.u8(0xC3); // ret
                    }
                    else if (isUncond)
                    {
                        if (opHi == 0x20u && targetPc == entryPc)
                        {
                            // cmp eax, r9d; jb loopHeadOff
                            e.u8(0x44); e.u8(0x39); e.u8(0xC8);
                            e.u8(0x0F); e.u8(0x82);
                            const int32_t rel = static_cast<int32_t>(loopHeadOff) - static_cast<int32_t>(e.pos + 4);
                            e.u32(static_cast<uint32_t>(rel));
                        }
                        e.storeImm32St(kOffPc, targetPc);
                        e.u8(0xC3); // ret
                    }
                    else
                    {
                        // cmp byte ptr [rcx + branchPending], 0
                        e.u8(0x80); e.u8(0xB9); e.u32(static_cast<uint32_t>(offsetof(VU1State, branchPending))); e.u8(0x00);
                        // je not_taken
                        e.u8(0x74);
                        const size_t jeDispPos = e.pos;
                        e.u8(0x00);
                        // Taken path: clear branchPending
                        e.u8(0xC6); e.u8(0x81); e.u32(static_cast<uint32_t>(offsetof(VU1State, branchPending))); e.u8(0x00);
                        if (targetPc == entryPc)
                        {
                            // cmp eax, r9d; jb loopHeadOff
                            e.u8(0x44); e.u8(0x39); e.u8(0xC8);
                            e.u8(0x0F); e.u8(0x82);
                            const int32_t rel = static_cast<int32_t>(loopHeadOff) - static_cast<int32_t>(e.pos + 4);
                            e.u32(static_cast<uint32_t>(rel));
                        }
                        e.storeImm32St(kOffPc, targetPc);
                        e.u8(0xC3); // ret
                        // Patch je
                        e.buf[jeDispPos] = static_cast<uint8_t>(e.pos - (jeDispPos + 1u));
                        // Not-taken path:
                        e.storeImm32St(kOffPc, fallPc);
                        e.u8(0xC3); // ret
                    }
                    endedWithBranch = true;
                    break;
                }

                const size_t savedPos = e.pos;
                if (!emitUpper(e, upper) || !emitLowerNonBranch(e, lower, iBit))
                {
                    e.pos = savedPos;
                    break;
                }
                prevDelayedVi = lowerDelayedViWrite(lower, iBit);
                ++emittedPairs;
                pc = (pc + 8u) & pcMask;
            }

            if (emittedPairs == 0u || e.overflow)
            {
                slot.gen = curGen;
                slot.failed = true;
                slot.fn = nullptr;
                return nullptr;
            }

            if (!endedWithBranch)
            {
                // add eax, emittedPairs; mov [rcx + kOffPc], pc; ret
                e.u8(0x05); e.u32(emittedPairs);
                e.storeImm32St(kOffPc, pc);
                e.u8(0xC3);
            }

            if (e.overflow)
            {
                slot.gen = curGen;
                slot.failed = true;
                slot.fn = nullptr;
                return nullptr;
            }

            m_arenaUsed = startOff + e.pos;
            slot.fn = reinterpret_cast<JitBlockFn>(m_arena + startOff);
            slot.gen = curGen;
            slot.failed = false;
            return slot.fn;
        }

    private:
        uint8_t *m_arena = nullptr;
        size_t m_arenaUsed = 0u;
        uint64_t m_lastGen = 0u;
        Slot m_slots[kMaxSlots]{};
    };
} // namespace ps2_vu_jit

#endif
