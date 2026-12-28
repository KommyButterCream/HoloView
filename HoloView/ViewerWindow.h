#pragma once

#include <ImageView.h> // for D3D11ImageView::ImageView, D3D11ImageView::ImageFileOperation

#include <Windows.h>
#include <shellapi.h> // for HDROP

#include <filesystem> // for std::filesystem::path, std::filesystem::file_time_type
#include <vector> // for std::vector

class ViewerWindow final
{
public:
	ViewerWindow() = default;
	~ViewerWindow();

	ViewerWindow(const ViewerWindow&) = delete;
	ViewerWindow& operator=(const ViewerWindow&) = delete;

	bool Create(HINSTANCE instance);
	void Show(int showCommand) const;
	void OpenImage(const std::filesystem::path& path);
	bool HandleShortcut(const MSG& message);

private:
	void ApplyMica() const;
	void ToggleFullscreen();
	void ChooseImage();
	void PasteImage();
	void OnDropFiles(HDROP drop);
	void Navigate(UINT key);
	void RefreshFiles();
	void UpdateTitle();

	static void OnImageFileCompleted(
		void* userData,
		D3D11ImageView::ImageFileOperation operation,
		HRESULT result) noexcept;

	static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
	LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

private:
	HWND m_hwnd = nullptr;
	D3D11ImageView::ImageView m_imageView;
	WINDOWPLACEMENT m_placement{};
	bool m_fullscreen = false;

	// 디코딩에 실패하면 기존 이미지와 탐색 위치를 유지한다.
	std::filesystem::path m_pending;
	std::filesystem::path m_current;
	std::filesystem::path m_failed;
	UINT m_failedKey = 0;
	std::filesystem::path m_folder;
	std::filesystem::file_time_type m_modified{};
	std::vector<std::filesystem::path> m_files;
	SIZE m_imageSize{};
	bool m_clipboard = false;
};
