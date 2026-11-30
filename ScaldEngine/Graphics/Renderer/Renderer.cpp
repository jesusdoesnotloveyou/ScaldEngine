#include "stdafx.h"

#include "Renderer.h"
#include "Graphics/ScaldCoreTypes.h"
#include "ScaldException.h"

using namespace Scald;
using namespace Microsoft::WRL;
using namespace DirectX;

namespace
{
    const wchar_t* kShadowsVertexShaderPath = L"./Data/Shaders/ShadowVS.hlsl";
    const wchar_t* kCSMPixelShaderPath = L"./Data/Shaders/CascadeShadowMapsGS.hlsl";
}  // namespace

Renderer::Renderer(IDXGISwapChain1* spawChain, ID3D11Device1* device, ID3D11DeviceContext1* deviceContext, int width, int height)
    : m_device(device)
    , m_deviceContext(deviceContext)
    , mScreenWidth(width)
    , mScreenHeight(height)
{
    // Get the BackBuffer and create RTV
    ComPtr<ID3D11Texture2D> pBackTex;
    // gain access to texture subresource in swap chain (back buffer)
    // check MSDN for more info about GetAddressOf, Get, (&) ReleaseAndGetAddressOf
    ThrowIfFailed(spawChain->GetBuffer(0, __uuidof(ID3D11Texture2D), &pBackTex));
    
    ThrowIfFailed(m_device->CreateRenderTargetView(pBackTex.Get(), nullptr, &m_rtv));
    ThrowIfFailed(m_device->CreateShaderResourceView(pBackTex.Get(), nullptr, &m_srvBackBuffer));

    // Describe our Depth/Stencil Buffer
    ComPtr<ID3D11Texture2D> depthStencilBuffer;
    D3D11_TEXTURE2D_DESC depthStencilTextureDesc = {};
    ZeroMemory(&depthStencilTextureDesc, sizeof(D3D11_TEXTURE2D_DESC));
    depthStencilTextureDesc.Width = width;
    depthStencilTextureDesc.Height = height;
    depthStencilTextureDesc.MipLevels = 1u;
    depthStencilTextureDesc.ArraySize = 1u;
    depthStencilTextureDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthStencilTextureDesc.SampleDesc.Count = 1u;
    depthStencilTextureDesc.SampleDesc.Quality = 0u;
    depthStencilTextureDesc.Usage = D3D11_USAGE_DEFAULT;
    depthStencilTextureDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    depthStencilTextureDesc.CPUAccessFlags = 0u;
    depthStencilTextureDesc.MiscFlags = 0u;
    ThrowIfFailed(device->CreateTexture2D(&depthStencilTextureDesc, nullptr, &depthStencilBuffer));

    D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc = {};
    ZeroMemory(&depthStencilViewDesc, sizeof(D3D11_DEPTH_STENCIL_VIEW_DESC));
    depthStencilViewDesc.Format = depthStencilTextureDesc.Format;
    depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    depthStencilViewDesc.Flags = 0u;
    ThrowIfFailed(device->CreateDepthStencilView(depthStencilBuffer.Get(), &depthStencilViewDesc, &m_dsv));
}

void Renderer::SetupShaders()
{
    D3D11_INPUT_ELEMENT_DESC inputLayoutShadowDesc[] = {D3D11_INPUT_ELEMENT_DESC{"POSITION", 0u, DXGI_FORMAT_R32G32B32A32_FLOAT, 0u, 0u, D3D11_INPUT_PER_VERTEX_DATA, 0u}};

    mShadowVertexShader.Init(m_device, kShadowsVertexShaderPath, inputLayoutShadowDesc, (UINT)std::size(inputLayoutShadowDesc));
    mCSMGeometryShader.Init(m_device, kCSMPixelShaderPath);
}

void Renderer::CreateDepthStencilState()
{
    D3D11_DEPTH_STENCIL_DESC DSDesc;
    DSDesc.DepthEnable = FALSE;
    DSDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    DSDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    DSDesc.StencilEnable = FALSE;
    DSDesc.StencilReadMask = 0xFF;
    DSDesc.StencilWriteMask = 0xFF;
    ThrowIfFailed(m_device->CreateDepthStencilState(&DSDesc, mDSSLessEqual.GetAddressOf()));

    DSDesc.DepthFunc = D3D11_COMPARISON_GREATER;
    ThrowIfFailed(m_device->CreateDepthStencilState(&DSDesc, mDSSGreater.GetAddressOf()));
}

void Renderer::CreateRasterizerState()
{
    // Step 10: Setup Rasterizer Stage and Viewport
    m_viewport.TopLeftX = 0.0f;
    m_viewport.TopLeftY = 0.0f;
    m_viewport.Width = static_cast<float>(mScreenWidth);
    m_viewport.Height = static_cast<float>(mScreenHeight);
    m_viewport.MinDepth = 0.0f;
    m_viewport.MaxDepth = 1.0f;

    CD3D11_RASTERIZER_DESC rastDesc = {};
    rastDesc.FillMode = D3D11_FILL_SOLID;
    rastDesc.CullMode = D3D11_CULL_BACK;
    rastDesc.DepthBias = 10000;
    rastDesc.SlopeScaledDepthBias = 1.0f;
    rastDesc.DepthClipEnable = (BOOL)0.0f;

    ThrowIfFailed(m_device->CreateRasterizerState(&rastDesc, mRasterizerStateCullBack.GetAddressOf()));

    rastDesc = {};
    rastDesc.FillMode = D3D11_FILL_SOLID;
    rastDesc.CullMode = D3D11_CULL_FRONT;
    ThrowIfFailed(m_device->CreateRasterizerState(&rastDesc, mRasterizerStateCullFront.GetAddressOf()));

    rastDesc = {};
    rastDesc.FillMode = D3D11_FILL_SOLID;
    rastDesc.CullMode = D3D11_CULL_NONE;
    ThrowIfFailed(m_device->CreateRasterizerState(&rastDesc, mRasterizerStateCullNone.GetAddressOf()));
}

void Renderer::CreateSamplerState()
{
    D3D11_SAMPLER_DESC sampDesc = {};
    ZeroMemory(&sampDesc, sizeof(sampDesc));
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampDesc.MinLOD = 0;
    sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
    ThrowIfFailed(m_device->CreateSamplerState(&sampDesc, mSamplerState.GetAddressOf()));

    D3D11_SAMPLER_DESC shadowSampDesc = {};
    ZeroMemory(&shadowSampDesc, sizeof(shadowSampDesc));
    shadowSampDesc.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    shadowSampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    shadowSampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    shadowSampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    shadowSampDesc.MipLODBias = 0.0f;
    shadowSampDesc.MaxAnisotropy = 1u;
    shadowSampDesc.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
    shadowSampDesc.BorderColor[0] = 1.0f;
    shadowSampDesc.BorderColor[1] = 1.0f;
    shadowSampDesc.BorderColor[2] = 1.0f;
    shadowSampDesc.BorderColor[3] = 1.0f;
    shadowSampDesc.MinLOD = 0.0f;
    shadowSampDesc.MaxLOD = D3D11_FLOAT32_MAX;
    ThrowIfFailed(m_device->CreateSamplerState(&shadowSampDesc, mShadowSamplerState.GetAddressOf()));
}

void Renderer::CreateBlendState()
{
    D3D11_BLEND_DESC blendDesc = {};
    ZeroMemory(&blendDesc, sizeof(D3D11_BLEND_DESC));

    D3D11_RENDER_TARGET_BLEND_DESC RTBlendDesc = {};
    ZeroMemory(&RTBlendDesc, sizeof(D3D11_RENDER_TARGET_BLEND_DESC));
    RTBlendDesc.BlendEnable = TRUE;
    RTBlendDesc.SrcBlend = D3D11_BLEND::D3D11_BLEND_ONE;
    RTBlendDesc.DestBlend = D3D11_BLEND::D3D11_BLEND_ONE;
    RTBlendDesc.BlendOp = D3D11_BLEND_OP::D3D11_BLEND_OP_ADD;
    RTBlendDesc.SrcBlendAlpha = D3D11_BLEND::D3D11_BLEND_ONE;
    RTBlendDesc.DestBlendAlpha = D3D11_BLEND::D3D11_BLEND_ONE;
    RTBlendDesc.BlendOpAlpha = D3D11_BLEND_OP::D3D11_BLEND_OP_ADD;
    RTBlendDesc.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE::D3D11_COLOR_WRITE_ENABLE_ALL;
    blendDesc.RenderTarget[0] = RTBlendDesc;
    ThrowIfFailed(m_device->CreateBlendState(&blendDesc, mAdditiveBlendState.GetAddressOf()));
}

void Renderer::ClearBuffer(float r)
{
    // float color[] = { r, 0.0f, 0.0f, 1.0f };
    m_deviceContext->ClearRenderTargetView(m_rtv.Get(), Colors::Black);
    m_deviceContext->ClearDepthStencilView(m_dsv.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL /*Clearing Both Depth and Stencil*/, 1.0f, 0u);
}

void Renderer::BindDepthOnlyPass()
{
    m_deviceContext->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_deviceContext->IASetInputLayout(mShadowVertexShader.GetInputLayout());

    m_deviceContext->VSSetShader(mShadowVertexShader.Get(), nullptr, 0u);
    m_deviceContext->GSSetShader(mCSMGeometryShader.Get(), nullptr, 0u);
    m_deviceContext->PSSetShader(nullptr, nullptr, 0u);
}

void Renderer::DrawScreenQuad()
{
    m_deviceContext->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);  // Quad -> two triangles
    m_deviceContext->Draw(4u, 0u);
}