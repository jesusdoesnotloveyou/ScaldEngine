#pragma once

#include "Graphics/DXHelper.h"
#include "Graphics/Shaders.h"

namespace Scald
{
    using Microsoft::WRL::ComPtr;

    // Probably a base class for all filters. For now it is antialiasing filter.
    class Filter
    {
    public:
        enum class FilterType : uint8_t
        {
            NO_FILTER = 0u,
            FXAA,
            SSAA,
            TAA,
            DLSS
        };

    public:
        explicit Filter(ID3D11Device1* device, ID3D11DeviceContext1* deviceContext);
        ~Filter();

        bool InitializeSystem();

        void Bind();
    
    private:
        ID3D11Device1* m_pDevice;
        ID3D11DeviceContext1* m_pDeviceContext;
        ComPtr<ID3D11SamplerState> m_fxaaSampler;

        VertexShader m_filterVS;
        PixelShader m_filterPS;
    };
}