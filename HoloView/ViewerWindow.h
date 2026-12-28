#pragma once

#include <ImageView.h> // for D3D11ImageView::ImageView

#include <Windows.h> // for HWND, HINSTANCE, LRESULT, WPARAM, LPARAM
#include <shellapi.h> // for HDROP

class ViewerWindow final
{
public:
	ViewerWindow() = default;
	~ViewerWindow();

	ViewerWindow(const ViewerWindow&) = delete;
	ViewerWindow& operator=(const ViewerWindow&) = delete;

	bool Create(HINSTANCE instance);

	void Show(int showCommand) const;

private:
	void ApplyMica() const;

	void OnDropFiles(HDROP drop);

	static void OnImageFileCompleted(
		void* userData,
		D3D11ImageView::ImageFileOperation operation,
		HRESULT result) noexcept;

	static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

	LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

private:
	HWND m_hwnd = nullptr;
	D3D11ImageView::ImageView m_imageView;
};
