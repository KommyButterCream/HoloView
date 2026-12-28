#pragma once

#include <Layer.h> // for D3D11ImageView::Layer, D3D11ImageView::FrameContext

#include <Windows.h>
#include <wrl/client.h> // for Microsoft::WRL::ComPtr

class WelcomeLayer final : public D3D11ImageView::Layer
{
public:
	static constexpr UINT ImageSizeChanged = WM_APP + 1;

	explicit WelcomeLayer(HWND owner);
	D3D11ImageView::RenderApi GetRenderApi() const noexcept override;
	HRESULT Initialize(ID3D11Device& device) override;
	HRESULT Render(const D3D11ImageView::FrameContext& frame) override;
	void Shutdown() noexcept override;

private:
	HWND m_owner;
	SIZE m_size{};
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_title;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> m_hint;
};
