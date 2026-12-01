/// @file
/// @brief The settings the engine starts with.

#pragma once

#include "core/math.h"
#include "engine/input.h"
#include "render_core/texture_filter.h"

#include <yes_no.h>

#include <cstdint>
#include <string>

namespace buz
{
	//--------------------------------------------------------------
	/// @brief Whether the stats overlay is visible.
	using stats_overlay = utl::yes_no_t<struct stats_overlay_tag>;

	//--------------------------------------------------------------
	/// @brief Which graphics card the engine should pick when a machine has
	/// more than one. OpenGL cannot choose: it uses the card the driver picks.
	enum class adapter_preference
	{
		highest_score, // the most capable graphics card (default)
		lowest_score,  // the least capable graphics card, useful to test low-end behavior
		software,      // a software rasterizer (WARP, lavapipe): slow, but needs no graphics card; for automated tests
	};

	//--------------------------------------------------------------
	/// @brief Whether presenting a frame waits for the monitor's refresh
	/// (no tearing, frame rate capped at the refresh rate) or not.
	using vsync = utl::yes_no_t<struct vsync_tag>;

	//--------------------------------------------------------------
	/// @brief The keys that switch the engine's debug views while the game
	/// runs. They work in every game, so your game does not check them
	/// itself; pick other keys here when you need these ones for the game.
	/// @code{.cpp}
	/// buz::engine engine(argc, argv, { .debug_controls = { .wireframe = buz::key::f5 } });
	/// @endcode
	struct debug_keys
	{
		/// @brief Shows and hides the stats overlay (frame rate, draw calls).
		key stats = key::f3;

		/// @brief 3D only: draws every triangle's edges instead of the solid
		/// triangle, and back.
		key wireframe = key::f1;

		/// @brief 3D only: draws every surface at its plain color, without
		/// lighting, and back.
		key lighting = key::f2;

		/// @brief 3D only: hides the debug lines (see debug_draw.h), and
		/// shows them again. They start shown.
		key debug_lines = key::f4;
	};

	//--------------------------------------------------------------
	/// @brief Settings the engine starts with.
	///
	/// Set the ones you want to change and keep the rest; designated
	/// initializers read well for that:
	/// @code{.cpp}
	/// buz::engine engine(argc, argv, { .window_title = "my game", .sampler_filter = buz::texture_filter::nearest });
	/// @endcode
	/// The most common ones can also be changed at launch, without
	/// rebuilding; the command line wins over the game's settings:
	///
	/// | setting | example |
	/// |---|---|
	/// | `-window_width`, `-window_height` | `-window_width=1920` |
	/// | `-window_title` | `-window_title=Demo` |
	/// | `-gpu` | `-gpu=lowest`, or `-gpu=software` for a software rasterizer |
	/// | `-screenshot`, `-screenshot_frame` | `-screenshot=frame.png -screenshot_frame=300` |
	///
	/// A command line setting the engine does not recognize is logged as a
	/// warning, so a typo is reported instead of being ignored.
	struct engine_settings
	{
		/// @brief Width of the window's drawable area in pixels when it
		/// opens. With OpenGL the window can then be resized and maximized
		/// (read the current size with window::get_size every frame); with
		/// Direct3D 12 and Vulkan it keeps this size.
		uint32_t window_width = 1280;

		/// @brief Height of the window's drawable area in pixels.
		uint32_t window_height = 720;

		/// @brief Text in the window's title bar and on the taskbar.
		std::string window_title = "BuzEngine";

		/// @brief Which graphics card to run on; lowest_score is handy to
		/// test how the game behaves on weaker hardware, software runs
		/// without one.
		adapter_preference gpu_preference = adapter_preference::highest_score;

		/// @brief The background: the color every frame starts with before
		/// anything is drawn.
		color clear_color = { 0.1f, 0.1f, 0.15f, 1.0f };

		/// @brief How textures are filtered when scaled on screen; nearest
		/// keeps pixel art crisp instead of blurring it like linear does.
		texture_filter sampler_filter = texture_filter::linear;

		/// @brief Wait for the monitor between frames: no tearing, and the
		/// frame rate stays at the monitor's refresh rate.
		vsync use_vsync = vsync::yes;

		/// @brief Show the stats overlay (frame rate, draw calls) from the
		/// start. A debug key switches it while the game runs.
		stats_overlay show_stats = stats_overlay::no;

		/// @brief The keys that switch the debug views while the game runs.
		debug_keys debug_controls;

		/// @brief When set, the engine saves frame screenshot_frame as a png
		/// at this path and quits. Until then every frame lasts exactly
		/// 1/60 s and the keyboard and mouse are ignored, so every run, and
		/// every graphics api, draws the same frame and two versions can be
		/// compared pixel by pixel. Relative paths end up in the game's
		/// `saved/<game>` folder next to the executable.
		std::string screenshot_path;

		/// @brief The frame a screenshot run saves (see screenshot_path),
		/// counted from 0.
		int screenshot_frame = 120;
	};
}
