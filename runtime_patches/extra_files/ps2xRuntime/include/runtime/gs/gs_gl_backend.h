#pragma once

#include "runtime/gs/gs_backend.h"
#include "runtime/gs/gs_cpu_backend.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

struct GSRegisters;

class GSGlBackend final : public GSRasterBackend
{
public:
#if defined(_WIN32)
    static void ShowStartupError();
#endif
    bool ensureGlInitialized();
    explicit GSGlBackend(uint32_t internalScale = 2u);
    ~GSGlBackend() override;

    // Render thread only. Counts newly presented writes, not pixel differences.
    uint64_t PresentedUpdates() const { return m_presentedUpdates; }

    void SetDisplayRegisters(const GSRegisters *regs)
    {
        m_displayRegs = regs;
        m_vramHelper.SetDisplayRegisters(regs);
    }

    void Initialize(uint8_t *vram, uint32_t vramSize) override;
    void Reset() override;

    void Submit(const GSPrimitiveBatch &batch) override;
    void SubmitTriangles(const GSDrawState &state, const GSVertex *verts, uint32_t vertCount) override;
    void LoadClut(const GSTex0Reg &tex0, const GSTexClutReg &texclut) override;

    void BeginTransfer(const GSTransferCommand &command) override;
    void UploadImage(const uint8_t *data, uint32_t sizeBytes) override;

    void Flush() override;
    void TextureFlush() override;
    void Sync(GSSyncReason reason) override;
    PresentationFrame Present(const GSPresentationRequest &request) override;

    bool ClearFramebuffer(const GSContext &context, uint32_t rgba) override;
    uint32_t ConsumeLocalToHostBytes(uint8_t *dst, uint32_t maxBytes) override;

    uint32_t ReadVram(uint32_t psm, uint32_t base, uint32_t bw, uint32_t x, uint32_t y) const override;
    void WriteVram(uint32_t psm, uint32_t base, uint32_t bw, uint32_t x, uint32_t y, uint32_t value) override;
    void SnapshotVram(std::vector<uint8_t> &out) const override;
    GSTransferSnapshot GetTransferSnapshot() const override;

    // Called on the host OpenGL thread (Raylib main thread) to drain queued commands and
    // return the FBO color texture ID to draw directly to the 2K window (zero CPU readback).
    bool ExecuteAndGetPresentTexture(const GSPresentationRequest &request,
                                     uint32_t &outGlTexId,
                                     uint32_t &outTexW,
                                     uint32_t &outTexH,
                                     uint32_t &outSrcW,
                                     uint32_t &outSrcH,
                                     uint32_t &outDisplayFbp,
                                     uint32_t &outSourceFbp,
                                     bool &outUsedPreferred);

private:
    struct PendingCmd
    {
        enum class Kind : uint8_t
        {
            Draw,
            LoadClut,
            BeginTransfer,
            UploadImage,
            ClearFramebuffer,
            TextureFlush,
            Reset
        };
        Kind kind = Kind::Draw;
        GSDrawState drawState{};
        uint32_t drawPrimMode = 0;
        uint32_t drawFirstVert = 0;
        uint32_t drawVertCount = 0;
        GSTex0Reg tex0{};
        GSTexClutReg texclut{};
        GSTransferCommand transfer{};
        GSContext clearCtx{};
        uint32_t clearRgba = 0;
        std::vector<uint8_t> uploadBytes;
    };

    struct GlFbo
    {
        uint32_t fbo = 0;
        uint32_t colorTex = 0;
        uint32_t depthTex = 0;
        uint32_t attachedDepth = 0; // own depthTex, or the one shared through ZBUF.ZBP
        uint32_t logicalW = 0;
        uint32_t logicalH = 0;
        uint32_t pixelW = 0;
        uint32_t pixelH = 0;
        uint64_t drawSerial = 0, presentedSerial = 0;
        uint64_t lastDrawGen = 0;
        uint64_t lastUploadGen = 0;
        bool hasContent = false;
    };

    struct TexCacheKey
    {
        uint32_t tbp0 = 0;
        uint16_t tbw = 0;
        uint8_t psm = 0;
        uint16_t w = 0;
        uint16_t h = 0;
        uint32_t cbp = 0;
        uint8_t cpsm = 0;
        uint8_t csa = 0;
        uint8_t ta0 = 0;
        uint8_t ta1 = 0;
        uint8_t aem = 0;
        uint64_t clutHash = 0;
        bool operator==(const TexCacheKey &o) const = default;
    };

    struct TexCacheKeyHash
    {
        size_t operator()(const TexCacheKey &k) const noexcept
        {
            uint64_t h = k.tbp0;
            h = (h * 1315423911ull) ^ (static_cast<uint64_t>(k.tbw) << 16) ^ k.psm;
            h = (h * 1315423911ull) ^ (static_cast<uint64_t>(k.w) << 16) ^ k.h;
            h = (h * 1315423911ull) ^ k.cbp ^ (static_cast<uint64_t>(k.cpsm) << 24) ^ (static_cast<uint64_t>(k.csa) << 16);
            h = (h * 1315423911ull) ^ (static_cast<uint64_t>(k.ta0) << 16) ^ (static_cast<uint64_t>(k.ta1) << 8) ^ k.aem;
            h = (h * 1315423911ull) ^ k.clutHash;
            return static_cast<size_t>(h);
        }
    };

    struct GlTexEntry
    {
        uint32_t glTex = 0;
        bool linearFilter = false;
        bool hdReplacement = false;
        bool mipmapped = false;
        uint64_t vramGen = 0;
        uint64_t lastUsedFrame = 0;
        uint32_t uploadedW = 0;
        uint32_t uploadedH = 0;
        uint64_t settingsGen = 0;
    };

    struct GlVertex
    {
        float x, y, z;
        float r, g, b, a;
        float s, t, q;
        float fog;
    };

    void destroyGlResources();
    GlFbo &getOrCreateFbo(uint32_t fbp, uint32_t logicalW, uint32_t logicalH);
    uint32_t getOrUploadTexture(const GSDrawState &state);
    void executeCommandList(std::vector<PendingCmd> &cmds);
    void flushVertexBatch(const GlVertex *verts, uint32_t vertCount);
    void commitStagedAlreadyLocked();
    void publishFrameAlreadyLocked();
    void waitForQueueRoom();
    void readBackLocalToHost(const GSTransferCommand &command);
    bool isRedundantUpload(const std::vector<uint8_t> &bytes);
    void attachDepthForZbp(GlFbo &fbo, uint32_t fbp, uint32_t zbp, bool writesDepth);
    void uploadVramRectToFbo(uint32_t fbp, uint32_t fbw, uint32_t psm, uint32_t w, uint32_t h);

    uint32_t m_scale = 2u;
    uint8_t *m_vram = nullptr;
    uint32_t m_vramSize = 0;
    const GSRegisters *m_displayRegs = nullptr;

    // Embedded CPU helper strictly for accurate PS2 VRAM transfers, swizzling, and CLUT storage.
    GSCpuBackend m_vramHelper;

    // Lock order: m_execMutex, then m_queueMutex. The render thread holds m_execMutex from
    // the moment it takes a command list until local memory reflects it.
    std::mutex m_execMutex;
    mutable std::mutex m_queueMutex;
    std::vector<uint8_t> m_hostReadback;
    size_t m_hostReadbackPos = 0;
    std::vector<PendingCmd> m_stageCmds;
    std::vector<GlVertex> m_stageVerts;
    std::vector<PendingCmd> m_frameCmds;
    std::vector<GlVertex> m_frameVerts;
    std::vector<PendingCmd> m_pendingCmds;
    std::vector<GlVertex> m_pendingVerts;
    size_t m_frameUploadBytes = 0;         // image data held by m_frameCmds
    size_t m_pendingUploadBytes = 0;       // image data held by m_pendingCmds
    std::atomic<size_t> m_pendingBytes{0}; // approximate size of the published queue
    std::vector<GlVertex> m_execVerts;
    bool m_has3dFrameInProgress = false;

    // OpenGL resources (accessed strictly on the host GL thread)
    bool m_glInitialized = false;
    bool m_glFailed = false;
    float m_maxAnisotropy = 1.0f;
    uint32_t m_program = 0;
    uint32_t m_vao = 0;
    uint32_t m_vbo = 0;
    size_t m_vboCapacity = 0;
    uint32_t m_whiteTex = 0;
    uint32_t m_transparentTex = 0;
    uint32_t m_feedbackTex = 0;
    uint32_t m_feedbackW = 0;
    uint32_t m_feedbackH = 0;
    uint32_t m_lastBoundFbo = 0;
    uint32_t m_lastBoundFboW = 0;
    uint32_t m_lastBoundFboH = 0;
    uint32_t m_directVramTex = 0;
    uint32_t m_directVramW = 0;
    uint32_t m_directVramH = 0;
    uint64_t m_directVramGen = 0;
    uint32_t m_directVramFbp = 0xFFFFFFFFu;
    std::vector<uint8_t> m_directVramBuf;

    // Uniform locations
    int32_t m_uFbSize = -1;
    int32_t m_uTex = -1;
    int32_t m_uTme = -1;
    int32_t m_uTfx = -1;
    int32_t m_uTcc = -1;
    int32_t m_uFst = -1;
    int32_t m_uTexSize = -1;
    int32_t m_uClampMode = -1;
    int32_t m_uClampBounds = -1;
    int32_t m_uAlphaTest = -1;
    int32_t m_uFogEnable = -1;
    int32_t m_uFogColor = -1;
    int32_t m_uAlphaScale = -1;
    int32_t m_uTexa = -1;
    int32_t m_uTexUvScale = -1;
    int32_t m_uMaskPass = -1;
    int32_t m_uMask = -1;
    int32_t m_uSampling = -1;

    uint64_t m_vramGen = 1u;
    uint64_t m_pageGen[512]{};
    uint64_t m_blockGen[16384]{};
    uint16_t m_clut[512]{};
    uint32_t m_clutCbp[2]{};
    bool m_clutLoaded = false;
    GSTransferCommand m_activeTransfer{};
    uint32_t m_activeTransferBytes = 0; // IMAGE bytes already applied to m_activeTransfer
    GSTransferCommand m_restoreTransfer{};
    std::vector<uint8_t> m_restoreBytes;
    uint64_t m_restoreGen = 0;
    uint64_t m_presentedUpdates = 0;
    uint64_t m_frameCounter = 0u;
    std::unordered_map<uint32_t, GlFbo> m_fbos;
    std::unordered_map<uint32_t, uint32_t> m_depthOwner; // zbp -> fbp whose depthTex holds that Z buffer
    std::unordered_map<uint32_t, uint64_t> m_zbpDrawGen; // zbp -> m_vramGen of last GPU depth write
    std::unordered_map<TexCacheKey, GlTexEntry, TexCacheKeyHash> m_texCache;
    std::vector<uint8_t> m_texDecodeBuf;

    // Active GL batch state
    std::vector<PendingCmd> m_execCmds;
    uint32_t m_batchPrimMode = 0; // GL_TRIANGLES, GL_LINES, GL_POINTS
    bool m_hasBatchState = false;
    GSDrawState m_batchState{};
    uint32_t m_batchBoundTex = 0;
    std::array<int, 3> m_batchTexa{};           // FBO-backed CT24/CT16 texture: format | AEM << 2, TA0, TA1
    std::array<float, 2> m_batchUvScale{1.0f, 1.0f}; // texture size / FBO size
    int m_batchSampling = 0;                         // shader uSampling for the bound texture
    uint32_t m_batchFbp = 0xFFFFFFFFu;
    uint32_t m_batchFbw = 0;

    // Per-command-list OpenGL state cache (strictly host GL thread, invalidated at executeCommandList/ClearFramebuffer)
    struct GlStateCache
    {
        bool valid = false;
        int sx0 = 0, sy0 = 0, sw = 0, sh = 0;
        bool depthEnabled = false;
        uint32_t depthFunc = 0;
        bool depthMask = true;
        uint32_t fbmsk = 0;
        bool blendEnabled = false;
        uint64_t alphaReg = 0;
        float fbW = 0.0f, fbH = 0.0f;
        int tme = -1, tfx = -1, tcc = -1, fst = -1;
        uint16_t texW = 0, texH = 0;
        uint64_t clamp = 0;
        uint64_t testAlphaBits = 0;
        int fogEnable = -1;
        uint8_t fogR = 0, fogG = 0, fogB = 0;
        float alphaScale = -1.0f;
        uint32_t boundTex = 0xFFFFFFFFu;
        std::array<int, 3> texa{};
        std::array<float, 2> uvScale{};
        int maskPass = -1;
        int sampling = -1;
    } m_glCache;
};
