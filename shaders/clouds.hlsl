// edworld (PoC, clouds): a layer of clouds over a planet the game gives none. Drawn right after the game's own shell
// of the atmosphere, with what that draw has bound: its unit sphere, its object constants at b0 (rows 9..11 turn and
// scale the sphere and place it, in metres from the camera) and its frame constants at b1 - rows 270..273 the
// projection, 291 the light's direction, 293 its colour, 90 and 126 the game's exposure and fade, as its own cloud
// layer reads them. The clouds themselves are worked out here, from noise on the sphere.
cbuffer object : register(b0)
  {
  float4 object_rows[13];  // fits.h clouds_object_rows: the game's window must hold these
  };

cbuffer frame : register(b1)
  {
  float4 frame_rows[335];  // fits.h clouds_frame_rows
  };

cbuffer clouds : register(b4)
  {
  float cloud_height;  // over the surface, as a part of the planet's radius
  float cloud_alpha;
  float cloud_cover;   // 0 clear to 1 overcast
  float cloud_light;   // how much of the sun they give back
  float cloud_compact;
  };

// Row numbers here are for 336 rows. In the 335-row layout only the late
// constants used by the clouds move. Exposure and radius keep their indices.
float4 camera_light_row(uint row)
  {
  return cloud_compact > 0.5f ? frame_rows[row - 1] : frame_rows[row];
  }

struct vs_in
  {
  float3 pos : POSITION;
  };

struct ps_in
  {
  float4 pos : SV_POSITION;
  float3 dir : TEXCOORD0;     // on the sphere, turning with the planet
  float3 normal : TEXCOORD1;  // in the frame the light is given in
  float3 view : TEXCOORD2;    // from the camera, in the same frame
  };

ps_in vs_main(vs_in input)
  {
  ps_in output;
  // row 126 holds the planet's radius in metres, and the shell's reach over it differs from planet to planet
  float scale = frame_rows[126].x * (1.f + cloud_height) / length(object_rows[9].xyz);
  float4 p = float4(input.pos * scale, 1.f);
  precise float x = dot(object_rows[9], p);
  precise float y = dot(object_rows[10], p);
  precise float z = dot(object_rows[11], p);
  output.pos = camera_light_row(270) * x + camera_light_row(271) * y + camera_light_row(272) * z + camera_light_row(273);
  output.view = float3(x, y, z);
  output.dir = normalize(input.pos);
  output.normal = float3(
    dot(object_rows[9].xyz, output.dir), dot(object_rows[10].xyz, output.dir), dot(object_rows[11].xyz, output.dir)
  );
  return output;
  }

float hash(float3 p)
  {
  p = frac(p * 0.3183099f + 0.1f);
  p *= 17.f;
  return frac(p.x * p.y * p.z * (p.x + p.y + p.z));
  }

float noise(float3 p)
  {
  float3 i = floor(p);
  float3 f = frac(p);
  f = f * f * (3.f - 2.f * f);
  return lerp(
    lerp(
      lerp(hash(i), hash(i + float3(1, 0, 0)), f.x),
      lerp(hash(i + float3(0, 1, 0)), hash(i + float3(1, 1, 0)), f.x),
      f.y
    ),
    lerp(
      lerp(hash(i + float3(0, 0, 1)), hash(i + float3(1, 0, 1)), f.x),
      lerp(hash(i + float3(0, 1, 1)), hash(i + float3(1, 1, 1)), f.x),
      f.y
    ),
    f.z
  );
  }

float fbm(float3 p)
  {
  float sum = 0.f;
  float amplitude = 0.5f;
  [unroll]
  for(int i = 0; i != 7; ++i)
    {
    sum += amplitude * noise(p);
    p = p * 2.03f + 7.1f;
    amplitude *= 0.5f;
    }
  return sum;
  }

float4 ps_main(ps_in input) : SV_TARGET
  {
  float3 dir = normalize(input.dir);
  // the warp drags the noise into streaks and swirls, as weather does
  // row 126 holds the planet's radius in metres: no two planets share it, so none shares its clouds
  float planet = frame_rows[126].x;
  float3 seed = frac(planet / float3(977.f, 1543.f, 2111.f)) * 50.f;
  float3 warp = float3(fbm(dir * 3.f + seed), fbm(dir * 3.f + seed + 11.f), fbm(dir * 3.f + seed + 23.f));
  float density = fbm(dir * 7.f + seed + warp * 3.5f);
  // a wide edge, so a cloud thins out into nothing instead of ending in a line
  float edge = 0.62f - 0.3f * cloud_cover;
  density = smoothstep(edge, edge + 0.32f, density);
  density *= density;

  float3 normal = normalize(input.normal);
  // a layer without depth seen edge on is a hard rim: it thins out towards the limb instead
  density *= smoothstep(0.f, 0.25f, abs(dot(normal, normalize(input.view))));
  // the wrap of the light past the terminator the game's own layer reads at row 128, which the game leaves empty
  // over a planet with no layer - its values at one that has
  float light = saturate(dot(normal, -camera_light_row(291).xyz) * 0.85f + 0.15f);
  float3 colour = camera_light_row(293).xyz * light * cloud_light * frame_rows[90].y;
  return float4(colour, density * cloud_alpha * frame_rows[126].z);
  }
