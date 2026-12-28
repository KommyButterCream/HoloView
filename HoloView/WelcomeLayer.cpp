#include "WelcomeLayer.h"

#include <d2d1_1.h>
#include <dwrite.h>

namespace
{
	HRESULT CreateFormat(IDWriteFactory& factory, float size, DWRITE_FONT_WEIGHT weight, IDWriteTextFormat** format)
	{
		const HRESULT result = factory.CreateTextFormat(
			L"Segoe UI",
			nullptr,
			weight,
			DWRITE_FONT_STYLE_NORMAL,
			DWRITE_FONT_STRETCH_NORMAL,
			size,
			L"en-US",
			format);

		if (FAILED(result))
		{
			return result;
		}

		return (*format)->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	}
}

WelcomeLayer::WelcomeLayer(HWND owner)
	: m_owner(owner)
{
}

D3D11ImageView::RenderApi WelcomeLayer::GetRenderApi() const noexcept
{
	return D3D11ImageView::RenderApi::D2D;
}

HRESULT WelcomeLayer::Initialize(ID3D11Device&)
{
	return S_OK;
}

HRESULT WelcomeLayer::Render(const D3D11ImageView::FrameContext& frame)
{
	const auto width = static_cast<LONG>(frame.m_camera.GetImageWidth());
	const auto height = static_cast<LONG>(frame.m_camera.GetImageHeight());

	// 렌더 스레드에서 UI를 기다리지 않고 실제 원본 크기만 전달한다.
	if (width != m_size.cx || height != m_size.cy)
	{
		if (PostMessageW(m_owner, ImageSizeChanged, width, height))
		{
			m_size = { width, height };
		}
	}

	if (width > 0 || frame.m_viewWidth < 200 || frame.m_viewHeight < 110)
	{
		return S_OK;
	}

	auto& dc = frame.m_d2dContext;
	auto& factory = frame.m_writeFactory;

	if (!m_title && FAILED(CreateFormat(factory, 30, DWRITE_FONT_WEIGHT_SEMI_BOLD, &m_title)))
	{
		return E_FAIL;
	}

	if (!m_hint && FAILED(CreateFormat(factory, 15, DWRITE_FONT_WEIGHT_NORMAL, &m_hint)))
	{
		return E_FAIL;
	}

	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
	const HRESULT result = dc.CreateSolidColorBrush(D2D1::ColorF(0x49CABA), &brush);

	if (FAILED(result))
	{
		return result;
	}

	const float scale = frame.m_dpiScale;
	const float w = frame.m_viewWidth / scale;
	const float h = frame.m_viewHeight / scale;
	const float x = w / 2;
	const float y = h / 2;
	D2D1_MATRIX_3X2_F previous{};
	dc.GetTransform(&previous);
	dc.SetTransform(D2D1::Matrix3x2F::Scale(scale, scale));

	if (h >= 200)
	{
		const auto box = D2D1::RectF(x - 26, y - 72, x + 26, y - 32);
		dc.DrawRoundedRectangle(D2D1::RoundedRect(box, 8, 8), brush.Get(), 2.5f);
		dc.FillEllipse(D2D1::Ellipse({ x + 12, y - 61 }, 4, 4), brush.Get());
		dc.DrawLine({ x - 25, y - 40 }, { x - 9, y - 55 }, brush.Get(), 2.5f);
		dc.DrawLine({ x - 9, y - 55 }, { x + 15, y - 33 }, brush.Get(), 2.5f);
	}

	brush->SetColor(D2D1::ColorF(0xEDF5F6));
	dc.DrawText(L"HoloView", 8, m_title.Get(), { 0, y - 18, w, y + 26 }, brush.Get());
	brush->SetColor(D2D1::ColorF(0xADC0C6));
	constexpr wchar_t hint[] = L"Drop an image here or press Ctrl + O";
	dc.DrawText(hint, ARRAYSIZE(hint) - 1, m_hint.Get(), { 0, y + 32, w, h }, brush.Get());
	dc.SetTransform(previous);

	return S_OK;
}

void WelcomeLayer::Shutdown() noexcept
{
	m_title.Reset();
	m_hint.Reset();
}
