// edworld — pure arithmetic on what a panel draw carries; no D3D, testable anywhere.
#pragma once

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string_view>

#include <edplugin_common/shader/shader.h>

namespace edworld
  {
  ///\brief how many rows of RowPitch a mapped texture holds: a block-compressed format's row is a row of 4x4 blocks,
  /// so a whole height of them would read four times past the end
  [[nodiscard]]
  constexpr auto mapped_rows(std::uint32_t dxgi_format, std::uint32_t height) noexcept -> std::uint32_t
    {
    bool const blocks{(dxgi_format >= 70u and dxgi_format <= 84u) or (dxgi_format >= 94u and dxgi_format <= 99u)};
    return blocks ? (height + 3u) / 4u : height;
    }

  static_assert(mapped_rows(28u, 512u) == 512u, "RGBA8 is a row of pixels");
  static_assert(mapped_rows(80u, 512u) == 128u, "BC4 is a row of blocks");
  static_assert(mapped_rows(70u, 6u) == 2u, "a part of a block is a block");

  // the hash shaders are named by: FNV-1a 64 over the whole bytecode, from the plugins' basis (edplugin_common's)
  using edplugin_common::fnv1a64;

  struct ndc_t
    {
    float x;
    float y;
    float w;
    };

  ///\brief clip -> normalised device coordinates; none behind the eye
  [[nodiscard]]
  inline auto clip_to_ndc(float const (&clip)[4]) noexcept -> std::optional<ndc_t>
    {
    if(not(clip[3] > 1e-4f))
      return std::nullopt;
    return ndc_t{clip[0] / clip[3], clip[1] / clip[3], clip[3]};
    }

  ///\brief rows 4..7 of cb0 transform a point with one dp4 each; the local origin (0,0,0,1) lands on their w column
  inline auto anchor_from_cb0(float const (&cb0)[12][4], float (&clip)[4]) noexcept -> void
    {
    for(int r{}; r != 4; ++r)
      clip[r] = cb0[4 + r][3];
    }

  ///\brief a point in the panel's local space through rows 4..7
  inline auto project_local(float const (&cb0)[12][4], float x, float y, float z, float (&clip)[4]) noexcept -> void
    {
    for(int r{}; r != 4; ++r)
      clip[r] = cb0[4 + r][0] * x + cb0[4 + r][1] * y + cb0[4 + r][2] * z + cb0[4 + r][3];
    }

  ///\brief the instance record the panel family reads at VS t33 (stride 336): uniform scale @4, orientation as
  /// 4 x unorm16 @8, position (float3) @16 - EDVR's decode (fss_panel_rect.cpp, fss_panel_vs.h)
  struct record_t
    {
    float scale;
    float orientation[4];
    float position[3];
    };

  ///\brief a record's 16-bit fields as the game unpacks them: value * this - 1
  inline constexpr float record_unit{0.000031f};

  [[nodiscard]]
  inline auto decode_record(std::uint8_t const * r) noexcept -> record_t
    {
    record_t out{};
    std::uint32_t xy{}, zw{};
    std::memcpy(&out.scale, r + 4, 4);
    std::memcpy(&xy, r + 8, 4);
    std::memcpy(&zw, r + 12, 4);
    std::memcpy(out.position, r + 16, 12);
    out.orientation[0] = static_cast<float>(xy & 0xFFFFu) * record_unit - 1.0f;
    out.orientation[1] = static_cast<float>(xy >> 16u) * record_unit - 1.0f;
    out.orientation[2] = static_cast<float>(zw & 0xFFFFu) * record_unit - 1.0f;
    out.orientation[3] = static_cast<float>(zw >> 16u) * record_unit - 1.0f;
    return out;
    }

  ///\brief "81216C77F90DEDD6" -> value; hex only, 1..16 digits
  [[nodiscard]]
  constexpr auto parse_hash(std::string_view text) noexcept -> std::optional<std::uint64_t>
    {
    while(not text.empty() and (text.front() == ' ' or text.front() == '\t'))
      text.remove_prefix(1);
    while(not text.empty() and (text.back() == ' ' or text.back() == '\t' or text.back() == '\r'))
      text.remove_suffix(1);
    if(text.empty() or text.size() > 16)
      return std::nullopt;
    std::uint64_t v{};
    for(char const c: text)
      {
      std::uint64_t d{};
      if(c >= '0' and c <= '9')
        d = static_cast<std::uint64_t>(c - '0');
      else if(c >= 'a' and c <= 'f')
        d = static_cast<std::uint64_t>(c - 'a' + 10);
      else if(c >= 'A' and c <= 'F')
        d = static_cast<std::uint64_t>(c - 'A' + 10);
      else
        return std::nullopt;
      v = (v << 4) | d;
      }
    return v;
    }
  // ---- the panel family's vertex (VB1, stride 40): what the list under the jump panel is placed by ----
  // Read off the game's draws on 2026-10-05 (tools/geometry_dump.py): bytes 0..15 the packed position (pva, EDVR's
  // decode), bytes 16..19 the surface coordinate as two unorm16 halves, u = (h / 32767 - 1) * 16 - the vertex UV
  // EDVR's transcription scales by 16 (its 0.000031 is the shader's 1/32767, rounded in the listing).
  inline constexpr std::uint32_t vertex_stride{40};

  struct vec3_t
    {
    float x, y, z;
    };

  ///\brief the local position packed in a vertex's first three words (EDVR's edvrDecodePos)
  [[nodiscard]]
  inline auto decode_local(std::uint32_t x, std::uint32_t y, std::uint32_t z) noexcept -> vec3_t
    {
    std::uint32_t const fmt{(z >> 24u) & 0x7Fu};
    if(fmt == 64u)
      {
      float const lx{static_cast<float>(x & 0xFFFFu)}, hx{static_cast<float>(x >> 16u)};
      float const ly{static_cast<float>(y & 0xFFFFu)}, hy{static_cast<float>(y >> 16u)};
      float const s{std::exp2(hy * 0.000244f) - 1.f};
      return {(lx * record_unit - 1.f) * s, (hx * record_unit - 1.f) * s, (ly * record_unit - 1.f) * s};
      }
    std::uint32_t const sh{(z >> 24u) & 31u};
    float const scl{1.f / static_cast<float>((1u << ((20u - fmt) & 31u)) - 1u)};
    float const offs{static_cast<float>(1u << sh)};
    std::uint32_t const xb{x & 0x1FFFFFu};
    std::uint32_t const yb{(x >> 21u) + ((y & 0x3FFu) << 11u)};
    std::uint32_t const zb{(y >> 10u) & 0x1FFFFFu};
    return {static_cast<float>(xb) * scl - offs, static_cast<float>(yb) * scl - offs, static_cast<float>(zb) * scl - offs};
    }

  ///\brief the surface coordinate (0..1) of a vertex, from its fifth word
  inline auto decode_uv(std::uint32_t word, float & u, float & v) noexcept -> void
    {
    u = (static_cast<float>(word & 0xFFFFu) / 32767.f - 1.f) * 16.f;
    v = (static_cast<float>(word >> 16u) / 32767.f - 1.f) * 16.f;
    }

  ///\brief how a flat panel maps its local x, y to its surface's pixels: px = a x + b y + c, py = d x + e y + f;
  /// z is the panel's plane
  struct panel_map_t
    {
    float a, b, c, d, e, f;
    float z;
    };

  ///\brief the map through three of a panel's corners (local, pixels); none when they are in a line
  [[nodiscard]]
  inline auto map_from(vec3_t const (&p)[3], float const (&px)[3][2]) noexcept -> std::optional<panel_map_t>
    {
    float const x1{p[1].x - p[0].x}, y1{p[1].y - p[0].y}, x2{p[2].x - p[0].x}, y2{p[2].y - p[0].y};
    float const det{x1 * y2 - x2 * y1};
    if(not(std::fabs(det) > 1e-9f))
      return std::nullopt;
    auto solve = [&](float q0, float q1, float q2, float & ka, float & kb, float & kc)
      {
      float const r1{q1 - q0}, r2{q2 - q0};
      ka = (r1 * y2 - r2 * y1) / det;
      kb = (x1 * r2 - x2 * r1) / det;
      kc = q0 - ka * p[0].x - kb * p[0].y;
      };
    panel_map_t m{};
    solve(px[0][0], px[1][0], px[2][0], m.a, m.b, m.c);
    solve(px[0][1], px[1][1], px[2][1], m.d, m.e, m.f);
    m.z = (p[0].z + p[1].z + p[2].z) / 3.f;
    return m;
    }

  ///\brief a surface pixel back to the panel's local plane; none when the map cannot be inverted
  [[nodiscard]]
  inline auto local_of(panel_map_t const & m, float px, float py) noexcept -> std::optional<vec3_t>
    {
    float const det{m.a * m.e - m.b * m.d};
    if(not(std::fabs(det) > 1e-12f))
      return std::nullopt;
    float const rx{px - m.c}, ry{py - m.f};
    return vec3_t{(rx * m.e - ry * m.b) / det, (m.a * ry - m.d * rx) / det, m.z};
    }
  // ---- the superpower the game writes on the jump panel: the emblem is chosen by it ----
  // The game draws a wrong emblem for the Federation, the Empire and the Alliance, but writes the superpower right,
  // as text in the row labelled SUPERPOWER. The game's text is drawn pixel for pixel the same every time on the
  // 3072x660 surface, so the word is told by its width against the label's, measured on 2026-10-05: the label 231
  // pixels wide (x 1112-1343), ALLIANCE 154 (0.667); from the game's screenshots, against the label: EMPIRE 0.509,
  // FEDERATION 0.859, INDEPENDENT 0.994. The rows are 40 pixels apart; the emblem stands beside the three rows from
  // SUPERPOWER down, its centre 40 pixels under the SUPERPOWER row's.
  enum struct superpower_e : std::uint8_t
    {
    none,
    federation,
    empire,
    alliance,
    independent
    };

  struct superpower_reading_t
    {
    ///\brief a row labelled SUPERPOWER was found (else the panel has none, or is not drawn yet)
    bool label_found;
    ///\brief the word told by its width; none when no width fits (the row found all the same)
    superpower_e superpower;
    ///\brief the row's top and bottom, the label's and the word's widths, in the surface's pixels
    std::int32_t row_top, row_bottom;
    std::int32_t label_width, value_width;
    };

  ///\brief where the panel's rows are read on its 3072x660 surface: the labels' column, the values' column
  inline constexpr std::int32_t superpower_label_x0{1100}, superpower_label_x1{1400};
  inline constexpr std::int32_t superpower_value_x0{1700}, superpower_value_x1{1980};
  inline constexpr std::int32_t superpower_area_y0{100}, superpower_area_y1{470};
  inline constexpr std::int32_t superpower_label_width{231};
  inline constexpr std::int32_t superpower_row_pitch{40};

  ///\brief the SUPERPOWER row in an RGBA copy of the panel's area (pixel (x, y) at data + y * pitch + x * 4, its
  /// top left at (origin_x, origin_y) on the surface). The rows are the bands of light pixels in the labels' column;
  /// the first two (the region, the system and its distance) are never the superpower's, so a system name of the
  /// label's width cannot be taken for it
  [[nodiscard]]
  inline auto read_superpower(std::uint8_t const * data, std::uint32_t pitch, std::int32_t width, std::int32_t height,
                              std::int32_t origin_x, std::int32_t origin_y) noexcept -> superpower_reading_t
    {
    superpower_reading_t out{};
    auto const light = [&](std::int32_t x, std::int32_t y) -> bool
      {
      std::uint8_t const * p{data + static_cast<std::size_t>(y) * pitch + static_cast<std::size_t>(x) * 4u};
      return p[3] != 0 and (p[0] > 90 or p[1] > 90 or p[2] > 90);
      };
    auto const span = [&](std::int32_t y0, std::int32_t y1, std::int32_t sx0, std::int32_t sx1, std::int32_t & lo, std::int32_t & hi)
      {
      lo = INT32_MAX;
      hi = INT32_MIN;
      std::int32_t const x0{std::max(sx0 - origin_x, 0)}, x1{std::min(sx1 - origin_x, width)};
      for(std::int32_t y{y0}; y <= y1; ++y)
        for(std::int32_t x{x0}; x < x1; ++x)
          if(light(x, y))
            {
            lo = std::min(lo, x);
            hi = std::max(hi, x);
            }
      return lo <= hi;
      };
    std::int32_t const lx0{std::max(superpower_label_x0 - origin_x, 0)}, lx1{std::min(superpower_label_x1 - origin_x, width)};
    if(lx0 >= lx1)
      return out;
    // the bands of rows with light pixels in the labels' column; a gap of up to two rows stays inside a band
    constexpr std::int32_t max_bands{16};
    std::int32_t tops[max_bands]{}, bottoms[max_bands]{};
    std::int32_t bands{};
    std::int32_t top{-1}, last{-1};
    for(std::int32_t y{}; y < height and bands < max_bands; ++y)
      {
      std::int32_t n{};
      for(std::int32_t x{lx0}; x < lx1; ++x)
        n += light(x, y) ? 1 : 0;
      if(n <= 2)
        continue;
      if(top >= 0 and y > last + 3)
        {
        tops[bands] = top;
        bottoms[bands++] = last;
        top = -1;
        }
      if(top < 0)
        top = y;
      last = y;
      }
    if(top >= 0 and bands < max_bands)
      {
      tops[bands] = top;
      bottoms[bands++] = last;
      }
    std::int32_t rows{};
    for(std::int32_t i{}; i != bands; ++i)
      {
      if(bottoms[i] - tops[i] < 9)
        continue;  // a line, a stripe: no row of text
      if(rows++ < 2)
        continue;
      std::int32_t l_lo, l_hi, v_lo, v_hi;
      if(not span(tops[i], bottoms[i], superpower_label_x0, superpower_label_x1, l_lo, l_hi))
        continue;
      std::int32_t const label{l_hi - l_lo};
      if(label < superpower_label_width - 3 or label > superpower_label_width + 3)
        continue;
      out.label_found = true;
      out.row_top = tops[i] + origin_y;
      out.row_bottom = bottoms[i] + origin_y;
      out.label_width = label;
      if(not span(tops[i], bottoms[i], superpower_value_x0, superpower_value_x1, v_lo, v_hi))
        return out;
      out.value_width = v_hi - v_lo;
      float const ratio{static_cast<float>(out.value_width) / static_cast<float>(label)};
      struct word_t
        {
        superpower_e superpower;
        float ratio;
        };
      constexpr word_t words[]{{superpower_e::empire, 0.509f}, {superpower_e::alliance, 0.667f},
                               {superpower_e::federation, 0.859f}, {superpower_e::independent, 0.994f}};
      for(word_t const & w: words)
        if(std::fabs(ratio - w.ratio) <= 0.05f)
          out.superpower = w.superpower;
      return out;
      }
    return out;
    }

  ///\brief the emblem's centre for a SUPERPOWER row found at [top, bottom] on the surface
  [[nodiscard]]
  constexpr auto emblem_centre_y(superpower_reading_t const & r) noexcept -> float
    {
    return static_cast<float>(r.row_top + r.row_bottom) / 2.f + static_cast<float>(superpower_row_pitch);
    }
  // ---- the factions list's rows ----
  struct list_lines_t
    {
    std::uint32_t factions;  ///< faction rows shown
    std::uint32_t source;    ///< 1: a last row naming the source (EDSM's list, the test's placeholder)
    };

  ///\brief the list's rows: up to max_factions of count (or that many placeholder rows in test mode with nothing to
  /// list), and a row more for the source when the list is EDSM's - never taken from the factions
  [[nodiscard]]
  constexpr auto list_lines(std::uint32_t count, bool from_edsm, bool placeholder, std::uint32_t max_factions) noexcept -> list_lines_t
    {
    std::uint32_t const most{std::max(max_factions, 1u)};
    return {placeholder ? most : std::min(count, most), from_edsm or placeholder ? 1u : 0u};
    }

  ///\brief whether EDSM's list has its source line, by list_source (mode): 0 none, 1 the age alone (none when the age
  /// is not known, updated_unix_s 0 or less), 2 or more the source and the age
  [[nodiscard]]
  constexpr auto edsm_source_row(std::uint32_t mode, std::int64_t updated_unix_s) noexcept -> bool
    {
    return mode != 0 and (mode != 1 or updated_unix_s > 0);
    }

  ///\brief the list box's height for those rows, in pixels
  [[nodiscard]]
  constexpr auto list_height(list_lines_t const & l, float line, float pad) noexcept -> float
    {
    return static_cast<float>(l.factions + l.source) * line + 2.f * pad;
    }

  ///\brief a pixel coordinate from a float of the settings, held to [0, limit]: a negative value, NaN or one past
  /// the surface never reaches the cast (undefined for them)
  [[nodiscard]]
  constexpr auto to_pixel(float v, std::uint32_t limit) noexcept -> std::uint32_t
    {
    if(not(v > 0.f))  // NaN too
      return 0u;
    if(v >= static_cast<float>(limit))
      return limit;
    return static_cast<std::uint32_t>(v);
    }

  // ---- edworld's name and version in a corner of the picture (build_info) ----
  struct corner_text_t
    {
    float x;  ///< the text's left edge
    float y;  ///< its top
    };

  struct hud_span_t
    {
    std::uint32_t left;   ///< the part's left edge
    std::uint32_t width;  ///< its width
    };

  ///\brief the part of a picture of width x height the game lays its HUD in: in a picture wider than 16:9 (a wide
  /// window, a desktop over several monitors) the middle height x 16/9 of it, rounded to a whole pixel; in one of
  /// 16:9 or narrower, all of it. A picture called 16:9 that is a pixel or two wider (1366x768) counts as 16:9
  [[nodiscard]]
  constexpr auto hud_span(std::uint32_t width, std::uint32_t height) noexcept -> hud_span_t
    {
    std::uint64_t const span{(std::uint64_t{height} * 32u + 9u) / 18u};
    if(height == 0u or width <= span + 2u)
      return {0u, width};
    return {static_cast<std::uint32_t>((width - span) / 2u), static_cast<std::uint32_t>(span)};
    }

  static_assert(
    hud_span(5760u, 1080u).left == 1920u and hud_span(5760u, 1080u).width == 1920u,
    "three 1920x1080 monitors: the middle one"
  );
  static_assert(hud_span(3440u, 1440u).left == 440u and hud_span(3440u, 1440u).width == 2560u, "21:9");
  static_assert(hud_span(9000u, 2160u).left == 2580u and hud_span(9000u, 2160u).width == 3840u, "wider than 16:9");
  static_assert(hud_span(1920u, 1080u).left == 0u and hud_span(1920u, 1080u).width == 1920u, "16:9: all of it");
  static_assert(hud_span(2560u, 1440u).left == 0u and hud_span(2560u, 1440u).width == 2560u, "16:9: all of it");
  static_assert(hud_span(1366u, 768u).left == 0u and hud_span(1366u, 768u).width == 1366u, "1366x768 counts as 16:9");
  static_assert(hud_span(1360u, 768u).left == 0u and hud_span(1360u, 768u).width == 1360u, "a little narrower");
  static_assert(hud_span(1920u, 1200u).left == 0u and hud_span(1920u, 1200u).width == 1920u, "16:10: all of it");
  static_assert(hud_span(1920u, 0u).left == 0u and hud_span(1920u, 0u).width == 1920u, "no height: all of it");

  ///\brief where a text of text_w x text_h goes in a picture of width x height, margin pixels in from a corner of
  /// the part the game lays its HUD in (hud_span): 1 top left, 2 top right, 3 bottom right, 4 bottom left
  /// (clockwise); any other value as 3
  [[nodiscard]]
  constexpr auto corner_text_at(
    std::uint32_t corner, std::uint32_t width, std::uint32_t height, float text_w, float text_h, float margin
  ) noexcept -> corner_text_t
    {
    hud_span_t const hud{hud_span(width, height)};
    float const hud_left{static_cast<float>(hud.left)};
    float const hud_right{static_cast<float>(hud.left + hud.width)};
    bool const left{corner == 1u or corner == 4u};
    bool const top{corner == 1u or corner == 2u};
    return {
      left ? hud_left + margin : hud_right - margin - text_w,
      top ? margin : static_cast<float>(height) - margin - text_h
    };
    }

  static_assert(
    corner_text_at(1u, 9000u, 2160u, 300.f, 24.f, 16.f).x == 2596.f
      and corner_text_at(1u, 9000u, 2160u, 300.f, 24.f, 16.f).y == 16.f,
    "top left of the HUD's part"
  );
  static_assert(
    corner_text_at(3u, 9000u, 2160u, 300.f, 24.f, 16.f).x == 6104.f
      and corner_text_at(3u, 9000u, 2160u, 300.f, 24.f, 16.f).y == 2120.f,
    "bottom right of the HUD's part"
  );
  static_assert(corner_text_at(2u, 1920u, 1080u, 300.f, 24.f, 16.f).x == 1604.f, "16:9: the picture's own corner");

  ///\brief the line `index` of a corner's block of lines, line_h apart: 0 = edworld's own, in the corner; the others
  /// away from it (above at the bottom corners, below at the top ones) - the other plugins' lines (2026-11-19)
  [[nodiscard]]
  constexpr auto corner_line_at(
    std::uint32_t corner,
    std::uint32_t width,
    std::uint32_t height,
    float text_w,
    float text_h,
    float margin,
    float line_h,
    std::uint32_t index
  ) noexcept -> corner_text_t
    {
    corner_text_t at{corner_text_at(corner, width, height, text_w, text_h, margin)};
    bool const top{corner == 1u or corner == 2u};
    at.y += (top ? 1.f : -1.f) * line_h * static_cast<float>(index);
    return at;
    }

  // ---- the pad's text (PoC, 2026-10-21) ----
  // After the tower gives a pad, the 2200x1800 HUD surface carries a grey box with "PROCEED TO LANDING PAD n - m:ss" in
  // two lines (in the game's language): x 1170..1579, y 819..899 in three frame dumps of two commanders (Vera Military
  // Outpost, Brewer Site, a Coriolis), and none before the grant. Its fill is a dark grey of alpha 64..191 under white text.
  inline constexpr std::int32_t pad_box_x{1170}, pad_box_y{819}, pad_box_width{410}, pad_box_height{81};

  ///\brief whether the pad's box shows in an area of RGBA8 pixels (row pitch in bytes) copied from the box's place: at
  /// least `min_share` of the pixels are the box's fill (alpha 64..191, red under 32); none show on an empty surface
  [[nodiscard]]
  inline auto pad_box_present(std::uint8_t const * pixels, std::uint32_t pitch, std::int32_t width, std::int32_t height,
                              float min_share = 0.6f) noexcept -> bool
    {
    if(not pixels or width <= 0 or height <= 0)
      return false;
    std::int64_t fill{};
    for(std::int32_t y{}; y != height; ++y)
      {
      std::uint8_t const * row{pixels + static_cast<std::size_t>(y) * pitch};
      for(std::int32_t x{}; x != width; ++x)
        {
        std::uint8_t const * p{row + static_cast<std::size_t>(x) * 4u};
        if(p[3] >= 64u and p[3] <= 191u and p[0] < 32u)
          ++fill;
        }
      }
    return static_cast<float>(fill) >= min_share * static_cast<float>(static_cast<std::int64_t>(width) * height);
    }

  ///\brief after each new text in the box a sample a second for this long: the countdown under the pad's number ("9:59")
  /// runs its last digit through all ten, in the number's own font (2026-10-21)
  inline constexpr std::uint64_t pad_burst_ms{10500};

  ///\brief a second sample of a burst is due: a second or more since the last one, before the burst's end
  [[nodiscard]]
  constexpr auto pad_burst_due(std::uint64_t now_ms, std::uint64_t written_ms, std::uint64_t burst_until_ms) noexcept -> bool
    {
    return now_ms < burst_until_ms and now_ms - written_ms >= 1000u;
    }

  ///\brief whether the box's text differs from the one kept (its alpha, width x height bytes, row by row): at least
  /// `min_share` of the pixels differ in alpha by more than 48. The box stays up while its text changes (Coppel City,
  /// 2026-10-21: "DOCKING REQUEST SENT." became the pad's text in the same box), so each new text is a new sample
  [[nodiscard]]
  inline auto pad_box_changed(std::uint8_t const * pixels, std::uint32_t pitch, std::int32_t width, std::int32_t height,
                              std::uint8_t const * kept_alpha, float min_share = 0.02f) noexcept -> bool
    {
    if(not pixels or width <= 0 or height <= 0)
      return false;
    if(not kept_alpha)
      return true;
    std::int64_t differ{};
    for(std::int32_t y{}; y != height; ++y)
      {
      std::uint8_t const * row{pixels + static_cast<std::size_t>(y) * pitch};
      std::uint8_t const * kept{kept_alpha + static_cast<std::size_t>(y) * static_cast<std::size_t>(width)};
      for(std::int32_t x{}; x != width; ++x)
        {
        int const a{row[static_cast<std::size_t>(x) * 4u + 3u]}, b{kept[x]};
        if(a - b > 48 or b - a > 48)
          ++differ;
        }
      }
    return static_cast<float>(differ) >= min_share * static_cast<float>(static_cast<std::int64_t>(width) * height);
    }
  }  // namespace edworld
