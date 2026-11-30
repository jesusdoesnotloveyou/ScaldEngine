#pragma once

#include "Graphics/DXHelper.h"
#include "Graphics/Shaders.h"

namespace Scald
{
    using Microsoft::WRL::ComPtr;

    class Renderer
    {
    public:
        Renderer(IDXGISwapChain1* spawChain, ID3D11Device1* device, ID3D11DeviceContext1* deviceContext, int width, int height);
        virtual ~Renderer() noexcept = default;

        virtual void SetupShaders();

        virtual void CreateDepthStencilState();
        virtual void CreateRasterizerState();
        virtual void CreateSamplerState();
        virtual void CreateBlendState();

        void ClearBuffer(float r);
        void BindDepthOnlyPass();
        void DrawScreenQuad();

        void CopyBackBuffer(ComPtr<ID3D11Resource>& dstRes)
        {
            ComPtr<ID3D11Resource> srcRes;
            m_srvBackBuffer->GetResource(&srcRes);
            m_deviceContext->CopyResource(dstRes.Get(), srcRes.Get());
        }

    protected:
        // Graphics context. Graphics object manages these resources.
        ID3D11Device1* m_device = nullptr;
        ID3D11DeviceContext1* m_deviceContext = nullptr;

        int mScreenHeight;
        int mScreenWidth;

        // Render Target
        ComPtr<ID3D11RenderTargetView> m_rtv;
        // Srv for RT
        ComPtr<ID3D11ShaderResourceView> m_srvBackBuffer;
        // Depth Stencil
        ComPtr<ID3D11DepthStencilView> m_dsv;

        // TODO: should probably be moved to DeferredRenderer
        ComPtr<ID3D11DepthStencilState> mDSSLessEqual;
        ComPtr<ID3D11DepthStencilState> mDSSGreater;
        // Rast
        ComPtr<ID3D11RasterizerState> mRasterizerStateCullBack;
        ComPtr<ID3D11RasterizerState> mRasterizerStateCullFront;
        ComPtr<ID3D11RasterizerState> mRasterizerStateCullNone;
        // Sampler
        ComPtr<ID3D11SamplerState> mSamplerState;
        ComPtr<ID3D11SamplerState> mShadowSamplerState;
        // Blend
        ComPtr<ID3D11BlendState> mAdditiveBlendState;

        D3D11_VIEWPORT m_viewport = {};

    protected:
        VertexShader mShadowVertexShader;
        GeometryShader mCSMGeometryShader;
    };
}