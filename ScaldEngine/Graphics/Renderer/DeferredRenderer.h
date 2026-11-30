#pragma once

#include "Renderer.h"
#include <memory>

namespace Scald
{
    using Microsoft::WRL::ComPtr;

    class Mesh;

    enum class GBufferTextures : uint8_t
    {
        DiffuseAlbedo = 0u,
        Normal,
        WorldPosition, // TODO: Must be removed. Restore world position from depth instead.
        GBufferSize
    };

    struct GBuffer
    {
        ComPtr<ID3D11RenderTargetView> rtv[static_cast<int>(GBufferTextures::GBufferSize)];
        ComPtr<ID3D11ShaderResourceView> srv[static_cast<int>(GBufferTextures::GBufferSize)];
    };

    class DeferredRenderer final : public Renderer
    {
        using Super = Renderer;

        struct AccumulationScreen
        {
            ComPtr<ID3D11RenderTargetView> RTV;
            ComPtr<ID3D11ShaderResourceView> SRV;
        };

    public:
        DeferredRenderer(IDXGISwapChain1* swapChain, ID3D11Device1* device, ID3D11DeviceContext1* deviceContext, UINT width, UINT height);
        virtual ~DeferredRenderer() noexcept override;

        // Begin of Renderer interface
        virtual void SetupShaders() override;
        virtual void CreateRasterizerState() override;
        // End of Renderer interface

    public:
        void BindGeometryPass();
        void BindLightingPass();
        void BindTransparentPass();
        void BindParticlesPass();
        void BindFilterPass();

        // deferred additional task
        void DrawGBuffer();
        FORCEINLINE void ChangeGBufferLayer(int layer) { m_GBufferLayer = layer; }

        void BindWithinFrustum();
        void BindIntersectsFarPlane();
        void BindOutsideFrustum();

    private:
        // Deferred Renderer specific
        VertexShader m_opaqueVertexShader;
        PixelShader m_opaquePixelShader;
        VertexShader m_lightingVertexShader;
        PixelShader m_lightingPixelShader;

        PixelShader m_PBRUberPixelShader;

        // deferred additional task
        VertexShader mGBufferVS;
        PixelShader mGBufferPS;

        AccumulationScreen m_accumulationBuffer;

        GBuffer mGBuffer;
        int m_GBufferLayer = 0;
    };
}