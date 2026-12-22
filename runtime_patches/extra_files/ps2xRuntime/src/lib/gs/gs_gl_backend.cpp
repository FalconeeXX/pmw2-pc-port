#include "runtime/gs/gs_gl_backend.h"
#include "runtime/gs/ps2_gs_memory.h"
#include "runtime/gs/pmw2_hd_textures.h"
#include "pmw2_graphics_config.h"
#include "pmw2_perf_tap.h"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <thread>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <GL/gl.h>

namespace
{
    using GLchar = char;
    using GLsizeiptr = ptrdiff_t;

    constexpr GLenum kGL_ARRAY_BUFFER = 0x8892;
    constexpr GLenum kGL_STREAM_DRAW = 0x88E0;
constexpr GLenum kGL_DYNAMIC_DRAW = 0x88E8;
    constexpr GLenum kGL_FRAGMENT_SHADER = 0x8B30;
    constexpr GLenum kGL_VERTEX_SHADER = 0x8B31;
    constexpr GLenum kGL_COMPILE_STATUS = 0x8B81;
    constexpr GLenum kGL_LINK_STATUS = 0x8B82;
    constexpr GLenum kGL_FRAMEBUFFER = 0x8D40;
    constexpr GLenum kGL_COLOR_ATTACHMENT0 = 0x8CE0;
    constexpr GLenum kGL_DEPTH_ATTACHMENT = 0x8D00;
    constexpr GLenum kGL_DEPTH_COMPONENT32F = 0x8CAC;
    constexpr GLenum kGL_CLAMP_TO_EDGE = 0x812F;
    constexpr GLenum kGL_TEXTURE0 = 0x84C0;
    constexpr GLenum kGL_FUNC_ADD = 0x8006;
    constexpr GLenum kGL_FUNC_SUBTRACT = 0x800A;
    constexpr GLenum kGL_FUNC_REVERSE_SUBTRACT = 0x800B;
    constexpr GLenum kGL_CONSTANT_ALPHA = 0x8003;
    constexpr GLenum kGL_ONE_MINUS_CONSTANT_ALPHA = 0x8004;
    constexpr GLenum kGL_FRAMEBUFFER_BINDING = 0x8CA6;
    constexpr GLenum kGL_CURRENT_PROGRAM = 0x8B8D;
    constexpr GLenum kGL_VERTEX_ARRAY_BINDING = 0x85B5;
    constexpr GLenum kGL_ARRAY_BUFFER_BINDING = 0x8894;
    constexpr GLenum kGL_ACTIVE_TEXTURE = 0x84E0;
    constexpr GLenum kGL_TEXTURE_MAX_ANISOTROPY_EXT = 0x84FE;
    constexpr GLenum kGL_MAX_TEXTURE_MAX_ANISOTROPY_EXT = 0x84FF;

    using PFNGLGENFRAMEBUFFERSPROC = void(APIENTRY *)(GLsizei, GLuint *);
    using PFNGLDELETEFRAMEBUFFERSPROC = void(APIENTRY *)(GLsizei, const GLuint *);
    using PFNGLBINDFRAMEBUFFERPROC = void(APIENTRY *)(GLenum, GLuint);
    using PFNGLFRAMEBUFFERTEXTURE2DPROC = void(APIENTRY *)(GLenum, GLenum, GLenum, GLuint, GLint);
    using PFNGLCHECKFRAMEBUFFERSTATUSPROC = GLenum(APIENTRY *)(GLenum);
    using PFNGLCREATESHADERPROC = GLuint(APIENTRY *)(GLenum);
    using PFNGLSHADERSOURCEPROC = void(APIENTRY *)(GLuint, GLsizei, const GLchar *const *, const GLint *);
    using PFNGLCOMPILESHADERPROC = void(APIENTRY *)(GLuint);
    using PFNGLGETSHADERIVPROC = void(APIENTRY *)(GLuint, GLenum, GLint *);
    using PFNGLGETSHADERINFOLOGPROC = void(APIENTRY *)(GLuint, GLsizei, GLsizei *, GLchar *);
    using PFNGLDELETESHADERPROC = void(APIENTRY *)(GLuint);
    using PFNGLCREATEPROGRAMPROC = GLuint(APIENTRY *)();
    using PFNGLATTACHSHADERPROC = void(APIENTRY *)(GLuint, GLuint);
    using PFNGLLINKPROGRAMPROC = void(APIENTRY *)(GLuint);
    using PFNGLGETPROGRAMIVPROC = void(APIENTRY *)(GLuint, GLenum, GLint *);
    using PFNGLGETPROGRAMINFOLOGPROC = void(APIENTRY *)(GLuint, GLsizei, GLsizei *, GLchar *);
    using PFNGLUSEPROGRAMPROC = void(APIENTRY *)(GLuint);
    using PFNGLDELETEPROGRAMPROC = void(APIENTRY *)(GLuint);
    using PFNGLGETUNIFORMLOCATIONPROC = GLint(APIENTRY *)(GLuint, const GLchar *);
    using PFNGLUNIFORM1IPROC = void(APIENTRY *)(GLint, GLint);
    using PFNGLUNIFORM1FPROC = void(APIENTRY *)(GLint, GLfloat);
    using PFNGLUNIFORM2FPROC = void(APIENTRY *)(GLint, GLfloat, GLfloat);
    using PFNGLUNIFORM3FPROC = void(APIENTRY *)(GLint, GLfloat, GLfloat, GLfloat);
    using PFNGLUNIFORM4FPROC = void(APIENTRY *)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
    using PFNGLUNIFORM2IPROC = void(APIENTRY *)(GLint, GLint, GLint);
    using PFNGLUNIFORM3IPROC = void(APIENTRY *)(GLint, GLint, GLint, GLint);
    using PFNGLGENVERTEXARRAYSPROC = void(APIENTRY *)(GLsizei, GLuint *);
    using PFNGLDELETEVERTEXARRAYSPROC = void(APIENTRY *)(GLsizei, const GLuint *);
    using PFNGLBINDVERTEXARRAYPROC = void(APIENTRY *)(GLuint);
    using PFNGLGENBUFFERSPROC = void(APIENTRY *)(GLsizei, GLuint *);
    using PFNGLDELETEBUFFERSPROC = void(APIENTRY *)(GLsizei, const GLuint *);
    using PFNGLBINDBUFFERPROC = void(APIENTRY *)(GLenum, GLuint);
    using PFNGLBUFFERDATAPROC = void(APIENTRY *)(GLenum, GLsizeiptr, const void *, GLenum);
    using PFNGLBUFFERSUBDATAPROC = void(APIENTRY *)(GLenum, GLsizeiptr, GLsizeiptr, const void *);
    using PFNGLENABLEVERTEXATTRIBARRAYPROC = void(APIENTRY *)(GLuint);
    using PFNGLVERTEXATTRIBPOINTERPROC = void(APIENTRY *)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
    using PFNGLACTIVETEXTUREPROC = void(APIENTRY *)(GLenum);
    using PFNGLBLENDEQUATIONSEPARATEPROC = void(APIENTRY *)(GLenum, GLenum);
    using PFNGLBLENDFUNCSEPARATEPROC = void(APIENTRY *)(GLenum, GLenum, GLenum, GLenum);
    using PFNGLBLENDCOLORPROC = void(APIENTRY *)(GLfloat, GLfloat, GLfloat, GLfloat);
    using PFNGLGENERATEMIPMAPPROC = void(APIENTRY *)(GLenum);

    struct GlProcs
    {
        bool loaded = false;
        PFNGLGENFRAMEBUFFERSPROC glGenFramebuffers = nullptr;
        PFNGLDELETEFRAMEBUFFERSPROC glDeleteFramebuffers = nullptr;
        PFNGLBINDFRAMEBUFFERPROC glBindFramebuffer = nullptr;
        PFNGLFRAMEBUFFERTEXTURE2DPROC glFramebufferTexture2D = nullptr;
        PFNGLCHECKFRAMEBUFFERSTATUSPROC glCheckFramebufferStatus = nullptr;
        PFNGLCREATESHADERPROC glCreateShader = nullptr;
        PFNGLSHADERSOURCEPROC glShaderSource = nullptr;
        PFNGLCOMPILESHADERPROC glCompileShader = nullptr;
        PFNGLGETSHADERIVPROC glGetShaderiv = nullptr;
        PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog = nullptr;
        PFNGLDELETESHADERPROC glDeleteShader = nullptr;
        PFNGLCREATEPROGRAMPROC glCreateProgram = nullptr;
        PFNGLATTACHSHADERPROC glAttachShader = nullptr;
        PFNGLLINKPROGRAMPROC glLinkProgram = nullptr;
        PFNGLGETPROGRAMIVPROC glGetProgramiv = nullptr;
        PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog = nullptr;
        PFNGLUSEPROGRAMPROC glUseProgram = nullptr;
        PFNGLDELETEPROGRAMPROC glDeleteProgram = nullptr;
        PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation = nullptr;
        PFNGLUNIFORM1IPROC glUniform1i = nullptr;
        PFNGLUNIFORM1FPROC glUniform1f = nullptr;
        PFNGLUNIFORM2FPROC glUniform2f = nullptr;
        PFNGLUNIFORM3FPROC glUniform3f = nullptr;
        PFNGLUNIFORM4FPROC glUniform4f = nullptr;
        PFNGLUNIFORM2IPROC glUniform2i = nullptr;
        PFNGLUNIFORM3IPROC glUniform3i = nullptr;
        PFNGLGENVERTEXARRAYSPROC glGenVertexArrays = nullptr;
        PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays = nullptr;
        PFNGLBINDVERTEXARRAYPROC glBindVertexArray = nullptr;
        PFNGLGENBUFFERSPROC glGenBuffers = nullptr;
        PFNGLDELETEBUFFERSPROC glDeleteBuffers = nullptr;
        PFNGLBINDBUFFERPROC glBindBuffer = nullptr;
        PFNGLBUFFERDATAPROC glBufferData = nullptr;
        PFNGLBUFFERSUBDATAPROC glBufferSubData = nullptr;
        PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray = nullptr;
        PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer = nullptr;
        PFNGLACTIVETEXTUREPROC glActiveTexture = nullptr;
        PFNGLBLENDEQUATIONSEPARATEPROC glBlendEquationSeparate = nullptr;
        PFNGLBLENDFUNCSEPARATEPROC glBlendFuncSeparate = nullptr;
        PFNGLBLENDCOLORPROC glBlendColor = nullptr;
        PFNGLGENERATEMIPMAPPROC glGenerateMipmap = nullptr;

        template <typename T>
        static bool loadProc(T &fn, const char *name)
        {
            // Some drivers return 1, 2, 3 or -1 instead of null for a missing function.
            const auto address = reinterpret_cast<intptr_t>(wglGetProcAddress(name));
            fn = (address >= -1 && address <= 3) ? nullptr : reinterpret_cast<T>(address);
            return fn != nullptr;
        }

        bool load()
        {
            if (loaded)
                return true;
            bool ok = true;
            ok &= loadProc(glGenFramebuffers, "glGenFramebuffers");
            ok &= loadProc(glDeleteFramebuffers, "glDeleteFramebuffers");
            ok &= loadProc(glBindFramebuffer, "glBindFramebuffer");
            ok &= loadProc(glFramebufferTexture2D, "glFramebufferTexture2D");
            ok &= loadProc(glCreateShader, "glCreateShader");
            ok &= loadProc(glShaderSource, "glShaderSource");
            ok &= loadProc(glCompileShader, "glCompileShader");
            ok &= loadProc(glGetShaderiv, "glGetShaderiv");
            ok &= loadProc(glGetShaderInfoLog, "glGetShaderInfoLog");
            ok &= loadProc(glDeleteShader, "glDeleteShader");
            ok &= loadProc(glCreateProgram, "glCreateProgram");
            ok &= loadProc(glAttachShader, "glAttachShader");
            ok &= loadProc(glLinkProgram, "glLinkProgram");
            ok &= loadProc(glGetProgramiv, "glGetProgramiv");
            ok &= loadProc(glGetProgramInfoLog, "glGetProgramInfoLog");
            ok &= loadProc(glUseProgram, "glUseProgram");
            ok &= loadProc(glDeleteProgram, "glDeleteProgram");
            ok &= loadProc(glGetUniformLocation, "glGetUniformLocation");
            ok &= loadProc(glUniform1i, "glUniform1i");
            ok &= loadProc(glUniform1f, "glUniform1f");
            ok &= loadProc(glUniform2f, "glUniform2f");
            ok &= loadProc(glUniform3f, "glUniform3f");
            ok &= loadProc(glUniform4f, "glUniform4f");
            ok &= loadProc(glUniform2i, "glUniform2i");
            ok &= loadProc(glUniform3i, "glUniform3i");
            ok &= loadProc(glGenVertexArrays, "glGenVertexArrays");
            ok &= loadProc(glDeleteVertexArrays, "glDeleteVertexArrays");
            ok &= loadProc(glBindVertexArray, "glBindVertexArray");
            ok &= loadProc(glGenBuffers, "glGenBuffers");
            ok &= loadProc(glDeleteBuffers, "glDeleteBuffers");
            ok &= loadProc(glBindBuffer, "glBindBuffer");
            ok &= loadProc(glBufferData, "glBufferData");
            ok &= loadProc(glBufferSubData, "glBufferSubData");
            ok &= loadProc(glEnableVertexAttribArray, "glEnableVertexAttribArray");
            ok &= loadProc(glVertexAttribPointer, "glVertexAttribPointer");
            ok &= loadProc(glActiveTexture, "glActiveTexture");
            ok &= loadProc(glBlendEquationSeparate, "glBlendEquationSeparate");
            ok &= loadProc(glBlendFuncSeparate, "glBlendFuncSeparate");
            ok &= loadProc(glBlendColor, "glBlendColor");
            loadProc(glGenerateMipmap, "glGenerateMipmap"); // optional
            loadProc(glCheckFramebufferStatus, "glCheckFramebufferStatus"); // diagnostics only
            loaded = ok;
            return ok;
        }
    };

    GlProcs g_gl;
    // Both regular textures and direct video frames are tightly packed CPU RGBA.
    // Preserve the caller's pixel transfer state, including on early return.
    struct UploadScope {
        GLint unit, buffer, row, skipX, skipY, align;
        UploadScope() {
            glGetIntegerv(kGL_ACTIVE_TEXTURE, &unit);
            glGetIntegerv(0x88EF, &buffer); // GL_PIXEL_UNPACK_BUFFER_BINDING
            glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row);
            glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &skipX);
            glGetIntegerv(GL_UNPACK_SKIP_ROWS, &skipY);
            glGetIntegerv(GL_UNPACK_ALIGNMENT, &align);
            if (buffer || row || skipX || skipY || align > 4) {
                static bool reported = false;
                if (!reported) {
                    reported = true;
                    std::fprintf(stderr, "[GS:unpack] restored CPU upload defaults: pbo=%d row=%d skip=%d,%d alignment=%d\n", buffer, row, skipX, skipY, align);
                }
            }
            if (unit != kGL_TEXTURE0) g_gl.glActiveTexture(kGL_TEXTURE0);
            if (buffer) g_gl.glBindBuffer(0x88EC, 0); // GL_PIXEL_UNPACK_BUFFER
            if (row) glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
            if (skipX) glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
            if (skipY) glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
            if (align > 4) glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        }
        ~UploadScope() {
            if (align > 4) glPixelStorei(GL_UNPACK_ALIGNMENT, align);
            if (skipY) glPixelStorei(GL_UNPACK_SKIP_ROWS, skipY);
            if (skipX) glPixelStorei(GL_UNPACK_SKIP_PIXELS, skipX);
            if (row) glPixelStorei(GL_UNPACK_ROW_LENGTH, row);
            if (buffer) g_gl.glBindBuffer(0x88EC, buffer);
            if (unit != kGL_TEXTURE0) g_gl.glActiveTexture(unit);
        }
    };



    const char *kVertShaderSrc = R"GLSL(#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aCol;
layout(location = 2) in vec3 aStq;
layout(location = 3) in float aFog;

uniform vec2 uFbSize;

out vec4 vCol;
out vec3 vStq;
out float vFog;

void main()
{
    float ndcX = (aPos.x / uFbSize.x) * 2.0 - 1.0;
    float ndcY = (aPos.y / uFbSize.y) * 2.0 - 1.0;
    float ndcZ = clamp(aPos.z, 0.0, 1.0) * 2.0 - 1.0;
    gl_Position = vec4(ndcX, ndcY, ndcZ, 1.0);
    vCol = aCol;
    vStq = aStq;
    vFog = aFog;
}
)GLSL";

    const char *kFragShaderSrc = R"GLSL(#version 330 core
in vec4 vCol;
in vec3 vStq;
in float vFog;

uniform sampler2D uTex;
uniform int uTme;
uniform int uTfx;
uniform int uTcc;
uniform int uFst;
uniform vec2 uTexSize;
uniform ivec2 uClampMode;
uniform vec4 uClampBounds; // minU, maxU, minV, maxV (in texels)
uniform ivec3 uAlphaTest;  // ate, atst, aref
uniform int uFogEnable;
uniform vec3 uFogColor;
uniform float uAlphaScale;
uniform ivec3 uTexa;       // FBO-backed texture: 0 none, 1 CT24, 2 CT16 | AEM << 2, TA0, TA1
uniform vec2 uTexUvScale;  // texture size / FBO size when sampling a larger FBO
uniform int uMaskPass;     // partial FBMSK: 1 = keep masked bits (AND), 2 = add the others (OR)
uniform vec4 uMask;
uniform int uSampling;     // 0 = linear, 1 = nearest, 2 = mipmapped replacement texture

out vec4 FragColor;

// The GS clamps each of the two filtered texels. Texture objects repeat, so the coordinate must stay
// half a texel inside the clamped range or the opposite edge bleeds in (thin lines around cutouts).
float wrapCoord(float c, float size, int mode, float cmin, float cmax)
{
    if (mode == 0) // REPEAT
        return fract(c / size);
    if (mode == 1) // CLAMP
        return clamp(c, 0.5, size - 0.5) / size;
    if (mode == 2) // REGION_CLAMP
        return clamp(c, cmin + 0.5, cmax + 0.5) / size;
    // REGION_REPEAT: (int(c) & int(cmin)) | int(cmax)
    int ic = int(floor(c));
    int m = int(cmin);
    int o = int(cmax);
    int r = (ic & m) | o;
    return (float(r) + 0.5) / size;
}

void main()
{
    vec4 outCol = vCol;
    if (uTme != 0)
    {
        vec2 texelPos;
        if (uFst != 0)
        {
            texelPos = vStq.xy;
        }
        else
        {
            float invQ = (abs(vStq.z) > 1e-7) ? (1.0 / vStq.z) : 1.0;
            texelPos = (vStq.xy * invQ) * uTexSize;
        }
        texelPos = clamp(texelPos, vec2(-1048576.0), vec2(1048576.0));
        vec2 stepX = dFdx(texelPos);
        vec2 stepY = dFdy(texelPos);
        // The GS samples at the pixel corner, GL at its centre. With a half-texel offset (1x and 3x
        // scale) the centre falls exactly between two texels and rounding differs from GPU to GPU.
        // A step of 1/64 pixel towards the corner always selects the texel the GS would use.
        if (uSampling == 1)
            texelPos -= clamp((stepX + stepY) / 64.0, vec2(-0.25), vec2(0.25));
        vec2 uv;
        uv.x = wrapCoord(texelPos.x, uTexSize.x, uClampMode.x, uClampBounds.x, uClampBounds.y);
        uv.y = wrapCoord(texelPos.y, uTexSize.y, uClampMode.y, uClampBounds.z, uClampBounds.w);
        // fract() breaks the derivatives where a texture repeats, which shows as lines with mipmaps.
        vec4 texel = (uSampling == 2)
            ? textureGrad(uTex, uv * uTexUvScale, stepX / uTexSize * uTexUvScale, stepY / uTexSize * uTexUvScale)
            : texture(uTex, uv * uTexUvScale);
        int texaFormat = uTexa.x & 3;
        if (texaFormat != 0)
        {
            // CT24 and CT16 texels take their alpha from TEXA. AEM makes black texels transparent,
            // except CT16 texels whose alpha bit is set.
            float black = (texaFormat == 2) ? 7.5 / 255.0 : 0.5 / 255.0;
            bool set = texaFormat == 2 && texel.a >= 127.5 / 255.0;
            texel.a = float(set ? uTexa.z : uTexa.y) / 255.0;
            if ((uTexa.x & 4) != 0 && !set && all(lessThan(texel.rgb, vec3(black))))
                texel.a = 0.0;
        }

        if (uTfx == 0) // MODULATE
        {
            outCol.rgb = clamp(texel.rgb * vCol.rgb * (255.0 / 128.0), 0.0, 1.0);
            outCol.a = (uTcc != 0) ? clamp(texel.a * vCol.a * (255.0 / 128.0), 0.0, 1.0) : vCol.a;
        }
        else if (uTfx == 1) // DECAL
        {
            outCol.rgb = texel.rgb;
            outCol.a = (uTcc != 0) ? texel.a : vCol.a;
        }
        else if (uTfx == 2) // HIGHLIGHT
        {
            outCol.rgb = clamp(texel.rgb * vCol.rgb * (255.0 / 128.0) + vec3(vCol.a), 0.0, 1.0);
            outCol.a = (uTcc != 0) ? clamp(vCol.a + texel.a, 0.0, 1.0) : vCol.a;
        }
        else // HIGHLIGHT2
        {
            outCol.rgb = clamp(texel.rgb * vCol.rgb * (255.0 / 128.0) + vec3(vCol.a), 0.0, 1.0);
            outCol.a = (uTcc != 0) ? texel.a : vCol.a;
        }
    }

    if (uAlphaTest.x != 0)
    {
        int aInt = int(floor(outCol.a * 255.0 + 0.5));
        int atst = uAlphaTest.y;
        int aref = uAlphaTest.z;
        bool pass = true;
        if (atst == 0) pass = false;
        else if (atst == 1) pass = true;
        else if (atst == 2) pass = (aInt < aref);
        else if (atst == 3) pass = (aInt <= aref);
        else if (atst == 4) pass = (aInt == aref);
        else if (atst == 5) pass = (aInt >= aref);
        else if (atst == 6) pass = (aInt > aref);
        else if (atst == 7) pass = (aInt != aref);
        if (!pass)
            discard;
    }

    if (uFogEnable != 0)
    {
        outCol.rgb = mix(uFogColor, outCol.rgb, clamp(vFog, 0.0, 1.0));
    }

    FragColor = vec4(outCol.rgb, clamp(outCol.a * uAlphaScale, 0.0, 1.0));
    if (uMaskPass == 1)
        FragColor = uMask / 255.0;
    else if (uMaskPass == 2)
        FragColor = vec4(ivec4(floor(FragColor * 255.0 + 0.5)) & ~ivec4(uMask)) / 255.0;
}
)GLSL";

    constexpr GSMem::Extent2D gsPageExtent(uint8_t psm)
    {
        switch (psm)
        {
        case GS_PSM_T4: return GSMem::PixelStorageTraits<GSMem::P4>::PageExtent();
        case GS_PSM_T8: return GSMem::PixelStorageTraits<GSMem::P8>::PageExtent();
        case GS_PSM_CT16:
        case GS_PSM_CT16S:
        case GS_PSM_Z16:
        case GS_PSM_Z16S: return GSMem::PixelStorageTraits<GSMem::C16>::PageExtent();
        default: return GSMem::PixelStorageTraits<GSMem::C32>::PageExtent();
        }
    }

    // The PS2 has no infinity or NaN: exponent 255 is just a very large number. On a PC they reach the
    // shader, where every GPU samples something different.
    float finiteCoord(float value)
    {
        const uint32_t bits = std::bit_cast<uint32_t>(value);
        if (__builtin_expect((bits & 0x7F800000u) != 0x7F800000u, 1))
            return value;
        return (bits & 0x80000000u) ? -1.0e25f : 1.0e25f;
    }

    double zMaxForPsm(uint8_t zpsm)
    {
        if (zpsm == GS_PSM_Z16 || zpsm == GS_PSM_Z16S)
            return 65535.0;
        if (zpsm == GS_PSM_Z32)
            return 4294967295.0;
        return 16777215.0; // Z24 default
    }

    uint32_t glDepthFuncFromTest(uint64_t testReg)
    {
        const bool zte = ((testReg >> 16) & 1ull) != 0ull;
        if (!zte)
            return GL_ALWAYS;
        const uint32_t ztst = static_cast<uint32_t>((testReg >> 17) & 3ull);
        switch (ztst)
        {
        case 0: return GL_NEVER;
        case 1: return GL_ALWAYS;
        case 2: return GL_GEQUAL;
        case 3: return GL_GREATER;
        default: return GL_ALWAYS;
        }
    }

    bool sameDrawState(const GSDrawState &a, const GSDrawState &b)
    {
        return a.prim.tme == b.prim.tme &&
               a.prim.fge == b.prim.fge &&
               a.prim.abe == b.prim.abe &&
               a.prim.fst == b.prim.fst &&
               a.context.frame.fbp == b.context.frame.fbp &&
               a.context.frame.fbw == b.context.frame.fbw &&
               a.context.frame.psm == b.context.frame.psm &&
               a.context.frame.fbmsk == b.context.frame.fbmsk &&
               a.context.zbuf.zbp == b.context.zbuf.zbp &&
               a.context.zbuf.psm == b.context.zbuf.psm &&
               a.context.zbuf.zmask == b.context.zbuf.zmask &&
               a.context.scissor.x0 == b.context.scissor.x0 &&
               a.context.scissor.y0 == b.context.scissor.y0 &&
               a.context.scissor.x1 == b.context.scissor.x1 &&
               a.context.scissor.y1 == b.context.scissor.y1 &&
               a.context.test == b.context.test &&
               a.context.alpha == b.context.alpha &&
               a.fogR == b.fogR && a.fogG == b.fogG && a.fogB == b.fogB &&
               (!a.prim.tme || (a.context.tex0.tbp0 == b.context.tex0.tbp0 &&
                                a.context.tex0.tbw == b.context.tex0.tbw &&
                                a.context.tex0.psm == b.context.tex0.psm &&
                                a.context.tex0.tfx == b.context.tex0.tfx &&
                                a.context.tex0.tcc == b.context.tex0.tcc &&
                                a.context.tex0.cbp == b.context.tex0.cbp &&
                                a.context.tex0.cpsm == b.context.tex0.cpsm &&
                                a.context.tex0.csa == b.context.tex0.csa &&
                                a.context.tex0.csm == b.context.tex0.csm &&
                                a.texclut.cbw == b.texclut.cbw &&
                                a.texclut.cou == b.texclut.cou &&
                                a.texclut.cov == b.texclut.cov &&
                                a.texa.ta0 == b.texa.ta0 &&
                                a.texa.ta1 == b.texa.ta1 &&
                                a.texa.aem == b.texa.aem &&
                                a.context.clamp == b.context.clamp &&
                                a.textureWidth == b.textureWidth &&
                                a.textureHeight == b.textureHeight &&
                                a.linearFilter == b.linearFilter));
    }
} // namespace
#endif

GSGlBackend::GSGlBackend(uint32_t internalScale)
    : m_scale(std::clamp(internalScale, 1u, 4u))
{
    m_vramHelper.SetAsync(false);
    m_stageCmds.reserve(256u);
    m_stageVerts.reserve(4096u);
    m_pendingCmds.reserve(4096u);
    m_pendingVerts.reserve(32768u);
    m_execCmds.reserve(4096u);
}

GSGlBackend::~GSGlBackend()
{
    pmw2_hd_tex::shutdown();
    destroyGlResources();
}

void GSGlBackend::Initialize(uint8_t *vram, uint32_t vramSize)
{
    m_vram = vram;
    m_vramSize = vramSize;
    m_vramHelper.Initialize(vram, vramSize);
    pmw2_hd_tex::initialize();
    m_vramGen = 1u;
}

void GSGlBackend::commitStagedAlreadyLocked()
{
    if (m_stageCmds.empty())
        return;
    const uint32_t baseVert = static_cast<uint32_t>(m_frameVerts.size());
    if (!m_stageVerts.empty())
    {
        m_frameVerts.insert(m_frameVerts.end(), m_stageVerts.begin(), m_stageVerts.end());
        m_stageVerts.clear();
    }
    bool sawDisplayBlit = false;
    for (auto &sc : m_stageCmds)
    {
        if (sc.kind == PendingCmd::Kind::Draw)
        {
            const uint32_t fbp = sc.drawState.context.frame.fbp;
            const uint32_t tbpPage = sc.drawState.context.tex0.tbp0 / 32u;
            if (fbp != 0u)
                m_has3dFrameInProgress = true;
            if (fbp == 0u && sc.drawState.prim.tme && tbpPage != 0u &&
                (sc.drawState.context.tex0.tbp0 % 32u) == 0u &&
                sc.drawState.textureWidth >= 256u && sc.drawState.textureHeight >= 256u)
            {
                sawDisplayBlit = true;
            }
            const uint32_t firstV = baseVert + sc.drawFirstVert;
            if (!m_frameCmds.empty() &&
                m_frameCmds.back().kind == PendingCmd::Kind::Draw &&
                m_frameCmds.back().drawPrimMode == sc.drawPrimMode &&
                m_frameCmds.back().drawFirstVert + m_frameCmds.back().drawVertCount == firstV &&
                m_frameCmds.back().drawVertCount + sc.drawVertCount <= 32768u &&
                sameDrawState(m_frameCmds.back().drawState, sc.drawState))
            {
                m_frameCmds.back().drawVertCount += sc.drawVertCount;
                continue;
            }
            sc.drawFirstVert = firstV;
        }
        m_frameCmds.push_back(std::move(sc));
    }
    m_stageCmds.clear();
    if (sawDisplayBlit)
        publishFrameAlreadyLocked();
}

void GSGlBackend::publishFrameAlreadyLocked()
{
    if (m_frameCmds.empty())
        return;
    if (m_pendingCmds.empty())
    {
        m_pendingCmds.swap(m_frameCmds);
        m_pendingVerts.swap(m_frameVerts);
        m_frameCmds.clear();
        m_frameVerts.clear();
    }
    else
    {
        const uint32_t baseVert = static_cast<uint32_t>(m_pendingVerts.size());
        m_pendingVerts.insert(m_pendingVerts.end(), m_frameVerts.begin(), m_frameVerts.end());
        m_frameVerts.clear();
        for (auto &fc : m_frameCmds)
        {
            if (fc.kind == PendingCmd::Kind::Draw)
                fc.drawFirstVert += baseVert;
            m_pendingCmds.push_back(std::move(fc));
        }
        m_frameCmds.clear();
    }
    m_has3dFrameInProgress = false;
    m_pendingUploadBytes += m_frameUploadBytes;
    m_frameUploadBytes = 0u;
    m_pendingBytes.store(m_pendingCmds.size() * sizeof(PendingCmd) + m_pendingVerts.size() * sizeof(GlVertex) +
                             m_pendingUploadBytes,
                         std::memory_order_relaxed);
}

// The render loop stops while Windows runs a modal loop (dragging or resizing the window). The guest
// keeps drawing, so the queue has to be bounded or it takes gigabytes in seconds. The wait is short and
// bounded because the caller may hold the GS state lock that the render thread needs.
void GSGlBackend::waitForQueueRoom()
{
    constexpr size_t kMaxPendingBytes = 256u * 1024u * 1024u;
    if (m_pendingBytes.load(std::memory_order_relaxed) < kMaxPendingBytes)
        return;
    const auto giveUp = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
    while (m_pendingBytes.load(std::memory_order_relaxed) >= kMaxPendingBytes &&
           std::chrono::steady_clock::now() < giveUp)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
}

void GSGlBackend::Reset()
{
    std::lock_guard<std::mutex> lock(m_queueMutex);
    m_stageCmds.clear();
    m_stageVerts.clear();
    m_frameCmds.clear();
    m_frameVerts.clear();
    m_pendingCmds.clear();
    m_pendingVerts.clear();
    m_frameUploadBytes = m_pendingUploadBytes = 0u;
    m_pendingBytes.store(0u, std::memory_order_relaxed);
    m_has3dFrameInProgress = false;
    PendingCmd cmd;
    cmd.kind = PendingCmd::Kind::Reset;
    m_pendingCmds.push_back(std::move(cmd));
    m_vramHelper.Reset();
}

void GSGlBackend::Submit(const GSPrimitiveBatch &batch)
{
    const GSDrawState &st = batch.state;
    uint32_t primMode = GL_TRIANGLES;
    if (st.prim.type == GS_PRIM_LINE || st.prim.type == GS_PRIM_LINESTRIP)
        primMode = GL_LINES;
    else if (st.prim.type == GS_PRIM_POINT)
        primMode = GL_POINTS;

    const float ofx = static_cast<float>(st.context.xyoffset.ofx) / 16.0f;
    // Strip PS2 interlaced half-scanline Y jitter (+8 subpixels on odd fields) for steady progressive PC output.
    const float ofy = static_cast<float>(st.context.xyoffset.ofy & ~15u) / 16.0f;
    const double zMax = zMaxForPsm(st.context.zbuf.psm);
    auto makeVert = [&](const GSVertex &v, const GSVertex &colSrc) -> GlVertex
    {
        GlVertex gv{};
        gv.x = v.x - ofx;
        gv.y = v.y - ofy;
        gv.z = static_cast<float>(std::clamp(v.z / zMax, 0.0, 1.0));
        gv.r = colSrc.r / 255.0f;
        gv.g = colSrc.g / 255.0f;
        gv.b = colSrc.b / 255.0f;
        gv.a = colSrc.a / 255.0f;
        if (st.prim.fst)
        {
            gv.s = static_cast<float>(v.u) / 16.0f;
            gv.t = static_cast<float>(v.v) / 16.0f;
            gv.q = 1.0f;
        }
        else
        {
            gv.s = finiteCoord(v.s);
            gv.t = finiteCoord(v.t);
            gv.q = finiteCoord(v.q);
        }
        gv.fog = v.fog / 255.0f;
        return gv;
    };

    GlVertex tmp[6];
    uint32_t count = 0;
    if (st.prim.type == GS_PRIM_SPRITE && batch.vertexCount >= 2u)
    {
        const GSVertex &v0 = batch.vertices[0];
        const GSVertex &v1 = batch.vertices[1];
        GSVertex tl = v0, br = v1;
        GSVertex tr = v0, bl = v1;
        tr.x = v1.x; tr.u = v1.u; tr.s = v1.s; tr.q = v1.q;
        bl.x = v0.x; bl.u = v0.u; bl.s = v0.s; bl.q = v0.q;
        // Strip PS2 interlaced odd-field +1 texel vertical UV shift (e.g. t=(1,513) vs (0,512)
        // on full-height display blits into fbp=0) to eliminate 50/60 Hz vertical bobbing on progressive PC displays.
        if (st.prim.tme && st.prim.fst && st.context.frame.fbp == 0u && st.textureHeight >= 256u)
        {
            const int32_t texHFixed = static_cast<int32_t>(st.textureHeight) * 16;
            const int32_t vMin = std::min(static_cast<int32_t>(v0.v), static_cast<int32_t>(v1.v));
            const int32_t vMax = std::max(static_cast<int32_t>(v0.v), static_cast<int32_t>(v1.v));
            if (vMin > 0 && vMin <= 24 && vMax > texHFixed && (vMax - vMin) >= texHFixed - 16)
            {
                const int32_t shiftV = vMin;
                tl.v = static_cast<decltype(tl.v)>(static_cast<int32_t>(tl.v) - shiftV);
                tr.v = static_cast<decltype(tr.v)>(static_cast<int32_t>(tr.v) - shiftV);
                bl.v = static_cast<decltype(bl.v)>(static_cast<int32_t>(bl.v) - shiftV);
                br.v = static_cast<decltype(br.v)>(static_cast<int32_t>(br.v) - shiftV);
            }
        }
        tl.z = tr.z = bl.z = br.z = v1.z;
        tl.fog = tr.fog = bl.fog = br.fog = v1.fog;
        tmp[0] = makeVert(tl, v1);
        tmp[1] = makeVert(tr, v1);
        tmp[2] = makeVert(br, v1);
        tmp[3] = tmp[0];
        tmp[4] = tmp[2];
        tmp[5] = makeVert(bl, v1);
        count = 6;
    }
    else if ((st.prim.type == GS_PRIM_TRIANGLE || st.prim.type == GS_PRIM_TRISTRIP || st.prim.type == GS_PRIM_TRIFAN) && batch.vertexCount >= 3u)
    {
        const GSVertex &flatSrc = batch.vertices[2];
        for (uint32_t i = 0; i < 3u; ++i)
            tmp[i] = makeVert(batch.vertices[i], st.prim.iip ? batch.vertices[i] : flatSrc);
        count = 3;
    }
    else if ((st.prim.type == GS_PRIM_LINE || st.prim.type == GS_PRIM_LINESTRIP) && batch.vertexCount >= 2u)
    {
        const GSVertex &flatSrc = batch.vertices[1];
        tmp[0] = makeVert(batch.vertices[0], st.prim.iip ? batch.vertices[0] : flatSrc);
        tmp[1] = makeVert(batch.vertices[1], flatSrc);
        count = 2;
    }
    else if (st.prim.type == GS_PRIM_POINT && batch.vertexCount >= 1u)
    {
        tmp[0] = makeVert(batch.vertices[0], batch.vertices[0]);
        count = 1;
    }
    if (count == 0u)
        return;

    const uint32_t firstVert = static_cast<uint32_t>(m_stageVerts.size());
    m_stageVerts.insert(m_stageVerts.end(), tmp, tmp + count);

    if (!m_stageCmds.empty() &&
        m_stageCmds.back().kind == PendingCmd::Kind::Draw &&
        m_stageCmds.back().drawPrimMode == primMode &&
        m_stageCmds.back().drawVertCount < 32768u &&
        sameDrawState(m_stageCmds.back().drawState, st))
    {
        m_stageCmds.back().drawVertCount += count;
    }
    else
    {
        PendingCmd cmd;
        cmd.kind = PendingCmd::Kind::Draw;
        cmd.drawState = st;
        cmd.drawPrimMode = primMode;
        cmd.drawFirstVert = firstVert;
        cmd.drawVertCount = count;
        m_stageCmds.push_back(std::move(cmd));
    }

    if (m_stageVerts.size() >= 32768u)
        Flush();
}

void GSGlBackend::SubmitTriangles(const GSDrawState &st, const GSVertex *verts, uint32_t vertCount)
{
    if (vertCount < 3u)
        return;
    const float ofx = static_cast<float>(st.context.xyoffset.ofx) * (1.0f / 16.0f);
    // Strip PS2 interlaced half-scanline Y jitter (+8 subpixels on odd fields) for steady progressive PC output.
    const float ofy = static_cast<float>(st.context.xyoffset.ofy & ~15u) * (1.0f / 16.0f);
    // Same rounding as Submit(): surfaces drawn through both paths must compare equal.
    const double zMax = zMaxForPsm(st.context.zbuf.psm);
    constexpr float kInv255 = 1.0f / 255.0f;
    constexpr float kInv16 = 1.0f / 16.0f;
    const bool fst = st.prim.fst;
    const bool iip = st.prim.iip;

    const uint32_t firstVert = static_cast<uint32_t>(m_stageVerts.size());
    m_stageVerts.resize(firstVert + vertCount);
    GlVertex *dst = m_stageVerts.data() + firstVert;

    if (__builtin_expect(iip && !fst, 1))
    {
        for (uint32_t i = 0u; i < vertCount; ++i)
        {
            const GSVertex &v = verts[i];
            GlVertex &gv = dst[i];
            gv.x = v.x - ofx;
            gv.y = v.y - ofy;
            const float zn = static_cast<float>(v.z / zMax);
            gv.z = zn < 0.0f ? 0.0f : (zn > 1.0f ? 1.0f : zn);
            gv.r = v.r * kInv255;
            gv.g = v.g * kInv255;
            gv.b = v.b * kInv255;
            gv.a = v.a * kInv255;
            gv.s = finiteCoord(v.s);
            gv.t = finiteCoord(v.t);
            gv.q = finiteCoord(v.q);
            gv.fog = v.fog * kInv255;
        }
    }
    else
    {
        for (uint32_t i = 0u; i < vertCount; ++i)
        {
            const GSVertex &v = verts[i];
            const GSVertex &colSrc = iip ? v : verts[(i - (i % 3u)) + 2u];
            GlVertex &gv = dst[i];
            gv.x = v.x - ofx;
            gv.y = v.y - ofy;
            const float zn = static_cast<float>(v.z / zMax);
            gv.z = zn < 0.0f ? 0.0f : (zn > 1.0f ? 1.0f : zn);
            gv.r = colSrc.r * kInv255;
            gv.g = colSrc.g * kInv255;
            gv.b = colSrc.b * kInv255;
            gv.a = colSrc.a * kInv255;
            if (fst)
            {
                gv.s = static_cast<float>(v.u) * kInv16;
                gv.t = static_cast<float>(v.v) * kInv16;
                gv.q = 1.0f;
            }
            else
            {
                gv.s = finiteCoord(v.s);
                gv.t = finiteCoord(v.t);
                gv.q = finiteCoord(v.q);
            }
            gv.fog = v.fog * kInv255;
        }
    }

    if (!m_stageCmds.empty() &&
        m_stageCmds.back().kind == PendingCmd::Kind::Draw &&
        m_stageCmds.back().drawPrimMode == GL_TRIANGLES &&
        m_stageCmds.back().drawVertCount + vertCount <= 32768u &&
        sameDrawState(m_stageCmds.back().drawState, st))
    {
        m_stageCmds.back().drawVertCount += vertCount;
    }
    else
    {
        PendingCmd cmd;
        cmd.kind = PendingCmd::Kind::Draw;
        cmd.drawState = st;
        cmd.drawPrimMode = GL_TRIANGLES;
        cmd.drawFirstVert = firstVert;
        cmd.drawVertCount = vertCount;
        m_stageCmds.push_back(std::move(cmd));
    }

    if (m_stageVerts.size() >= 32768u)
        Flush();
}

void GSGlBackend::LoadClut(const GSTex0Reg &tex0, const GSTexClutReg &texclut)
{
    const bool indexed = tex0.psm == GS_PSM_T4 || tex0.psm == GS_PSM_T4HL || tex0.psm == GS_PSM_T4HH
                      || tex0.psm == GS_PSM_T8 || tex0.psm == GS_PSM_T8H;
    if (!indexed || tex0.cld == 0u || tex0.cld > 5u)
        return;
    // Stage into EE-thread m_stageCmds (lock-free, preserves exact draw/upload ordering for CLD/CSA/CSM2)
    PendingCmd cmd;
    cmd.kind = PendingCmd::Kind::LoadClut;
    cmd.tex0 = tex0;
    cmd.texclut = texclut;
    m_stageCmds.push_back(std::move(cmd));
}

void GSGlBackend::BeginTransfer(const GSTransferCommand &command)
{
    // The guest consumes a local-to-host transfer right after starting it, so it cannot wait
    // in the render queue.
    if (command.direction == 1u)
    {
        readBackLocalToHost(command);
        return;
    }
    std::lock_guard<std::mutex> lock(m_queueMutex);
    commitStagedAlreadyLocked();
    PendingCmd cmd;
    cmd.kind = PendingCmd::Kind::BeginTransfer;
    cmd.transfer = command;
    m_frameCmds.push_back(std::move(cmd));
}

void GSGlBackend::UploadImage(const uint8_t *data, uint32_t sizeBytes)
{
    if (!data || sizeBytes == 0u)
        return;
    waitForQueueRoom();
    std::lock_guard<std::mutex> lock(m_queueMutex);
    commitStagedAlreadyLocked();
    PendingCmd cmd;
    cmd.kind = PendingCmd::Kind::UploadImage;
    cmd.uploadBytes.assign(data, data + sizeBytes);
    m_frameUploadBytes += sizeBytes;
    m_frameCmds.push_back(std::move(cmd));
    // Direct-VRAM framebuffer uploads publish immediately when no 3D frame is open,
    // but small 16x16 macroblock texture tiles (<=1024 B, e.g. MPEG2 movie uploads)
    // stay batched until the frame's display blit/Sync to avoid mid-upload tearing/flicker.
    if (!m_has3dFrameInProgress && sizeBytes > 1024u)
        publishFrameAlreadyLocked();
}

void GSGlBackend::Flush()
{
    if (m_stageCmds.empty())
        return;
    std::lock_guard<std::mutex> lock(m_queueMutex);
    commitStagedAlreadyLocked();
}

void GSGlBackend::TextureFlush()
{
    // TEXFLUSH does not modify VRAM; keep it lock-free and zero-overhead.
}

void GSGlBackend::Sync(GSSyncReason reason)
{
    waitForQueueRoom();
    std::lock_guard<std::mutex> lock(m_queueMutex);
    commitStagedAlreadyLocked();
    if (reason == GSSyncReason::Finish || reason == GSSyncReason::Reset)
        publishFrameAlreadyLocked();
}

bool GSGlBackend::ClearFramebuffer(const GSContext &context, uint32_t rgba)
{
    std::lock_guard<std::mutex> lock(m_queueMutex);
    commitStagedAlreadyLocked();
    // If a previous frame was built without an explicit display blit or Finish, publish it before clearing!
    if (m_has3dFrameInProgress && !m_frameCmds.empty())
        publishFrameAlreadyLocked();
    PendingCmd cmd;
    cmd.kind = PendingCmd::Kind::ClearFramebuffer;
    cmd.clearCtx = context;
    cmd.clearRgba = rgba;
    m_frameCmds.push_back(std::move(cmd));
    if (context.frame.fbp != 0u)
        m_has3dFrameInProgress = true;
    return true;
}

uint32_t GSGlBackend::ConsumeLocalToHostBytes(uint8_t *dst, uint32_t maxBytes)
{
    std::lock_guard<std::mutex> lock(m_queueMutex);
    if (!dst || m_hostReadbackPos >= m_hostReadback.size())
        return 0u;
    const size_t count = std::min<size_t>(maxBytes, m_hostReadback.size() - m_hostReadbackPos);
    std::memcpy(dst, m_hostReadback.data() + m_hostReadbackPos, count);
    m_hostReadbackPos += count;
    return static_cast<uint32_t>(count);
}

// PMW2 draws its shadow volumes into a 512x512 CT16S target at block 0x3800, on top of level
// textures. It saves those textures with sceGsExecStoreImage while loading and uploads them again
// every frame. Reading local memory before the queued uploads were applied returned zeros or old
// data depending on thread timing, and the per-frame restore then erased the textures.
//
// Replays the queued transfers on a private copy: the render queue keeps its order, and the
// producer never waits for a present (the render thread may be blocked on the GS state lock).
void GSGlBackend::readBackLocalToHost(const GSTransferCommand &command)
{
    std::lock_guard<std::mutex> execLock(m_execMutex);
    std::lock_guard<std::mutex> lock(m_queueMutex);
    commitStagedAlreadyLocked();
    m_hostReadback.clear();
    m_hostReadbackPos = 0u;
    if (!m_vram)
        return;

    const auto imageBytes = [](const GSTransferCommand &t, uint8_t psm)
    {
        return (static_cast<size_t>(t.trxreg.rrw) * t.trxreg.rrh *
                    GSMem::BitsPerPixel(static_cast<GSMem::PixelStorageMode>(psm)) + 7u) / 8u;
    };

    std::vector<uint8_t> vram(m_vram, m_vram + m_vramSize);
    GSCpuBackend copy;
    copy.SetAsync(false);
    copy.Initialize(vram.data(), static_cast<uint32_t>(vram.size()));

    // The render thread may have stopped halfway through an upload split in several IMAGE packets.
    if (m_activeTransfer.direction == 0u && m_activeTransferBytes != 0u &&
        m_activeTransferBytes < imageBytes(m_activeTransfer, m_activeTransfer.bitbltbuf.dpsm))
    {
        GSTransferCommand done = m_activeTransfer;
        done.direction = 1u;
        done.bitbltbuf.sbp = done.bitbltbuf.dbp;
        done.bitbltbuf.sbw = done.bitbltbuf.dbw;
        done.bitbltbuf.spsm = done.bitbltbuf.dpsm;
        done.trxpos.ssax = done.trxpos.dsax;
        done.trxpos.ssay = done.trxpos.dsay;
        std::vector<uint8_t> applied(m_activeTransferBytes);
        copy.BeginTransfer(done);
        copy.ConsumeLocalToHostBytes(applied.data(), m_activeTransferBytes);
        copy.BeginTransfer(m_activeTransfer);
        copy.UploadImage(applied.data(), m_activeTransferBytes);
    }

    for (const auto *queue : {&m_pendingCmds, &m_frameCmds})
        for (const PendingCmd &cmd : *queue)
        {
            if (cmd.kind == PendingCmd::Kind::BeginTransfer)
                copy.BeginTransfer(cmd.transfer);
            else if (cmd.kind == PendingCmd::Kind::UploadImage)
                copy.UploadImage(cmd.uploadBytes.data(), static_cast<uint32_t>(cmd.uploadBytes.size()));
        }

    m_hostReadback.resize(imageBytes(command, command.bitbltbuf.spsm));
    copy.BeginTransfer(command);
    m_hostReadback.resize(copy.ConsumeLocalToHostBytes(m_hostReadback.data(), static_cast<uint32_t>(m_hostReadback.size())));
}

// The per-frame restore normally writes back exactly what local memory already holds, because the
// GPU target never lands there. Recognise it so that every texture in the area is not decoded again.
bool GSGlBackend::isRedundantUpload(const std::vector<uint8_t> &bytes)
{
    const GSTransferCommand &t = m_activeTransfer;
    if (t.direction != 0u || t.bitbltbuf.dpsm != GS_PSM_CT32 || t.bitbltbuf.dbw == 0u ||
        t.trxreg.rrw != t.bitbltbuf.dbw * 64u || t.trxpos.dsax != 0u || t.trxpos.dsay != 0u ||
        (t.bitbltbuf.dbp % 32u) != 0u || bytes.size() < 16384u ||
        bytes.size() != static_cast<size_t>(t.trxreg.rrw) * t.trxreg.rrh * 4u)
        return false;

    const uint32_t basePage = t.bitbltbuf.dbp / 32u;
    const uint32_t pages = std::min<uint32_t>((t.trxreg.rrh + 31u) / 32u * t.bitbltbuf.dbw, 512u);
    uint64_t newest = 0u;
    for (uint32_t p = 0u; p < pages; ++p)
        newest = std::max(newest, m_pageGen[(basePage + p) & 511u]);

    const bool same = m_restoreGen != 0u && newest <= m_restoreGen &&
                      m_restoreTransfer.bitbltbuf.dbp == t.bitbltbuf.dbp &&
                      m_restoreTransfer.bitbltbuf.dbw == t.bitbltbuf.dbw && m_restoreBytes == bytes;
    if (!same)
    {
        m_restoreTransfer = t;
        m_restoreBytes = bytes;
        m_restoreGen = m_vramGen + 1u; // generation the caller assigns to this upload
        return false;
    }
    // Local memory is unchanged, but on the GS the upload still replaces whatever was drawn there.
    ++m_vramGen;
    for (uint32_t p = 0u; p < pages; ++p)
    {
        m_zbpDrawGen.erase((basePage + p) & 511u);
        if (auto it = m_fbos.find((basePage + p) & 511u); it != m_fbos.end())
            it->second.lastUploadGen = m_vramGen;
    }
    return true;
}

uint32_t GSGlBackend::ReadVram(uint32_t psm, uint32_t base, uint32_t bw, uint32_t x, uint32_t y) const
{
    return m_vramHelper.ReadVram(psm, base, bw, x, y);
}

void GSGlBackend::WriteVram(uint32_t psm, uint32_t base, uint32_t bw, uint32_t x, uint32_t y, uint32_t value)
{
    m_vramHelper.WriteVram(psm, base, bw, x, y, value);
}

void GSGlBackend::SnapshotVram(std::vector<uint8_t> &out) const
{
    m_vramHelper.SnapshotVram(out);
}

GSTransferSnapshot GSGlBackend::GetTransferSnapshot() const
{
    return m_vramHelper.GetTransferSnapshot();
}

PresentationFrame GSGlBackend::Present(const GSPresentationRequest &request)
{
    // Main-thread presentation uses ExecuteAndGetPresentTexture() directly (zero readback).
    // If called via the generic PresentationFrame path, return a valid empty/stub frame.
    (void)request;
    return {};
}

#if defined(_WIN32)
void GSGlBackend::ShowStartupError()
{
    MessageBoxW(nullptr,
                L"Could not initialize OpenGL 3.3 for Pac-Man World 2.\n\n"
                L"Update your graphics driver and select an OpenGL 3.3 compatible GPU "
                L"in Windows Graphics settings. The software renderer is no longer available.",
                L"Pac-Man World 2 - OpenGL 3.3 required", MB_OK | MB_ICONERROR);
}

bool GSGlBackend::ensureGlInitialized()
{
    if (m_glInitialized)
        return true;
    if (m_glFailed)
        return false;

    const auto *version = reinterpret_cast<const char *>(glGetString(GL_VERSION));
    int major = 0, minor = 0;
    if (!version || std::sscanf(version, "%d.%d", &major, &minor) != 2 ||
        major < 3 || (major == 3 && minor < 3))
    {
        std::cerr << "[GSGlBackend] OpenGL 3.3 required, got " << (version ? version : "no context") << std::endl;
        m_glFailed = true;
        return false;
    }

    if (!g_gl.load())
    {
        std::cerr << "[GSGlBackend] Failed to load OpenGL 3.3 entry points; GPU backend unavailable." << std::endl;
        m_glFailed = true;
        return false;
    }

    auto compileShader = [](GLenum type, const char *src) -> GLuint
    {
        GLuint sh = g_gl.glCreateShader(type);
        g_gl.glShaderSource(sh, 1, &src, nullptr);
        g_gl.glCompileShader(sh);
        GLint ok = 0;
        g_gl.glGetShaderiv(sh, kGL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char log[1024]{};
            g_gl.glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
            std::cerr << "[GSGlBackend] Shader compile error: " << log << std::endl;
            g_gl.glDeleteShader(sh);
            return 0;
        }
        return sh;
    };

    GLuint vs = compileShader(kGL_VERTEX_SHADER, kVertShaderSrc);
    GLuint fs = compileShader(kGL_FRAGMENT_SHADER, kFragShaderSrc);
    if (!vs || !fs)
    {
        if (vs) g_gl.glDeleteShader(vs);
        if (fs) g_gl.glDeleteShader(fs);
        m_glFailed = true;
        return false;
    }

    m_program = g_gl.glCreateProgram();
    g_gl.glAttachShader(m_program, vs);
    g_gl.glAttachShader(m_program, fs);
    g_gl.glLinkProgram(m_program);
    g_gl.glDeleteShader(vs);
    g_gl.glDeleteShader(fs);

    GLint linked = 0;
    g_gl.glGetProgramiv(m_program, kGL_LINK_STATUS, &linked);
    if (!linked)
    {
        char log[1024]{};
        g_gl.glGetProgramInfoLog(m_program, sizeof(log), nullptr, log);
        std::cerr << "[GSGlBackend] Program link error: " << log << std::endl;
        g_gl.glDeleteProgram(m_program);
        m_program = 0;
        m_glFailed = true;
        return false;
    }

    m_uFbSize = g_gl.glGetUniformLocation(m_program, "uFbSize");
    m_uTex = g_gl.glGetUniformLocation(m_program, "uTex");
    m_uTme = g_gl.glGetUniformLocation(m_program, "uTme");
    m_uTfx = g_gl.glGetUniformLocation(m_program, "uTfx");
    m_uTcc = g_gl.glGetUniformLocation(m_program, "uTcc");
    m_uFst = g_gl.glGetUniformLocation(m_program, "uFst");
    m_uTexSize = g_gl.glGetUniformLocation(m_program, "uTexSize");
    m_uClampMode = g_gl.glGetUniformLocation(m_program, "uClampMode");
    m_uClampBounds = g_gl.glGetUniformLocation(m_program, "uClampBounds");
    m_uAlphaTest = g_gl.glGetUniformLocation(m_program, "uAlphaTest");
    m_uFogEnable = g_gl.glGetUniformLocation(m_program, "uFogEnable");
    m_uFogColor = g_gl.glGetUniformLocation(m_program, "uFogColor");
    m_uAlphaScale = g_gl.glGetUniformLocation(m_program, "uAlphaScale");
    m_uTexa = g_gl.glGetUniformLocation(m_program, "uTexa");
    m_uTexUvScale = g_gl.glGetUniformLocation(m_program, "uTexUvScale");
    m_uMaskPass = g_gl.glGetUniformLocation(m_program, "uMaskPass");
    m_uMask = g_gl.glGetUniformLocation(m_program, "uMask");
    m_uSampling = g_gl.glGetUniformLocation(m_program, "uSampling");

    g_gl.glGenVertexArrays(1, &m_vao);
    g_gl.glGenBuffers(1, &m_vbo);
    m_lastBoundFbo = 0u;
    g_gl.glBindVertexArray(m_vao);
    g_gl.glBindBuffer(kGL_ARRAY_BUFFER, m_vbo);
    g_gl.glEnableVertexAttribArray(0);
    g_gl.glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GlVertex), reinterpret_cast<const void *>(offsetof(GlVertex, x)));
    g_gl.glEnableVertexAttribArray(1);
    g_gl.glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GlVertex), reinterpret_cast<const void *>(offsetof(GlVertex, r)));
    g_gl.glEnableVertexAttribArray(2);
    g_gl.glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(GlVertex), reinterpret_cast<const void *>(offsetof(GlVertex, s)));
    g_gl.glEnableVertexAttribArray(3);
    g_gl.glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(GlVertex), reinterpret_cast<const void *>(offsetof(GlVertex, fog)));
    g_gl.glBindVertexArray(0);

    UploadScope initialUpload;
    std::fprintf(stderr, "[GS:adapter] %s | %s | %s\n", glGetString(GL_VENDOR), glGetString(GL_RENDERER), glGetString(GL_VERSION));
    glGenTextures(1, &m_whiteTex);
    glBindTexture(GL_TEXTURE_2D, m_whiteTex);
    const uint32_t white = 0xFFFFFFFFu;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);

    m_maxAnisotropy = 1.0f;
    GLfloat maxAniso = 1.0f;
    // An older error must not be mistaken for a missing extension (bounded: a lost context never stops).
    for (int i = 0; i < 16 && glGetError() != GL_NO_ERROR; ++i)
    {
    }
    glGetFloatv(kGL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
    if (glGetError() == GL_NO_ERROR && maxAniso >= 1.0f)
        m_maxAnisotropy = std::min(maxAniso, 16.0f);

    m_glInitialized = true;
    std::cout << "[GSGlBackend] Initialized OpenGL 3.3 Hardware Rasterizer (scale=" << m_scale
              << "x, maxAF=" << static_cast<int>(m_maxAnisotropy) << "x)" << std::endl;
    return true;
}

void GSGlBackend::destroyGlResources()
{
    if (!m_glInitialized)
        return;
    for (auto &[k, f] : m_fbos)
    {
        if (f.colorTex) glDeleteTextures(1, &f.colorTex);
        if (f.depthTex) glDeleteTextures(1, &f.depthTex);
        if (f.fbo) g_gl.glDeleteFramebuffers(1, &f.fbo);
    }
    m_fbos.clear();
    for (auto &[k, t] : m_texCache)
    {
        if (t.glTex) glDeleteTextures(1, &t.glTex);
    }
    m_texCache.clear();
    if (m_whiteTex) glDeleteTextures(1, &m_whiteTex);
    if (m_transparentTex) glDeleteTextures(1, &m_transparentTex);
    if (m_feedbackTex) glDeleteTextures(1, &m_feedbackTex);
    if (m_directVramTex) glDeleteTextures(1, &m_directVramTex);
    if (m_vbo) g_gl.glDeleteBuffers(1, &m_vbo);
    if (m_vao) g_gl.glDeleteVertexArrays(1, &m_vao);
    if (m_program) g_gl.glDeleteProgram(m_program);
    m_whiteTex = m_transparentTex = m_feedbackTex = m_feedbackW = m_feedbackH = m_lastBoundFbo = m_lastBoundFboW = m_lastBoundFboH = 0;
    m_zbpDrawGen.clear();
    m_depthOwner.clear();
    m_directVramTex = m_directVramW = m_directVramH = m_vbo = m_vao = m_program = 0;
    m_glInitialized = false;
}

GSGlBackend::GlFbo &GSGlBackend::getOrCreateFbo(uint32_t fbp, uint32_t logicalW, uint32_t logicalH)
{
    logicalW = std::clamp(logicalW, 64u, 1024u);
    logicalH = std::clamp(logicalH, 64u, 1024u);
    GlFbo &f = m_fbos[fbp];
    const uint32_t reqW = logicalW * m_scale;
    const uint32_t reqH = logicalH * m_scale;
    if (f.fbo != 0 && f.pixelW >= reqW && f.pixelH >= reqH)
    {
        f.logicalW = std::max(f.logicalW, logicalW);
        f.logicalH = std::max(f.logicalH, logicalH);
        return f;
    }

    // Other targets may be using this depth texture through a shared ZBP.
    for (auto &[k, other] : m_fbos)
        if (&other != &f && other.fbo != 0u && f.depthTex != 0u && other.attachedDepth == f.depthTex)
        {
            g_gl.glBindFramebuffer(kGL_FRAMEBUFFER, other.fbo);
            g_gl.glFramebufferTexture2D(kGL_FRAMEBUFFER, kGL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, other.depthTex, 0);
            other.attachedDepth = other.depthTex;
        }
    if (f.colorTex) glDeleteTextures(1, &f.colorTex);
    if (f.depthTex) glDeleteTextures(1, &f.depthTex);
    if (f.fbo) g_gl.glDeleteFramebuffers(1, &f.fbo);

    f.logicalW = std::max(f.logicalW, logicalW);
    f.logicalH = std::max(f.logicalH, logicalH);
    f.pixelW = f.logicalW * m_scale;
    f.pixelH = f.logicalH * m_scale;

    g_gl.glGenFramebuffers(1, &f.fbo);
    g_gl.glBindFramebuffer(kGL_FRAMEBUFFER, f.fbo);
    m_lastBoundFbo = 0u;
    m_glCache.valid = false; // FBO initialization changes scissor and write masks.
    m_glCache.boundTex = 0xFFFFFFFFu;

    glGenTextures(1, &f.colorTex);
    glBindTexture(GL_TEXTURE_2D, f.colorTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(f.pixelW), static_cast<GLsizei>(f.pixelH), 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, kGL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, kGL_CLAMP_TO_EDGE);
    g_gl.glFramebufferTexture2D(kGL_FRAMEBUFFER, kGL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, f.colorTex, 0);

    glGenTextures(1, &f.depthTex);
    glBindTexture(GL_TEXTURE_2D, f.depthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, kGL_DEPTH_COMPONENT32F, static_cast<GLsizei>(f.pixelW), static_cast<GLsizei>(f.pixelH), 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    g_gl.glFramebufferTexture2D(kGL_FRAMEBUFFER, kGL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, f.depthTex, 0);
    f.attachedDepth = f.depthTex;
    if (g_gl.glCheckFramebufferStatus)
    {
        const GLenum status = g_gl.glCheckFramebufferStatus(kGL_FRAMEBUFFER);
        static uint32_t s_reported = 0u;
        if (status != 0x8CD5u && s_reported++ < 8u) // GL_FRAMEBUFFER_COMPLETE
            std::fprintf(stderr, "[GSGlBackend] incomplete framebuffer 0x%X, fbp=%u %ux%u\n",
                         status, fbp, f.pixelW, f.pixelH);
    }

    glViewport(0, 0, static_cast<GLsizei>(f.pixelW), static_cast<GLsizei>(f.pixelH));
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClearDepth(0.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    return f;
}

// On the GS the Z buffer is selected by ZBUF.ZBP and is independent of the colour target. PMW2 tests
// its shadow volumes (target 448) against the depth of the scene (target 64). The target must be bound.
void GSGlBackend::attachDepthForZbp(GlFbo &fbo, uint32_t fbp, uint32_t zbp, bool writesDepth)
{
    uint32_t want = fbo.depthTex;
    const auto owner = m_depthOwner.find(zbp);
    const auto source = owner != m_depthOwner.end() ? m_fbos.find(owner->second) : m_fbos.end();
    if (source != m_fbos.end() && source->second.depthTex != 0u &&
        source->second.pixelW == fbo.pixelW && source->second.pixelH == fbo.pixelH)
        want = source->second.depthTex;
    else if (writesDepth)
        m_depthOwner[zbp] = fbp;
    if (fbo.attachedDepth == want)
        return;
    g_gl.glFramebufferTexture2D(kGL_FRAMEBUFFER, kGL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, want, 0);
    fbo.attachedDepth = want;
}

// Perf breakdown counters (strictly GL thread, active only when PS2X_PERF_LOG is set)
static struct GlPerfBreakdown
{
    double uploadMs = 0.0;
    double feedbackMs = 0.0;
    double texDecodeMs = 0.0;
    double texTotalMs = 0.0;
    double drawMs = 0.0;
    uint64_t uploadCnt = 0;
    uint64_t feedbackCnt = 0;
    uint64_t texDecodeCnt = 0;
    uint64_t drawCnt = 0;
} g_glPerfBreak;

uint32_t GSGlBackend::getOrUploadTexture(const GSDrawState &state)
{
    static const bool s_glPerf = std::getenv("PS2X_PERF_LOG") != nullptr;
    const auto t0 = s_glPerf ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    auto addTexTotal = [&]()
    {
        if (s_glPerf)
            g_glPerfBreak.texTotalMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    };
    const auto &tex0 = state.context.tex0;
    const uint16_t w = std::clamp<uint16_t>(state.textureWidth, 1u, 1024u);
    const uint16_t h = std::clamp<uint16_t>(state.textureHeight, 1u, 1024u);

    const uint32_t texFbp = tex0.tbp0 / 32u;
    m_batchTexa = {0, 0, 0};
    m_batchUvScale = {1.0f, 1.0f};
    m_batchSampling = 0;

    auto computeTexMaxPageGen = [&]() -> uint64_t
    {
        const auto page = gsPageExtent(tex0.psm);
        const uint32_t pagesWide = (w + page.x - 1u) / page.x;
        const uint32_t pagesHigh = (h + page.y - 1u) / page.y;
        const uint32_t stride = std::max<uint32_t>(tex0.tbw, 1u) * 64u / page.x;
        const uint32_t spill = (tex0.tbp0 % 32u) != 0u ? 1u : 0u;
        uint64_t maxG = m_blockGen[tex0.tbp0 & 16383u];
        // GS blocks are swizzled within each page. An unaligned base can spill
        // into the next page even when the texture is only one row high.
        for (uint32_t row = 0; row < pagesHigh; ++row)
        {
            const uint32_t first = texFbp + row * stride;
            for (uint32_t col = 0; col < pagesWide + spill; ++col)
                maxG = std::max(maxG, m_pageGen[(first + col) & 511u]);
        }
        return maxG;
    };

    // If this texture samples an active GPU Z-buffer (tbp0=zbp*32) that has NOT been overwritten
    // by a more recent CPU VRAM texture upload (e.g. MPEG2 movie frame sharing zbp pages),
    // CPU m_vram at zbp never receives OpenGL depth writes and holds stale garbage -> return transparent 1x1!
    if ((tex0.tbp0 % 32u) == 0u)
    {
        auto zIt = m_zbpDrawGen.find(texFbp);
        if (zIt != m_zbpDrawGen.end() && zIt->second >= computeTexMaxPageGen())
        {
            if (m_transparentTex == 0u)
            {
                const uint32_t zeroPx = 0u;
                glGenTextures(1, &m_transparentTex);
                glBindTexture(GL_TEXTURE_2D, m_transparentTex);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &zeroPx);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            }
            return m_transparentTex;
        }
    }

    // If this texture samples an active GPU FBO (CT32, CT24, CT16, or CT16S — e.g. PMW2's 512x512 CT16S
    // post-fx/fog/water FBO at fbp=448 / 0x3800!), bind the GPU FBO color texture directly (or m_feedbackTex
    // on self-feedback) so we NEVER fall through to stale CPU VRAM garbage!
    if ((tex0.tbp0 % 32u) == 0u &&
        (tex0.psm == GS_PSM_CT32 || tex0.psm == GS_PSM_CT24 ||
         tex0.psm == GS_PSM_CT16 || tex0.psm == GS_PSM_CT16S))
    {
        auto fboIt = m_fbos.find(texFbp);
        if (fboIt != m_fbos.end() && fboIt->second.hasContent && fboIt->second.lastDrawGen >= fboIt->second.lastUploadGen)
        {
            if (tex0.psm != GS_PSM_CT32)
                m_batchTexa = {(tex0.psm == GS_PSM_CT24 ? 1 : 2) | (state.texa.aem ? 4 : 0), state.texa.ta0, state.texa.ta1};
            m_batchUvScale = {static_cast<float>(w) / static_cast<float>(fboIt->second.logicalW),
                              static_cast<float>(h) / static_cast<float>(fboIt->second.logicalH)};
            if (texFbp != state.context.frame.fbp)
            {
                return fboIt->second.colorTex;
            }
            // Self-feedback: copy active FBO color buffer into scratch m_feedbackTex
            GlFbo &srcFbo = fboIt->second;
            if (m_feedbackTex == 0u)
                glGenTextures(1, &m_feedbackTex);
            glBindTexture(GL_TEXTURE_2D, m_feedbackTex);
        m_glCache.boundTex = m_feedbackTex;
            if (m_feedbackW != srcFbo.pixelW || m_feedbackH != srcFbo.pixelH)
            {
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                             static_cast<GLsizei>(srcFbo.pixelW), static_cast<GLsizei>(srcFbo.pixelH),
                             0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, kGL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, kGL_CLAMP_TO_EDGE);
                m_feedbackW = srcFbo.pixelW;
                m_feedbackH = srcFbo.pixelH;
            }
            g_gl.glBindFramebuffer(kGL_FRAMEBUFFER, srcFbo.fbo);
        m_lastBoundFbo = 0u;
            m_lastBoundFbo = srcFbo.fbo;
            m_lastBoundFboW = srcFbo.pixelW;
            m_lastBoundFboH = srcFbo.pixelH;
            const auto fbT0 = s_glPerf ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0,
                                static_cast<GLsizei>(srcFbo.pixelW), static_cast<GLsizei>(srcFbo.pixelH));
            if (s_glPerf)
            {
                g_glPerfBreak.feedbackMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - fbT0).count();
                ++g_glPerfBreak.feedbackCnt;
            }
            addTexTotal();
            return m_feedbackTex;
        }
    }

    const bool paletted = (tex0.psm == GS_PSM_T8 || tex0.psm == GS_PSM_T4 ||
                           tex0.psm == GS_PSM_T8H || tex0.psm == GS_PSM_T4HL || tex0.psm == GS_PSM_T4HH);

    // Resolve CLUT palette from hardware-accurate GS CLUT cache (m_clut[512]) before cache lookup
    // so CLD==0, CSA>0 sub-palettes, and CSM2 TEXCLUT loads hash to exact palette contents.
    uint32_t clut[256]{};
    uint64_t clutHash = 0u;
    if (paletted)
    {
        const bool is4bit = (tex0.psm == GS_PSM_T4 || tex0.psm == GS_PSM_T4HL || tex0.psm == GS_PSM_T4HH);
        const bool sixteenBit = (tex0.cpsm == GS_PSM_CT16 || tex0.cpsm == GS_PSM_CT16S);
        const uint32_t entries = is4bit ? 16u : 256u;
        const uint32_t csaMask = sixteenBit ? 0x1Fu : 0x0Fu;
        const uint32_t base = (static_cast<uint32_t>(tex0.csa) & csaMask) << 4u;
        uint64_t ch = 14695981039346656037ull;
        for (uint32_t i = 0; i < entries; ++i)
        {
            uint32_t raw = 0u;
            const bool clampCsm1PaletteBank = !sixteenBit && tex0.csm == 0u && !is4bit;
            const uint32_t idx = clampCsm1PaletteBank
                ? std::min((i & 0xF0u) + base, 240u) + (i & 0x0Fu)
                : (base + i) & (sixteenBit ? 0x1FFu : 0x0FFu);
            if (m_clutLoaded)
            {
                if (sixteenBit)
                    raw = m_clut[idx];
                else
                    raw = static_cast<uint32_t>(m_clut[idx]) | (static_cast<uint32_t>(m_clut[idx + 256u]) << 16u);
            }
            else if (m_vram)
            {
                const auto source = tex0.csm == 0u
                    ? GSMem::ClutCsm1Coordinates(clampCsm1PaletteBank ? idx : i)
                    : GSMem::Extent2D{ (static_cast<uint32_t>(state.texclut.cou) << 4u) + i, state.texclut.cov };
                const uint32_t width = tex0.csm == 0u ? 1u : std::max<uint32_t>(state.texclut.cbw, 1u);
                if (tex0.cpsm == GS_PSM_CT16)       raw = GSMem::ReadCT16(m_vram, tex0.cbp, width, source.x, source.y);
                else if (tex0.cpsm == GS_PSM_CT16S) raw = GSMem::ReadCT16S(m_vram, tex0.cbp, width, source.x, source.y);
                else if (tex0.cpsm == GS_PSM_CT24)  raw = GSMem::ReadCT24(m_vram, tex0.cbp, width, source.x, source.y);
                else                               raw = GSMem::ReadCT32(m_vram, tex0.cbp, width, source.x, source.y);
            }

            if (sixteenBit)
            {
                const uint8_t r = static_cast<uint8_t>((raw & 0x1Fu) << 3);
                const uint8_t g = static_cast<uint8_t>(((raw >> 5) & 0x1Fu) << 3);
                const uint8_t b = static_cast<uint8_t>(((raw >> 10) & 0x1Fu) << 3);
                uint8_t a = ((raw >> 15) & 1u) ? state.texa.ta1 : state.texa.ta0;
                if (state.texa.aem && (raw & 0xFFFFu) == 0u) a = 0; // black with the alpha bit set stays opaque
                clut[i] = static_cast<uint32_t>(r) | (static_cast<uint32_t>(g) << 8) |
                          (static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(a) << 24);
            }
            else if (tex0.cpsm == GS_PSM_CT24)
            {
                const uint32_t rgb = raw & 0x00FFFFFFu;
                const uint8_t a = (state.texa.aem && rgb == 0u) ? 0u : state.texa.ta0;
                clut[i] = rgb | (static_cast<uint32_t>(a) << 24);
            }
            else
            {
                clut[i] = raw;
            }
            ch ^= clut[i];
            ch *= 1099511628211ull;
        }
        clutHash = ch;
    }

    TexCacheKey key{};
    key.tbp0 = tex0.tbp0;
    key.tbw = std::max<uint16_t>(tex0.tbw, 1u);
    key.psm = tex0.psm;
    key.w = w;
    key.h = h;
    key.cbp = paletted ? 0u : tex0.cbp;
    key.cpsm = tex0.cpsm;
    key.csa = paletted ? 0u : tex0.csa;
    key.ta0 = state.texa.ta0;
    key.ta1 = state.texa.ta1;
    key.aem = state.texa.aem ? 1u : 0u;
    key.clutHash = clutHash;

    const uint64_t curPageGen = computeTexMaxPageGen();
    auto &gfxCfg = pmw2_gfx::config();
    const uint64_t curSettingsGen = gfxCfg.textureSettingsGeneration.load(std::memory_order_acquire);

    auto &entry = m_texCache[key];
    entry.lastUsedFrame = m_frameCounter;
    if (entry.glTex != 0u && entry.vramGen == curPageGen && entry.settingsGen == curSettingsGen)
    {
        // TEX1 can change without changing the underlying VRAM or palette.
        // HD replacements retain their own linear/mipmap policy.
        if (!entry.hdReplacement && entry.linearFilter != state.linearFilter)
        {
            glBindTexture(GL_TEXTURE_2D, entry.glTex);
            m_glCache.boundTex = entry.glTex;
            const GLint filter = state.linearFilter ? GL_LINEAR : GL_NEAREST;
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
            entry.linearFilter = state.linearFilter;
        }
        m_batchSampling = entry.mipmapped ? 2 : (entry.linearFilter ? 0 : 1);
        addTexTotal();
        return entry.glTex;
    }

    const auto decT0 = s_glPerf ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};

    // Decode PS2 swizzled texture directly from m_vram (lock-free, zero per-pixel mutex!)
    m_texDecodeBuf.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);
    uint8_t *dst = m_texDecodeBuf.data();
    uint8_t *vram = m_vram;
    const uint32_t tbp0 = tex0.tbp0;
    const uint32_t tbw = std::max<uint32_t>(tex0.tbw, 1u);

    if (vram)
    {
        switch (tex0.psm)
        {
        case GS_PSM_T8:
            for (uint32_t y = 0; y < h; ++y)
            {
                uint32_t *rowOut = reinterpret_cast<uint32_t *>(dst + static_cast<size_t>(y) * w * 4u);
                for (uint32_t x = 0; x < w; ++x)
                    rowOut[x] = clut[GSMem::ReadP8(vram, tbp0, tbw, x, y) & 0xFFu];
            }
            break;
        case GS_PSM_T4:
            for (uint32_t y = 0; y < h; ++y)
            {
                uint32_t *rowOut = reinterpret_cast<uint32_t *>(dst + static_cast<size_t>(y) * w * 4u);
                for (uint32_t x = 0; x < w; ++x)
                    rowOut[x] = clut[GSMem::ReadP4(vram, tbp0, tbw, x, y) & 0x0Fu];
            }
            break;
        case GS_PSM_T8H:
            for (uint32_t y = 0; y < h; ++y)
            {
                uint32_t *rowOut = reinterpret_cast<uint32_t *>(dst + static_cast<size_t>(y) * w * 4u);
                for (uint32_t x = 0; x < w; ++x)
                    rowOut[x] = clut[GSMem::ReadP8H(vram, tbp0, tbw, x, y) & 0xFFu];
            }
            break;
        case GS_PSM_T4HL:
            for (uint32_t y = 0; y < h; ++y)
            {
                uint32_t *rowOut = reinterpret_cast<uint32_t *>(dst + static_cast<size_t>(y) * w * 4u);
                for (uint32_t x = 0; x < w; ++x)
                    rowOut[x] = clut[GSMem::ReadP4HL(vram, tbp0, tbw, x, y) & 0x0Fu];
            }
            break;
        case GS_PSM_T4HH:
            for (uint32_t y = 0; y < h; ++y)
            {
                uint32_t *rowOut = reinterpret_cast<uint32_t *>(dst + static_cast<size_t>(y) * w * 4u);
                for (uint32_t x = 0; x < w; ++x)
                    rowOut[x] = clut[GSMem::ReadP4HH(vram, tbp0, tbw, x, y) & 0x0Fu];
            }
            break;
        case GS_PSM_CT32:
            for (uint32_t y = 0; y < h; ++y)
            {
                uint32_t *rowOut = reinterpret_cast<uint32_t *>(dst + static_cast<size_t>(y) * w * 4u);
                for (uint32_t x = 0; x < w; ++x)
                    rowOut[x] = GSMem::ReadCT32(vram, tbp0, tbw, x, y);
            }
            break;
        case GS_PSM_CT24:
            for (uint32_t y = 0; y < h; ++y)
            {
                uint32_t *rowOut = reinterpret_cast<uint32_t *>(dst + static_cast<size_t>(y) * w * 4u);
                for (uint32_t x = 0; x < w; ++x)
                {
                    const uint32_t raw = GSMem::ReadCT24(vram, tbp0, tbw, x, y) & 0x00FFFFFFu;
                    const uint8_t a = (state.texa.aem && raw == 0u) ? 0u : state.texa.ta0;
                    rowOut[x] = raw | (static_cast<uint32_t>(a) << 24);
                }
            }
            break;
        case GS_PSM_CT16:
        case GS_PSM_CT16S:
        {
            const auto read16 = (tex0.psm == GS_PSM_CT16) ? GSMem::ReadCT16 : GSMem::ReadCT16S;
            for (uint32_t y = 0; y < h; ++y)
            {
                uint32_t *rowOut = reinterpret_cast<uint32_t *>(dst + static_cast<size_t>(y) * w * 4u);
                for (uint32_t x = 0; x < w; ++x)
                {
                    const uint32_t raw = read16(vram, tbp0, tbw, x, y);
                    const uint8_t r = static_cast<uint8_t>((raw & 0x1Fu) << 3);
                    const uint8_t g = static_cast<uint8_t>(((raw >> 5) & 0x1Fu) << 3);
                    const uint8_t b = static_cast<uint8_t>(((raw >> 10) & 0x1Fu) << 3);
                    uint8_t a = ((raw >> 15) & 1u) ? state.texa.ta1 : state.texa.ta0;
                    if (state.texa.aem && (raw & 0xFFFFu) == 0u) a = 0; // black with the alpha bit set stays opaque
                    rowOut[x] = static_cast<uint32_t>(r) | (static_cast<uint32_t>(g) << 8) |
                                (static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(a) << 24);
                }
            }
            break;
        }
        default:
            for (uint32_t y = 0; y < h; ++y)
            {
                uint32_t *rowOut = reinterpret_cast<uint32_t *>(dst + static_cast<size_t>(y) * w * 4u);
                for (uint32_t x = 0; x < w; ++x)
                    rowOut[x] = m_vramHelper.ReadVram(tex0.psm, tbp0, tbw, x, y);
            }
            break;
        }
    }
    else
    {
        std::memset(dst, 0, m_texDecodeBuf.size());
    }

    const uint8_t *uploadPixels = dst;
    uint32_t uploadW = w;
    uint32_t uploadH = h;
    bool isHdReplacement = false;
    pmw2_hd_tex::HdImageData hdImg{};

    const bool wantDump = gfxCfg.dumpHdTextures.load(std::memory_order_relaxed);
    const bool wantHd = gfxCfg.enableHdTextures.load(std::memory_order_relaxed) && (pmw2_hd_tex::indexedReplacementCount() > 0u);
    if (wantDump || wantHd)
    {
        const uint64_t texHash = pmw2_hd_tex::computeTextureHash(dst, w, h);
        if (wantDump)
        {
            pmw2_hd_tex::enqueueDump(texHash, w, h, dst);
        }
        if (wantHd && pmw2_hd_tex::tryLoadReplacement(texHash, hdImg))
        {
            uploadPixels = hdImg.rgba.data();
            uploadW = hdImg.width;
            uploadH = hdImg.height;
            isHdReplacement = true;
        }
    }

    const bool newTex = (entry.glTex == 0u);
    if (newTex)
        glGenTextures(1, &entry.glTex);
    glBindTexture(GL_TEXTURE_2D, entry.glTex);
    m_glCache.boundTex = entry.glTex;
    if (newTex || entry.uploadedW != uploadW || entry.uploadedH != uploadH)
    {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                     static_cast<GLsizei>(uploadW), static_cast<GLsizei>(uploadH),
                     0, GL_RGBA, GL_UNSIGNED_BYTE, uploadPixels);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        entry.uploadedW = uploadW;
        entry.uploadedH = uploadH;
    }
    else
    {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                        static_cast<GLsizei>(uploadW), static_cast<GLsizei>(uploadH),
                        GL_RGBA, GL_UNSIGNED_BYTE, uploadPixels);
    }

    const bool useLinear = state.linearFilter || isHdReplacement;
    // Only generate mipmaps on genuine HD replacement textures; raw PS2 VRAM textures use sprite atlases
    // and alpha cutouts where OpenGL trilinear mipmaps cause shimmering/flickering and GPU upload stalls.
    const bool useMipmaps = isHdReplacement && gfxCfg.enableMipmaps.load(std::memory_order_relaxed) &&
                            g_gl.glGenerateMipmap != nullptr && (uploadW > 1u || uploadH > 1u);
    if (useMipmaps)
    {
        g_gl.glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    else
    {
        const GLint filter = useLinear ? GL_LINEAR : GL_NEAREST;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    }

    if (m_maxAnisotropy > 1.0f && useMipmaps)
    {
        const float reqAniso = std::clamp(static_cast<float>(gfxCfg.anisotropicFiltering.load(std::memory_order_relaxed)), 1.0f, m_maxAnisotropy);
        glTexParameterf(GL_TEXTURE_2D, kGL_TEXTURE_MAX_ANISOTROPY_EXT, reqAniso);
    }

    entry.vramGen = curPageGen;
    entry.linearFilter = useLinear;
    entry.hdReplacement = isHdReplacement;
    entry.mipmapped = useMipmaps;
    m_batchSampling = useMipmaps ? 2 : (useLinear ? 0 : 1);
    entry.settingsGen = curSettingsGen;

    // Simple LRU eviction to keep GPU texture memory bounded across long multi-level sessions
    if (m_texCache.size() > 1024u)
    {
        for (auto it = m_texCache.begin(); it != m_texCache.end();)
        {
            if (m_frameCounter - it->second.lastUsedFrame > 240u && it->second.glTex != entry.glTex)
            {
                if (it->second.glTex) glDeleteTextures(1, &it->second.glTex);
                it = m_texCache.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }
    if (s_glPerf)
    {
        g_glPerfBreak.texDecodeMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - decT0).count();
        ++g_glPerfBreak.texDecodeCnt;
    }
    addTexTotal();
    return entry.glTex;
}

void GSGlBackend::flushVertexBatch(const GlVertex *verts, uint32_t vertCount)
{
    if (!verts || vertCount == 0u || !m_hasBatchState)
        return;

    const GSDrawState &st = m_batchState;
    const GSContext &ctx = st.context;
    const uint32_t fbwPx = std::max<uint32_t>(ctx.frame.fbw, 1u) * 64u;
    const uint32_t fbhPx = std::max<uint32_t>(static_cast<uint32_t>(ctx.scissor.y1) + 1u, 512u);
    GlFbo &fbo = getOrCreateFbo(ctx.frame.fbp, fbwPx, fbhPx);
    fbo.drawSerial = m_frameCounter;
    fbo.lastDrawGen = m_vramGen;
    fbo.hasContent = true;

    if (m_lastBoundFbo != fbo.fbo || m_lastBoundFboW != fbo.pixelW || m_lastBoundFboH != fbo.pixelH)
    {
        g_gl.glBindFramebuffer(kGL_FRAMEBUFFER, fbo.fbo);
        glViewport(0, 0, static_cast<GLsizei>(fbo.pixelW), static_cast<GLsizei>(fbo.pixelH));
        m_lastBoundFbo = fbo.fbo;
        m_lastBoundFboW = fbo.pixelW;
        m_lastBoundFboH = fbo.pixelH;
    }

    // Scissor (with ndcY = (y/fbH)*2 - 1, y=0 is at bottom-left of FBO, matching glScissor directly!)
    const int sx0 = static_cast<int>(ctx.scissor.x0 * m_scale);
    const int sy0 = static_cast<int>(ctx.scissor.y0 * m_scale);
    const int sw = std::max(0, static_cast<int>((ctx.scissor.x1 - ctx.scissor.x0 + 1u) * m_scale));
    const int sh = std::max(0, static_cast<int>((ctx.scissor.y1 - ctx.scissor.y0 + 1u) * m_scale));
    if (!m_glCache.valid || m_glCache.sx0 != sx0 || m_glCache.sy0 != sy0 || m_glCache.sw != sw || m_glCache.sh != sh)
    {
        if (!m_glCache.valid)
        {
            glDisable(GL_CULL_FACE);
            glDisable(GL_DITHER); // on by default, and what it does is up to the driver
            glEnable(GL_SCISSOR_TEST);
        }
        glScissor(sx0, sy0, sw, sh);
        m_glCache.sx0 = sx0; m_glCache.sy0 = sy0; m_glCache.sw = sw; m_glCache.sh = sh;
    }

    // Depth test
    const GLenum depthFunc = glDepthFuncFromTest(ctx.test);
    const bool samplingOwnZbuf = st.prim.tme && ((ctx.tex0.tbp0 % 32u) == 0u) && ((ctx.tex0.tbp0 / 32u) == ctx.zbuf.zbp);
    if (!ctx.zbuf.zmask && depthFunc != GL_ALWAYS && !samplingOwnZbuf)
        m_zbpDrawGen[ctx.zbuf.zbp] = m_vramGen;
    const bool wantDepthEnable = !(depthFunc == GL_ALWAYS && ctx.zbuf.zmask);
    const bool wantDepthMask = wantDepthEnable && !ctx.zbuf.zmask;
    if (wantDepthEnable)
        attachDepthForZbp(fbo, ctx.frame.fbp, ctx.zbuf.zbp, wantDepthMask);
    if (!m_glCache.valid || m_glCache.depthEnabled != wantDepthEnable ||
        (wantDepthEnable && m_glCache.depthFunc != depthFunc) || m_glCache.depthMask != wantDepthMask)
    {
        if (wantDepthEnable)
        {
            if (!m_glCache.valid || !m_glCache.depthEnabled) glEnable(GL_DEPTH_TEST);
            if (!m_glCache.valid || m_glCache.depthFunc != depthFunc)
            {
                glDepthFunc(depthFunc);
                m_glCache.depthFunc = depthFunc;
            }
        }
        else
        {
            if (!m_glCache.valid || m_glCache.depthEnabled) glDisable(GL_DEPTH_TEST);
            if (!m_glCache.valid) m_glCache.depthFunc = 0u;
        }
        if (!m_glCache.valid || m_glCache.depthMask != wantDepthMask)
            glDepthMask(wantDepthMask ? GL_TRUE : GL_FALSE);
        m_glCache.depthEnabled = wantDepthEnable;
        m_glCache.depthMask = wantDepthMask;
    }

    // Color mask (respecting fbmsk)
    const uint32_t fbmsk = ctx.frame.fbmsk;
    if (!m_glCache.valid || m_glCache.fbmsk != fbmsk)
    {
        glColorMask((fbmsk & 0x000000FFu) != 0x000000FFu,
                    (fbmsk & 0x0000FF00u) != 0x0000FF00u,
                    (fbmsk & 0x00FF0000u) != 0x00FF0000u,
                    (fbmsk & 0xFF000000u) != 0xFF000000u);
        m_glCache.fbmsk = fbmsk;
    }

    // Alpha blending
    float alphaScale = 1.0f;
    if (st.prim.abe)
    {
        uint8_t A = static_cast<uint8_t>((ctx.alpha >> 0) & 3u);
        uint8_t B = static_cast<uint8_t>((ctx.alpha >> 2) & 3u);
        const uint8_t C = static_cast<uint8_t>((ctx.alpha >> 4) & 3u);
        uint8_t D = static_cast<uint8_t>((ctx.alpha >> 6) & 3u);
        if (A == 3u) A = 2u;
        if (B == 3u) B = 2u;
        if (D == 3u) D = 2u;
        if (A != B && C == 0u)
            alphaScale = 255.0f / 128.0f;
        if (!m_glCache.valid || !m_glCache.blendEnabled || m_glCache.alphaReg != ctx.alpha)
        {
            if (!m_glCache.valid || !m_glCache.blendEnabled)
                glEnable(GL_BLEND);
            m_glCache.blendEnabled = true;
            m_glCache.alphaReg = ctx.alpha;
            const uint8_t fixByte = static_cast<uint8_t>((ctx.alpha >> 32) & 0xFFu);
            const float fix = std::clamp(static_cast<float>(fixByte) / 128.0f, 0.0f, 1.0f);
            g_gl.glBlendColor(0.0f, 0.0f, 0.0f, fix);

        if (A == B) // (A - A)*C + D = D
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            if (D == 0)
                g_gl.glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ONE, GL_ZERO);
            else if (D == 1)
                g_gl.glBlendFuncSeparate(GL_ZERO, GL_ONE, GL_ONE, GL_ZERO);
            else
                g_gl.glBlendFuncSeparate(GL_ZERO, GL_ZERO, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 1 && C == 0 && D == 1) // Cs*As + Cd*(1-As)
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 1 && C == 1 && D == 1) // Cs*Ad + Cd*(1-Ad)
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 2 && C == 0 && D == 1) // Cs*As + Cd (additive)
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 2 && C == 1 && D == 1) // Cs*Ad + Cd
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_DST_ALPHA, GL_ONE, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 2 && C == 2 && D == 1) // Cs*FIX + Cd
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(kGL_CONSTANT_ALPHA, GL_ONE, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 1 && C == 2 && D == 1) // Cs*FIX + Cd*(1-FIX)
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(kGL_CONSTANT_ALPHA, kGL_ONE_MINUS_CONSTANT_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 2 && B == 0 && C == 0 && D == 1) // Cd - Cs*As
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_REVERSE_SUBTRACT, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ONE, GL_ZERO);
        }
        else if (A == 2 && B == 0 && C == 2 && D == 1) // Cd - Cs*FIX
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_REVERSE_SUBTRACT, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(kGL_CONSTANT_ALPHA, GL_ONE, GL_ONE, GL_ZERO);
        }
        else if (A == 2 && B == 1 && C == 0 && D == 1) // Cd*(1-As) (shadow / darken)
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 2 && B == 1 && C == 2 && D == 1) // Cd*(1-FIX)
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_ZERO, kGL_ONE_MINUS_CONSTANT_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 1 && B == 2 && C == 0 && D == 0) // Cd*As + Cs
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_ONE, GL_SRC_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 1 && B == 2 && C == 2 && D == 0) // Cd*FIX + Cs (additive when FIX=128)
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_ONE, kGL_CONSTANT_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 1 && B == 0 && C == 0 && D == 0) // Cd*As + Cs*(1-As)
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_ONE_MINUS_SRC_ALPHA, GL_SRC_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 1 && B == 0 && C == 1 && D == 0) // Cd*Ad + Cs*(1-Ad)
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_ONE_MINUS_DST_ALPHA, GL_DST_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 1 && B == 0 && C == 2 && D == 0) // Cd*FIX + Cs*(1-FIX)
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(kGL_ONE_MINUS_CONSTANT_ALPHA, kGL_CONSTANT_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 1 && B == 0 && C == 2 && D == 2) // (Cd - Cs)*FIX (subtractive)
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_REVERSE_SUBTRACT, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(kGL_CONSTANT_ALPHA, kGL_CONSTANT_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 1 && B == 0 && C == 0 && D == 2) // (Cd - Cs)*As
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_REVERSE_SUBTRACT, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_SRC_ALPHA, GL_SRC_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 1 && C == 2 && D == 2) // (Cs - Cd)*FIX
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_SUBTRACT, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(kGL_CONSTANT_ALPHA, kGL_CONSTANT_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 1 && C == 0 && D == 2) // (Cs - Cd)*As
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_SUBTRACT, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_SRC_ALPHA, GL_SRC_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 2 && C == 0 && D == 2) // Cs*As
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_SRC_ALPHA, GL_ZERO, GL_ONE, GL_ZERO);
        }
        else if (A == 0 && B == 2 && C == 2 && D == 2) // Cs*FIX
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(kGL_CONSTANT_ALPHA, GL_ZERO, GL_ONE, GL_ZERO);
        }
        else if (A == 1 && B == 2 && C == 0 && D == 2) // Cd*As
        {
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_ZERO, GL_SRC_ALPHA, GL_ONE, GL_ZERO);
        }
        else if (A == 1 && B == 2 && C == 2 && D == 2) // Cd*FIX
        {
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_ZERO, kGL_CONSTANT_ALPHA, GL_ONE, GL_ZERO);
        }
        else
        {
            static uint32_t s_seenOther = 0u;
            if (s_seenOther < 8u)
            {
                ++s_seenOther;
                std::fprintf(stderr, "[GSGlBackend:alpha] unhandled A=%u B=%u C=%u D=%u FIX=%u tme=%d tcc=%d tfx=%u\n",
                             A, B, C, D, fixByte, st.prim.tme ? 1 : 0, st.context.tex0.tcc, st.context.tex0.tfx);
            }
            alphaScale = 255.0f / 128.0f;
            g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
            g_gl.glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
        }
        }
    }
    else
    {
        if (!m_glCache.valid || m_glCache.blendEnabled)
        {
            glDisable(GL_BLEND);
            m_glCache.blendEnabled = false;
        }
    }

    const float fbW = static_cast<float>(fbo.logicalW);
    const float fbH = static_cast<float>(fbo.logicalH);
    if (!m_glCache.valid || m_glCache.fbW != fbW || m_glCache.fbH != fbH)
    {
        g_gl.glUniform2f(m_uFbSize, fbW, fbH);
        m_glCache.fbW = fbW; m_glCache.fbH = fbH;
    }
    if (!m_glCache.valid)
    {
        g_gl.glUniform1i(m_uTex, 0);
        g_gl.glActiveTexture(kGL_TEXTURE0);
    }
    const int tmeVal = st.prim.tme ? 1 : 0;
    if (!m_glCache.valid || m_glCache.tme != tmeVal) { g_gl.glUniform1i(m_uTme, tmeVal); m_glCache.tme = tmeVal; }
    if (!m_glCache.valid || m_glCache.tfx != st.context.tex0.tfx) { g_gl.glUniform1i(m_uTfx, st.context.tex0.tfx); m_glCache.tfx = st.context.tex0.tfx; }
    if (!m_glCache.valid || m_glCache.tcc != st.context.tex0.tcc) { g_gl.glUniform1i(m_uTcc, st.context.tex0.tcc); m_glCache.tcc = st.context.tex0.tcc; }
    const int fstVal = st.prim.fst ? 1 : 0;
    if (!m_glCache.valid || m_glCache.fst != fstVal) { g_gl.glUniform1i(m_uFst, fstVal); m_glCache.fst = fstVal; }
    const uint16_t tw = std::max<uint16_t>(st.textureWidth, 1u);
    const uint16_t th = std::max<uint16_t>(st.textureHeight, 1u);
    if (!m_glCache.valid || m_glCache.texW != tw || m_glCache.texH != th)
    {
        g_gl.glUniform2f(m_uTexSize, static_cast<float>(tw), static_cast<float>(th));
        m_glCache.texW = tw; m_glCache.texH = th;
    }

    if (!m_glCache.valid || m_glCache.clamp != ctx.clamp)
    {
        const int wrapU = static_cast<int>(ctx.clamp & 3u);
        const int wrapV = static_cast<int>((ctx.clamp >> 2) & 3u);
        const float minU = static_cast<float>((ctx.clamp >> 4) & 0x3FFu);
        const float maxU = static_cast<float>((ctx.clamp >> 14) & 0x3FFu);
        const float minV = static_cast<float>((ctx.clamp >> 24) & 0x3FFu);
        const float maxV = static_cast<float>((ctx.clamp >> 34) & 0x3FFu);
        g_gl.glUniform2i(m_uClampMode, wrapU, wrapV);
        g_gl.glUniform4f(m_uClampBounds, minU, maxU, minV, maxV);
        m_glCache.clamp = ctx.clamp;
    }

    const uint64_t alphaTestBits = ctx.test & 0xFFFull;
    if (!m_glCache.valid || m_glCache.testAlphaBits != alphaTestBits)
    {
        const int ate = static_cast<int>(alphaTestBits & 1ull);
        const int atst = static_cast<int>((alphaTestBits >> 1) & 7ull);
        const int aref = static_cast<int>((alphaTestBits >> 4) & 0xFFull);
        g_gl.glUniform3i(m_uAlphaTest, ate, atst, aref);
        m_glCache.testAlphaBits = alphaTestBits;
    }
    const int fogEn = st.prim.fge ? 1 : 0;
    if (!m_glCache.valid || m_glCache.fogEnable != fogEn) { g_gl.glUniform1i(m_uFogEnable, fogEn); m_glCache.fogEnable = fogEn; }
    if (!m_glCache.valid || m_glCache.fogR != st.fogR || m_glCache.fogG != st.fogG || m_glCache.fogB != st.fogB)
    {
        g_gl.glUniform3f(m_uFogColor, st.fogR / 255.0f, st.fogG / 255.0f, st.fogB / 255.0f);
        m_glCache.fogR = st.fogR; m_glCache.fogG = st.fogG; m_glCache.fogB = st.fogB;
    }
    if (!m_glCache.valid || m_glCache.alphaScale != alphaScale)
    {
        g_gl.glUniform1f(m_uAlphaScale, alphaScale);
        m_glCache.alphaScale = alphaScale;
    }

    const std::array<int, 3> texa = st.prim.tme ? m_batchTexa : std::array<int, 3>{};
    if (!m_glCache.valid || m_glCache.texa != texa)
    {
        g_gl.glUniform3i(m_uTexa, texa[0], texa[1], texa[2]);
        m_glCache.texa = texa;
    }
    const std::array<float, 2> uvScale = st.prim.tme ? m_batchUvScale : std::array<float, 2>{1.0f, 1.0f};
    if (!m_glCache.valid || m_glCache.uvScale != uvScale)
    {
        g_gl.glUniform2f(m_uTexUvScale, uvScale[0], uvScale[1]);
        m_glCache.uvScale = uvScale;
    }
    const int sampling = st.prim.tme ? m_batchSampling : 0;
    if (!m_glCache.valid || m_glCache.sampling != sampling)
    {
        g_gl.glUniform1i(m_uSampling, sampling);
        m_glCache.sampling = sampling;
    }
    if (!m_glCache.valid || m_glCache.maskPass != 0)
    {
        g_gl.glUniform1i(m_uMaskPass, 0);
        m_glCache.maskPass = 0;
    }

    const uint32_t wantTex = st.prim.tme ? m_batchBoundTex : m_whiteTex;
    if (!m_glCache.valid || m_glCache.boundTex != wantTex)
    {
        glBindTexture(GL_TEXTURE_2D, wantTex);
        m_glCache.boundTex = wantTex;
    }
    m_glCache.valid = true;

    const GLint firstVert = static_cast<GLint>(verts - m_execVerts.data());

    // glColorMask only covers whole channels. PMW2 keeps bit 7 of each channel (FBMSK 00808080) to
    // turn its shadow counter into a mask: dst = (dst & mask) | (src & ~mask). Logic operations
    // replace blending, so this applies to unblended draws only.
    bool partialMask = false;
    for (uint32_t shift = 0u; shift < 32u; shift += 8u)
    {
        const uint32_t channel = (fbmsk >> shift) & 0xFFu;
        partialMask |= channel != 0u && channel != 0xFFu;
    }
    if (partialMask && !st.prim.abe)
    {
        g_gl.glUniform4f(m_uMask, static_cast<float>(fbmsk & 0xFFu), static_cast<float>((fbmsk >> 8) & 0xFFu),
                         static_cast<float>((fbmsk >> 16) & 0xFFu), static_cast<float>(fbmsk >> 24));
        glEnable(GL_COLOR_LOGIC_OP);
        glLogicOp(GL_AND);
        g_gl.glUniform1i(m_uMaskPass, 1);
        glDrawArrays(m_batchPrimMode, firstVert, static_cast<GLsizei>(vertCount));
        glLogicOp(GL_OR);
        g_gl.glUniform1i(m_uMaskPass, 2);
        glDrawArrays(m_batchPrimMode, firstVert, static_cast<GLsizei>(vertCount));
        glLogicOp(GL_COPY);
        glDisable(GL_COLOR_LOGIC_OP);
        m_glCache.maskPass = 2;
        return;
    }
    glDrawArrays(m_batchPrimMode, firstVert, static_cast<GLsizei>(vertCount));
}

void GSGlBackend::executeCommandList(std::vector<PendingCmd> &cmds)
{
    m_hasBatchState = false;
    m_glCache.valid = false;
    g_gl.glUseProgram(m_program);
    m_lastBoundFbo = 0u;
    g_gl.glBindVertexArray(m_vao);
    g_gl.glBindBuffer(kGL_ARRAY_BUFFER, m_vbo);
    if (!m_execVerts.empty())
    {
        const size_t needBytes = m_execVerts.size() * sizeof(GlVertex);
        if (needBytes > m_vboCapacity)
        {
            m_vboCapacity = std::max(needBytes, m_vboCapacity * 2u);
            g_gl.glBufferData(kGL_ARRAY_BUFFER, static_cast<GLsizeiptr>(m_vboCapacity), nullptr, kGL_STREAM_DRAW);
        }
        else
        {
            // Explicit buffer orphaning prevents driver stalls waiting on previous frame's VBO.
            g_gl.glBufferData(kGL_ARRAY_BUFFER, static_cast<GLsizeiptr>(m_vboCapacity), nullptr, kGL_STREAM_DRAW);
        }
        g_gl.glBufferSubData(kGL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(needBytes), m_execVerts.data());
    }

    for (auto &cmd : cmds)
    {
        switch (cmd.kind)
        {
        case PendingCmd::Kind::Reset:
            m_hasBatchState = false;
            m_vramGen++;
            m_zbpDrawGen.clear();
            m_clutLoaded = false;
            m_clutCbp[0] = m_clutCbp[1] = 0u;
            std::memset(m_clut, 0, sizeof(m_clut));
            for (auto &[k, f] : m_fbos) f.hasContent = false;
            break;

        case PendingCmd::Kind::LoadClut:
        {
            const GSTex0Reg &t0 = cmd.tex0;
            const GSTexClutReg &tc = cmd.texclut;
            bool doLoad = false;
            switch (t0.cld)
            {
            case 1u:
                doLoad = true;
                break;
            case 2u:
                m_clutCbp[0] = t0.cbp;
                doLoad = true;
                break;
            case 3u:
                m_clutCbp[1] = t0.cbp;
                doLoad = true;
                break;
            case 4u:
                if (m_clutCbp[0] != t0.cbp || !m_clutLoaded)
                {
                    m_clutCbp[0] = t0.cbp;
                    doLoad = true;
                }
                break;
            case 5u:
                if (m_clutCbp[1] != t0.cbp || !m_clutLoaded)
                {
                    m_clutCbp[1] = t0.cbp;
                    doLoad = true;
                }
                break;
            default:
                break;
            }
            if (doLoad && m_vram)
            {
                const bool fourBit = (t0.psm == GS_PSM_T4 || t0.psm == GS_PSM_T4HL || t0.psm == GS_PSM_T4HH);
                const bool eightBit = (t0.psm == GS_PSM_T8 || t0.psm == GS_PSM_T8H);
                const bool sixteenBit = (t0.cpsm == GS_PSM_CT16 || t0.cpsm == GS_PSM_CT16S);
                const bool thirtyTwoBit = (t0.cpsm == GS_PSM_CT32 || t0.cpsm == GS_PSM_CT24);
                if ((fourBit || eightBit) && (sixteenBit || thirtyTwoBit))
                {
                    const uint32_t entryCount = fourBit ? 16u : 256u;
                    const uint32_t csaMask = sixteenBit ? 0x1Fu : 0x0Fu;
                    const uint32_t destBase = (static_cast<uint32_t>(t0.csa) & csaMask) << 4u;
                    const bool loadCsm1Suffix = (t0.csm == 0u && thirtyTwoBit && !fourBit);
                    const uint32_t firstEntry = loadCsm1Suffix ? destBase : 0u;
                    for (uint32_t entry = firstEntry; entry < entryCount; ++entry)
                    {
                        uint32_t sx = 0u, sy = 0u, sw = 1u;
                        if (t0.csm == 0u)
                        {
                            const auto source = GSMem::ClutCsm1Coordinates(entry);
                            sx = source.x;
                            sy = source.y;
                        }
                        else
                        {
                            sw = tc.cbw != 0u ? static_cast<uint32_t>(tc.cbw) : 1u;
                            sx = (static_cast<uint32_t>(tc.cou) << 4u) + entry;
                            sy = tc.cov;
                        }
                        uint32_t raw = 0u;
                        if (t0.cpsm == GS_PSM_CT16)       raw = GSMem::ReadCT16(m_vram, t0.cbp, sw, sx, sy);
                        else if (t0.cpsm == GS_PSM_CT16S) raw = GSMem::ReadCT16S(m_vram, t0.cbp, sw, sx, sy);
                        else if (t0.cpsm == GS_PSM_CT24)  raw = GSMem::ReadCT24(m_vram, t0.cbp, sw, sx, sy);
                        else                              raw = GSMem::ReadCT32(m_vram, t0.cbp, sw, sx, sy);
                        const uint32_t dstIdx = (loadCsm1Suffix ? entry : (destBase + entry)) & (sixteenBit ? 0x1FFu : 0x0FFu);
                        if (sixteenBit)
                        {
                            m_clut[dstIdx] = static_cast<uint16_t>(raw);
                        }
                        else
                        {
                            m_clut[dstIdx] = static_cast<uint16_t>(raw & 0xFFFFu);
                            m_clut[dstIdx + 256u] = static_cast<uint16_t>(raw >> 16u);
                        }
                    }
                    m_clutLoaded = true;
                }
            }
            break;
        }

        case PendingCmd::Kind::BeginTransfer:
            m_activeTransfer = cmd.transfer;
            m_activeTransferBytes = 0u;
            m_vramHelper.BeginTransfer(cmd.transfer);
            if (cmd.transfer.direction == 2u) // Local-to-local VRAM copy modifies destination pages
            {
                ++m_vramGen;
                const uint32_t dbw = std::max<uint32_t>(cmd.transfer.bitbltbuf.dbw, 1u);
                const uint8_t dpsm = cmd.transfer.bitbltbuf.dpsm;
                const uint32_t pageW = (dpsm == GS_PSM_T4 || dpsm == GS_PSM_T8) ? 128u : 64u;
                const uint32_t pageH = (dpsm == GS_PSM_T4) ? 128u
                                     : (dpsm == GS_PSM_T8 || dpsm == GS_PSM_CT16 || dpsm == GS_PSM_CT16S) ? 64u
                                     : 32u;
                const uint32_t basePage = cmd.transfer.bitbltbuf.dbp / 32u;
                const uint32_t rrw = std::max<uint32_t>(cmd.transfer.trxreg.rrw, 1u);
                const uint32_t rrh = std::max<uint32_t>(cmd.transfer.trxreg.rrh, 1u);
                const uint32_t rowStart = cmd.transfer.trxpos.dsay / pageH;
                const uint32_t rowEnd = (cmd.transfer.trxpos.dsay + rrh - 1u) / pageH;
                const uint32_t colStart = cmd.transfer.trxpos.dsax / pageW;
                const uint32_t colEnd = (cmd.transfer.trxpos.dsax + rrw - 1u) / pageW;
                const uint32_t pageStride = (dpsm == GS_PSM_T4 || dpsm == GS_PSM_T8) ? std::max<uint32_t>(dbw / 2u, 1u) : dbw;
                for (uint32_t pr = rowStart; pr <= rowEnd; ++pr)
                    for (uint32_t pc = colStart; pc <= colEnd; ++pc)
                        m_pageGen[(basePage + pr * pageStride + pc) & 511u] = m_vramGen;
                if (auto itFbo = m_fbos.find((basePage + rowStart * pageStride) & 511u); itFbo != m_fbos.end())
                    itFbo->second.lastUploadGen = m_vramGen;
            }
            break;

        case PendingCmd::Kind::UploadImage:
        {
            static const bool s_glPerf = std::getenv("PS2X_PERF_LOG") != nullptr;
            const auto upT0 = s_glPerf ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
            if (isRedundantUpload(cmd.uploadBytes))
                break;
            m_activeTransferBytes += static_cast<uint32_t>(cmd.uploadBytes.size());
            m_vramHelper.UploadImage(cmd.uploadBytes.data(), static_cast<uint32_t>(cmd.uploadBytes.size()));
            if (s_glPerf)
            {
                g_glPerfBreak.uploadMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - upT0).count();
                ++g_glPerfBreak.uploadCnt;
            }
            ++m_vramGen;
            // CLD comparison registers are independent of writes to source VRAM.
            const uint32_t dbp = m_activeTransfer.bitbltbuf.dbp;
            const uint32_t dbw = std::max<uint32_t>(m_activeTransfer.bitbltbuf.dbw, 1u);
            const uint8_t dpsm = m_activeTransfer.bitbltbuf.dpsm;
            const auto page = gsPageExtent(dpsm);
            const uint32_t pageW = page.x;
            const uint32_t pageH = page.y;
            const uint32_t basePage = dbp / 32u;
            const uint32_t pageStride = dbw * 64u / pageW;
            const uint32_t startBlock = dbp & 16383u;
            const uint32_t uploadBlocks = std::clamp((static_cast<uint32_t>(cmd.uploadBytes.size()) + 255u) / 256u, 1u, 4096u);
            const uint32_t endPageByBytes = ((startBlock + uploadBlocks - 1u) / 32u) & 511u;
            const uint32_t numPagesByBytes = std::clamp(((endPageByBytes + 512u - (basePage & 511u)) & 511u) + 1u, 1u, 128u);

            // Always mark exact linear block & page span (handles non-page-aligned dbp % 32 != 0
            // and small <= 1024-byte textures/chunks so stale VRAM never leaks into m_texCache).
            for (uint32_t b = 0; b < std::min<uint32_t>(uploadBlocks, 64u); ++b)
                m_blockGen[(startBlock + b) & 16383u] = m_vramGen;
            for (uint32_t p = 0; p < numPagesByBytes; ++p)
            {
                const uint32_t pg = (basePage + p) & 511u;
                m_pageGen[pg] = m_vramGen;
                m_zbpDrawGen.erase(pg);
            }

            if (m_activeTransfer.trxreg.rrw > 0u && m_activeTransfer.trxreg.rrh > 0u)
            {
                const uint32_t rowStart = m_activeTransfer.trxpos.dsay / pageH;
                const uint32_t rowEnd = (m_activeTransfer.trxpos.dsay + m_activeTransfer.trxreg.rrh - 1u) / pageH;
                const uint32_t colStart = m_activeTransfer.trxpos.dsax / pageW;
                const uint32_t colEnd = (m_activeTransfer.trxpos.dsax + m_activeTransfer.trxreg.rrw - 1u) / pageW;
                const uint32_t unalignedSpill = ((dbp & 31u) != 0u) ? 1u : 0u;
                for (uint32_t pr = rowStart; pr <= rowEnd; ++pr)
                    for (uint32_t pc = colStart; pc <= colEnd; ++pc)
                    {
                        const uint32_t pg = (basePage + pr * pageStride + pc) & 511u;
                        m_pageGen[pg] = m_vramGen;
                        m_zbpDrawGen.erase(pg);
                        if (unalignedSpill)
                        {
                            const uint32_t pgNext = (pg + 1u) & 511u;
                            m_pageGen[pgNext] = m_vramGen;
                            m_zbpDrawGen.erase(pgNext);
                        }
                    }
                if (auto itFbo = m_fbos.find((basePage + rowStart * pageStride) & 511u); itFbo != m_fbos.end())
                    itFbo->second.lastUploadGen = m_vramGen;
            }
            else
            {
                if (auto itFbo = m_fbos.find(basePage & 511u); itFbo != m_fbos.end())
                    itFbo->second.lastUploadGen = m_vramGen;
            }
            break;
        }

        case PendingCmd::Kind::TextureFlush:
            // TEXFLUSH does not modify VRAM; do not invalidate the GL texture cache!
            break;

        case PendingCmd::Kind::ClearFramebuffer:
        {
            m_hasBatchState = false;
            m_glCache.valid = false;
            const auto &ctx = cmd.clearCtx;
            const uint32_t fbwPx = std::max<uint32_t>(ctx.frame.fbw, 1u) * 64u;
            const uint32_t fbhPx = std::max<uint32_t>(static_cast<uint32_t>(ctx.scissor.y1) + 1u, 512u);
            GlFbo &fbo = getOrCreateFbo(ctx.frame.fbp, fbwPx, fbhPx);
            fbo.drawSerial = m_frameCounter;
            fbo.lastDrawGen = m_vramGen;
            fbo.hasContent = true;
            g_gl.glBindFramebuffer(kGL_FRAMEBUFFER, fbo.fbo);
            m_lastBoundFbo = fbo.fbo;
            m_lastBoundFboW = fbo.pixelW;
            m_lastBoundFboH = fbo.pixelH;
            glDisable(GL_SCISSOR_TEST);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthMask(GL_TRUE);
            glClearColor(((cmd.clearRgba >> 0) & 0xFFu) / 255.0f,
                         ((cmd.clearRgba >> 8) & 0xFFu) / 255.0f,
                         ((cmd.clearRgba >> 16) & 0xFFu) / 255.0f,
                         ((cmd.clearRgba >> 24) & 0xFFu) / 255.0f);
            glClearDepth(0.0);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            break;
        }

        case PendingCmd::Kind::Draw:
        {
            if (cmd.drawVertCount == 0u || cmd.drawFirstVert + cmd.drawVertCount > m_execVerts.size())
                break;
            static const bool s_glPerf = std::getenv("PS2X_PERF_LOG") != nullptr;
            m_batchState = cmd.drawState;
            m_batchPrimMode = cmd.drawPrimMode;
            m_hasBatchState = true;
            m_batchBoundTex = cmd.drawState.prim.tme ? getOrUploadTexture(cmd.drawState) : m_whiteTex;
            const auto drT0 = s_glPerf ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
            flushVertexBatch(m_execVerts.data() + cmd.drawFirstVert, cmd.drawVertCount);
            if (s_glPerf)
            {
                g_glPerfBreak.drawMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - drT0).count();
                ++g_glPerfBreak.drawCnt;
            }
            break;
        }
        }
    }
}

bool GSGlBackend::ExecuteAndGetPresentTexture(const GSPresentationRequest &request,
                                              uint32_t &outGlTexId,
                                              uint32_t &outTexW,
                                              uint32_t &outTexH,
                                              uint32_t &outSrcW,
                                              uint32_t &outSrcH,
                                              uint32_t &outDisplayFbp,
                                              uint32_t &outSourceFbp,
                                              bool &outUsedPreferred)
{
    if (!ensureGlInitialized())
        return false;

    UploadScope uploadScope;
    std::unique_lock<std::mutex> execLock(m_execMutex);
    // Clear on the render thread, outside the queue lock. Recycle capacity
    // through pending/frame swaps instead of freeing the command list every present.
    auto &cmds = m_execCmds;
    cmds.clear();
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        // Staging belongs to the producer. Its writes do not take m_queueMutex.
        // Only consume commands and vertices already committed under that mutex.
        if (m_pendingCmds.empty() && !m_has3dFrameInProgress && !m_frameCmds.empty())
        {
            publishFrameAlreadyLocked();
        }
        cmds.swap(m_pendingCmds);
        m_execVerts.clear();
        m_execVerts.swap(m_pendingVerts);
        m_pendingUploadBytes = 0u;
        m_pendingBytes.store(0u, std::memory_order_relaxed);
    }

    ++m_frameCounter;
    if (!cmds.empty())
    {
        // Save Raylib OpenGL state so we never interfere with Raylib's own rendering!
        GLint prevFbo = 0, prevProg = 0, prevVao = 0, prevVbo = 0, prevActiveTex = 0;
        GLint prevViewport[4]{};
        GLint prevScissor[4]{};
        GLboolean prevScissorOn = glIsEnabled(GL_SCISSOR_TEST);
        GLboolean prevDepthOn = glIsEnabled(GL_DEPTH_TEST);
        GLboolean prevBlendOn = glIsEnabled(GL_BLEND);
        glGetIntegerv(kGL_FRAMEBUFFER_BINDING, &prevFbo);
        glGetIntegerv(kGL_CURRENT_PROGRAM, &prevProg);
        glGetIntegerv(kGL_VERTEX_ARRAY_BINDING, &prevVao);
        glGetIntegerv(kGL_ARRAY_BUFFER_BINDING, &prevVbo);
        glGetIntegerv(kGL_ACTIVE_TEXTURE, &prevActiveTex);
        glGetIntegerv(GL_VIEWPORT, prevViewport);
        glGetIntegerv(GL_SCISSOR_BOX, prevScissor);

        static const bool s_glPerf = std::getenv("PS2X_PERF_LOG") != nullptr;
        const auto glT0 = s_glPerf ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
        const size_t cmdCount = cmds.size();
        const size_t vertCount = m_execVerts.size();
        const uint64_t drawCntBefore = s_glPerf ? g_glPerfBreak.drawCnt : 0u;
        const double upBefore = s_glPerf ? g_glPerfBreak.uploadMs : 0.0;
        const double fbBefore = s_glPerf ? g_glPerfBreak.feedbackMs : 0.0;
        const double decBefore = s_glPerf ? g_glPerfBreak.texDecodeMs : 0.0;
        const double drawBefore = s_glPerf ? g_glPerfBreak.drawMs : 0.0;
        executeCommandList(cmds);
        execLock.unlock();
        if (s_glPerf)
        {
            static auto s_glWinStart = std::chrono::steady_clock::now();
            static double s_glBusyMs = 0.0;
            static double s_glMaxMs = 0.0;
            static uint64_t s_glFrames = 0;
            static uint64_t s_glCmds = 0;
            static uint64_t s_glVerts = 0;
            const double frameMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - glT0).count();
            if (pmw2_perf_tap::tap().isActive())
            {
                pmw2_perf_tap::tap().recordGlFrame(
                    frameMs, cmdCount, vertCount,
                    g_glPerfBreak.drawCnt - drawCntBefore,
                    g_glPerfBreak.uploadMs - upBefore,
                    g_glPerfBreak.feedbackMs - fbBefore,
                    g_glPerfBreak.texDecodeMs - decBefore,
                    g_glPerfBreak.drawMs - drawBefore,
                    m_texCache.size());
            }
            s_glBusyMs += frameMs;
            if (frameMs > s_glMaxMs) s_glMaxMs = frameMs;
            ++s_glFrames;
            s_glCmds += cmdCount;
            s_glVerts += vertCount;
            const auto now = std::chrono::steady_clock::now();
            const double winMs = std::chrono::duration<double, std::milli>(now - s_glWinStart).count();
            if (winMs >= 5000.0)
            {
                std::fprintf(stderr, "[gl-perf] frames=%llu avg_ms=%.2f max_ms=%.2f cmds/f=%.0f verts/f=%.0f texCache=%zu | up=%.2f(%llu) fb=%.2f(%llu) dec=%.2f(%llu) tex=%.2f draw=%.2f(%llu)\n",
                             static_cast<unsigned long long>(s_glFrames),
                             s_glFrames ? (s_glBusyMs / s_glFrames) : 0.0,
                             s_glMaxMs,
                             s_glFrames ? (static_cast<double>(s_glCmds) / s_glFrames) : 0.0,
                             s_glFrames ? (static_cast<double>(s_glVerts) / s_glFrames) : 0.0,
                             m_texCache.size(),
                             s_glFrames ? (g_glPerfBreak.uploadMs / s_glFrames) : 0.0,
                             static_cast<unsigned long long>(g_glPerfBreak.uploadCnt),
                             s_glFrames ? (g_glPerfBreak.feedbackMs / s_glFrames) : 0.0,
                             static_cast<unsigned long long>(g_glPerfBreak.feedbackCnt),
                             s_glFrames ? (g_glPerfBreak.texDecodeMs / s_glFrames) : 0.0,
                             static_cast<unsigned long long>(g_glPerfBreak.texDecodeCnt),
                             s_glFrames ? (g_glPerfBreak.texTotalMs / s_glFrames) : 0.0,
                             s_glFrames ? (g_glPerfBreak.drawMs / s_glFrames) : 0.0,
                             static_cast<unsigned long long>(g_glPerfBreak.drawCnt));
                g_glPerfBreak = {};
                s_glWinStart = now;
                s_glBusyMs = 0.0;
                s_glMaxMs = 0.0;
                s_glFrames = 0;
                s_glCmds = 0;
                s_glVerts = 0;
            }
        }

        // Restore Raylib OpenGL state
        g_gl.glBindFramebuffer(kGL_FRAMEBUFFER, static_cast<GLuint>(prevFbo));
        g_gl.glUseProgram(static_cast<GLuint>(prevProg));
        g_gl.glBindVertexArray(static_cast<GLuint>(prevVao));
        g_gl.glBindBuffer(kGL_ARRAY_BUFFER, static_cast<GLuint>(prevVbo));
        g_gl.glActiveTexture(static_cast<GLenum>(prevActiveTex));
        glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
        glScissor(prevScissor[0], prevScissor[1], prevScissor[2], prevScissor[3]);
        if (prevScissorOn) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
        if (prevDepthOn) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        if (prevBlendOn) glEnable(GL_BLEND); else glDisable(GL_BLEND);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        g_gl.glBlendEquationSeparate(kGL_FUNC_ADD, kGL_FUNC_ADD);
        g_gl.glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
    }

    if (execLock.owns_lock())
        execLock.unlock();

    // Determine which FBO to present (same logic as GSCpuBackend::Present)
    const bool en1 = (request.pmode & 1ull) != 0ull;
    const uint64_t dispfb = en1 ? request.dispfb1 : request.dispfb2;
    const uint32_t displayFbp = static_cast<uint32_t>(dispfb & 0x1FFu);
    const uint32_t displayFbw = std::max<uint32_t>(static_cast<uint32_t>((dispfb >> 9) & 0x3Fu), 1u) * 64u;

    uint32_t sourceFbp = displayFbp;
    bool usedPreferred = false;
    if (request.hasPreferredSource && request.preferredDestFbp == displayFbp)
    {
        auto itPref = m_fbos.find(request.preferredSource.fbp);
        if (itPref != m_fbos.end() && itPref->second.hasContent)
        {
            sourceFbp = request.preferredSource.fbp;
            usedPreferred = true;
        }
    }

    auto it = m_fbos.find(sourceFbp);

    // If a direct HOST->LOCAL VRAM upload (e.g. MPEG2 .PSS movie playback like logo.pss / intro.pss)
    // wrote to displayFbp more recently than any 3D draw to it, present directly from VRAM!
    uint64_t dispPageGen = 0u;
    for (uint32_t p = 0u; p < 64u; ++p)
        dispPageGen = std::max(dispPageGen, m_pageGen[(displayFbp + p) & 511u]);
    const bool fboHasNewerDraw = (it != m_fbos.end() && it->second.hasContent && it->second.lastDrawGen >= dispPageGen);
    if (!usedPreferred && dispPageGen > 0u && !fboHasNewerDraw)
    {
        if (m_directVramTex != 0u && m_directVramGen == dispPageGen && m_directVramFbp == displayFbp &&
            m_directVramW > 0u && m_directVramH > 0u)
        {
            outGlTexId = m_directVramTex;
            outTexW = m_directVramW;
            outTexH = m_directVramH;
            outSrcW = m_directVramW;
            outSrcH = m_directVramH;
            outDisplayFbp = displayFbp;
            outSourceFbp = displayFbp;
            outUsedPreferred = false;
            return true;
        }
        const PresentationFrame frame = m_vramHelper.Present(request);
        const uint32_t vramW = frame.width;
        const uint32_t vramH = frame.height;
        if (vramW > 0u && vramH > 0u && frame.pixels.size() >= static_cast<size_t>(vramW) * vramH * 4u)
        {
            if (m_directVramTex == 0u)
                glGenTextures(1, &m_directVramTex);
            g_gl.glActiveTexture(kGL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, m_directVramTex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, kGL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, kGL_CLAMP_TO_EDGE);
            if (m_directVramW != vramW || m_directVramH != vramH)
            {
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(vramW), static_cast<GLsizei>(vramH),
                             0, GL_RGBA, GL_UNSIGNED_BYTE, frame.pixels.data());
                m_directVramW = vramW;
                m_directVramH = vramH;
            }
            else
            {
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(vramW), static_cast<GLsizei>(vramH),
                                GL_RGBA, GL_UNSIGNED_BYTE, frame.pixels.data());
            }
            ++m_presentedUpdates;
            m_directVramGen = dispPageGen;
            m_directVramFbp = displayFbp;
            outGlTexId = m_directVramTex;
            outTexW = vramW;
            outTexH = vramH;
            outSrcW = vramW;
            outSrcH = vramH;
            outDisplayFbp = displayFbp;
            outSourceFbp = displayFbp;
            outUsedPreferred = false;
            return true;
        }
    }

    if (it == m_fbos.end() || !it->second.hasContent)
    {
        // Fallback to any drawn FBO
        for (auto &[k, f] : m_fbos)
        {
            if (f.hasContent)
            {
                sourceFbp = k;
                it = m_fbos.find(k);
                break;
            }
        }
    }
    if (it == m_fbos.end() || !it->second.hasContent)
        return false;

    GlFbo &fbo = it->second;
    if (fbo.drawSerial != fbo.presentedSerial)
    {
        ++m_presentedUpdates;
        fbo.presentedSerial = fbo.drawSerial;
    }
    outGlTexId = fbo.colorTex;
    outTexW = fbo.pixelW;
    outTexH = fbo.pixelH;
    outSrcW = std::min(displayFbw, fbo.logicalW) * m_scale;
    const uint64_t dispReg = en1 ? request.display1 : request.display2;
    const uint32_t dh = static_cast<uint32_t>((dispReg >> 44) & 0x7FFu) + 1u;
    const uint32_t magv = static_cast<uint32_t>((dispReg >> 27) & 0x3u) + 1u;
    uint32_t logicalDispH = (dh > 0u) ? (dh / magv) : 448u;
    if (!usedPreferred && (request.smode2 & 1ull) != 0ull && logicalDispH >= 448u)
        logicalDispH /= 2u; // Interlaced field buffer (e.g. 512x256 on fbp=0)
    if (usedPreferred)
        logicalDispH = std::min(fbo.logicalH, 448u);
    outSrcH = std::clamp(logicalDispH, 128u, fbo.logicalH) * m_scale;
    outDisplayFbp = displayFbp;
    outSourceFbp = sourceFbp;
    outUsedPreferred = usedPreferred;
    return true;
}
#else
bool GSGlBackend::ensureGlInitialized() { return false; }
void GSGlBackend::destroyGlResources() {}
GSGlBackend::GlFbo &GSGlBackend::getOrCreateFbo(uint32_t fbp, uint32_t, uint32_t) { return m_fbos[fbp]; }
uint32_t GSGlBackend::getOrUploadTexture(const GSDrawState &) { return 0; }
void GSGlBackend::executeCommandList(std::vector<PendingCmd> &) {}
void GSGlBackend::flushVertexBatch() {}
bool GSGlBackend::ExecuteAndGetPresentTexture(const GSPresentationRequest &, uint32_t &, uint32_t &, uint32_t &, uint32_t &, uint32_t &, uint32_t &, uint32_t &, bool &) { return false; }
#endif
