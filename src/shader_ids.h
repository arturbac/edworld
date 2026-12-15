// edworld — the game's shaders edworld knows by name (FNV-1a 64 of the bytecode, as catalog.tsv and the log name them),
// in one place: the code and the settings' defaults take them from here, and eht_private's edworld_install.sh reads
// this file for edshader-catch's watch list (a line per shader, `inline constexpr std::uint64_t <name>_<stage>{0x...ull};`,
// the stage vs, hs, ds, gs, ps or cs), which says when EDHM, placed before edworld, makes one of them as another.
#pragma once

#include <cstdint>

namespace edworld
  {
  // the game of 2026-12-08 (build 104330752) made the panels' and the holograms' shaders anew: the same code, but for
  // the frame's constants (b1) above row 128, one row lower; the family's hash read off its draws with GUI effects on
  // (2026-12-15)
  ///\brief the cockpit's holo panel family
  inline constexpr std::uint64_t panel_family_vs{0x9A80F437CC6C9D3Cull};
  ///\brief the panels with the game's "GUI effects" off
  inline constexpr std::uint64_t panel_plain_vs{0x85CA0AD783DA26B9ull};
  ///\brief the one the game switches the same panels to near a war settlement, surface at PS t1 (2026-10-05)
  inline constexpr std::uint64_t panel_settlement_vs{0xD3C1A35B5A0136EAull};
  ///\brief the hologram's models (the own ship's and the target's), each into a 512x512 surface (2026-10-20)
  inline constexpr std::uint64_t hologram_model_vs{0x11828D7A3FFACCD2ull};
  ///\brief the quad that lays the holograms' surfaces over the scene among the panels (2026-10-20)
  inline constexpr std::uint64_t hologram_quad_vs{0x8F0406C30FE7F2DCull};
  ///\brief the HUD's text shader, which writes the galaxy map's labels too (2026-11-16)
  inline constexpr std::uint64_t galmap_text_vs{0x1012E00B3CB44469ull};
  ///\brief the game's shell of the atmosphere over a planet: where the planet is and how large
  inline constexpr std::uint64_t atmosphere_shell_vs{0xFFB551B5E7E79CEAull};
  }  // namespace edworld
