#pragma once

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <d3d11.h>

namespace window::detail
{

	inline HWND hwnd = nullptr;
	inline ID3D11Device* device = nullptr;
	inline ID3D11DeviceContext* context = nullptr;
	inline IDXGISwapChain* swap = nullptr;
	inline ID3D11RenderTargetView* target = nullptr;
	inline bool quit = false;
	inline bool menu_open = false;

	bool create_device();
	void destroy_device();
	bool create_window();
	void destroy_window();
	void click_through(bool on);

}
