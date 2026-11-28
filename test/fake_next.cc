// A stand-in for a chained proxy (3Dmigoto/EDHM): its D3D11CreateDevice asks for "d3d11.dll" BY NAME, which
// in the game directory is edworld itself. Without edworld's depth guard this recurses until the stack runs out.
#include <windows.h>

#include <d3d11.h>

#include <cstdlib>

using create_device_fn = HRESULT(WINAPI *)(
  IDXGIAdapter *, D3D_DRIVER_TYPE, HMODULE, UINT, D3D_FEATURE_LEVEL const *, UINT, UINT, ID3D11Device **,
  D3D_FEATURE_LEVEL *, ID3D11DeviceContext **
);

static LONG calls{};

extern "C" __declspec(dllexport) LONG fake_next_calls() { return calls; }

// EDWORLD_TEST_WRAP=<n> (tools/test.sh): the made device's immediate context moved onto a copy of its table's first n
// entries in this dll's image, as a wrapper (3Dmigoto) keeps its own: the two words before entry 0 and the entries
// copied, the rest of the array zero, so the table is n entries long; edworld above sees another module's image (or,
// with context_hook = 2 and n under the interfaces' least, a table too short) and hooks in place
static void * wrap_table[2 + 160]{};

static auto wrap_context(ID3D11Device * device) -> void
  {
  wchar_t text[16]{};
  if(not GetEnvironmentVariableW(L"EDWORLD_TEST_WRAP", text, 16))
    return;
  unsigned const n{static_cast<unsigned>(_wtoi(text))};
  ID3D11DeviceContext * context{};
  device->GetImmediateContext(&context);
  if(not context or n == 0 or n > 160)
    {
    if(context)
      context->Release();
    return;
    }
  void ** const runtime{*reinterpret_cast<void ***>(context)};
  for(unsigned i{}; i != 2 + n; ++i)
    wrap_table[i] = runtime[static_cast<int>(i) - 2];
  *reinterpret_cast<void ***>(context) = wrap_table + 2;
  context->Release();
  }

extern "C" HRESULT WINAPI fake_D3D11CreateDevice(
  IDXGIAdapter * a, D3D_DRIVER_TYPE t, HMODULE s, UINT f, D3D_FEATURE_LEVEL const * l, UINT n, UINT v,
  ID3D11Device ** d, D3D_FEATURE_LEVEL * o, ID3D11DeviceContext ** c)
  {
  InterlockedIncrement(&calls);
  HMODULE const by_name{LoadLibraryW(L"d3d11.dll")};
  auto const create{reinterpret_cast<create_device_fn>(GetProcAddress(by_name, "D3D11CreateDevice"))};
  HRESULT const hr{create ? create(a, t, s, f, l, n, v, d, o, c) : E_FAIL};
  if(SUCCEEDED(hr) and d and *d)
    wrap_context(*d);
  return hr;
  }
