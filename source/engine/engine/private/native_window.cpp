#include "native_window.h"

#include "core/log.h"

#include <SDL3/SDL.h>

namespace buz
{
	//--------------------------------------------------------------
	native_window::native_window()
		: m_window(nullptr)
		, m_width(0)
		, m_height(0)
	{
	}

	//--------------------------------------------------------------
	native_window::~native_window()
	{
		if (m_window != nullptr)
		{
			SDL_DestroyWindow(m_window);
		}

		if (SDL_WasInit(0) != 0)
		{
			SDL_Quit();
		}
	}

	//--------------------------------------------------------------
	bool native_window::initialize(uint32_t width, uint32_t height, const std::string& title, window_graphics graphics)
	{
		m_width = width;
		m_height = height;

		if (!SDL_Init(SDL_INIT_VIDEO))
		{
			log::error("Failed to start SDL: {}", SDL_GetError());
			return false;
		}

		// Direct3D 12 and Vulkan windows have a fixed size (no resize border),
		// so their swap chains never have to be resized. A Vulkan swap chain
		// needs a window SDL prepared for it (DirectX needs nothing special).
		// An OpenGL window can be resized and maximized: OpenGL resizes the
		// window's buffers itself, and the device picks up the new size at
		// the start of every frame.
		SDL_WindowFlags flags = 0;
		if (graphics == window_graphics::vulkan)
		{
			flags = SDL_WINDOW_VULKAN;
		}
		else if (graphics == window_graphics::opengl)
		{
			// OpenGL draws into the window's own buffers, which are picked
			// when the window is created, so the OpenGL version and the
			// buffer formats are set first. The rhi creates the OpenGL
			// context itself.
#if defined(__EMSCRIPTEN__)
			// A browser has OpenGL ES 3.0 (WebGL 2)
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#else
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif
			SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
			SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
			SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
			SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
			SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
			SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
			flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE;
		}

		m_window = SDL_CreateWindow(title.c_str(), static_cast<int>(width), static_cast<int>(height), flags);
		if (m_window == nullptr)
		{
			log::error("Failed to create the window: {}", SDL_GetError());
			return false;
		}

		return true;
	}

	//--------------------------------------------------------------
	SDL_Window* native_window::get_sdl_window() const
	{
		return m_window;
	}

	//--------------------------------------------------------------
	uint32_t native_window::get_width() const
	{
		return get_pixel_size().first;
	}

	//--------------------------------------------------------------
	uint32_t native_window::get_height() const
	{
		return get_pixel_size().second;
	}

	//--------------------------------------------------------------
	std::pair<uint32_t, uint32_t> native_window::get_pixel_size() const
	{
		// A resizable window can change size between frames. A minimized
		// window may report nothing (0 x 0), which would make an aspect
		// ratio of 0 / 0, so the size it was created with stands in then.
		int width = 0;
		int height = 0;
		if (m_window == nullptr || !SDL_GetWindowSizeInPixels(m_window, &width, &height) || width <= 0 || height <= 0)
		{
			return { m_width, m_height };
		}
		return { static_cast<uint32_t>(width), static_cast<uint32_t>(height) };
	}

	//--------------------------------------------------------------
	void native_window::lock_cursor()
	{
		if (!SDL_SetWindowRelativeMouseMode(m_window, true))
		{
			log::error("Could not lock the cursor: {}", SDL_GetError());
		}
	}

	//--------------------------------------------------------------
	void native_window::unlock_cursor()
	{
		if (!SDL_SetWindowRelativeMouseMode(m_window, false))
		{
			log::error("Could not unlock the cursor: {}", SDL_GetError());
		}
	}

	//--------------------------------------------------------------
	bool native_window::is_cursor_locked() const
	{
		return SDL_GetWindowRelativeMouseMode(m_window);
	}
}
