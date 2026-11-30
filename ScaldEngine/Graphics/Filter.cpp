#include "stdafx.h"
#include "Filter.h"
#include "ScaldException.h"

using namespace Scald;
using namespace DirectX;
using namespace Microsoft;

namespace
{
    constexpr const wchar_t* kFXAAVertexShaderPath = L"./Data/Shaders/FXAAVS.hlsl";
    constexpr const wchar_t* kFXAAPixelShaderPath = L"./Data/Shaders/FXAAPS.hlsl";
}

Filter::Filter(ID3D11Device1* device, ID3D11DeviceContext1* deviceContext)
    : m_pDevice(device)
    , m_pDeviceContext(deviceContext)
{   
}

Filter::~Filter() {
    
}

bool Filter::InitializeSystem()
{
    m_filterVS.Init(m_pDevice, kFXAAVertexShaderPath, nullptr, 0u);
    m_filterPS.Init(m_pDevice, kFXAAPixelShaderPath);

    D3D11_SAMPLER_DESC sampler_desc = {};
    ZeroMemory(&sampler_desc, sizeof(sampler_desc));
    sampler_desc.Filter = D3D11_FILTER_ANISOTROPIC;
    sampler_desc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler_desc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler_desc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler_desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampler_desc.MinLOD = 0.0f;
    sampler_desc.MaxLOD = D3D11_FLOAT32_MAX;
    ThrowIfFailed(m_pDevice->CreateSamplerState(&sampler_desc, &m_fxaaSampler));

    return true;
}

void Filter::Bind()
{
    m_pDeviceContext->VSSetShader(m_filterVS.Get(), nullptr, 0u);
    m_pDeviceContext->PSSetShader(m_filterPS.Get(), nullptr, 0u);
    m_pDeviceContext->PSSetSamplers(0u, 1u, m_fxaaSampler.GetAddressOf());
}