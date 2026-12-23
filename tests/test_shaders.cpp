// test_shaders.cpp - the shaders compiled ahead of time (tools/gen_shaders.py), on a software device.
//
//   atmt_shader_test.exe <text_prefilter.hlsl> [dll...]
//
// ImGui's DX11 backend starts on them, they still match their sources, and the given dlls do not
// import a d3dcompiler (under Wine it can be missing, and the overlay then failed to load).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "fnv1a.h"
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "text_prefilter_shaders.h"

namespace {

int g_failed = 0;

void Check(bool ok, const std::string& what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) ++g_failed;
}

std::string ReadAll(const char* path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

bool ContainsNoCase(const std::string& text, const char* word) {
    const size_t n = std::strlen(word);
    for (size_t i = 0; i + n <= text.size(); ++i) {
        if (_strnicmp(text.data() + i, word, n) == 0) return true;
    }
    return false;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    std::string hlsl;
    for (char c : ReadAll(argv[1])) {
        if (c != '\r') hlsl += c;
    }
    Check(!hlsl.empty() && atmt::Fnv1a(hlsl.data(), hlsl.size()) == kTextPrefilterSource,
          "text_prefilter_shaders.h matches text_prefilter.hlsl (else run tools/gen_shaders.py)");

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    const HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
                                         &device, nullptr, &context);
    Check(SUCCEEDED(hr), "a software D3D11 device");
    if (FAILED(hr)) return 1;

    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    Check(SUCCEEDED(device->CreateVertexShader(kTextPrefilterVs, sizeof(kTextPrefilterVs), nullptr, &vs)),
          "the crisp text vertex shader");
    Check(SUCCEEDED(device->CreatePixelShader(kTextPrefilterPs, sizeof(kTextPrefilterPs), nullptr, &ps)),
          "the crisp text pixel shader");
    if (vs != nullptr) vs->Release();
    if (ps != nullptr) ps->Release();

    ImGui::CreateContext();
    Check(ImGui_ImplDX11_Init(device, context), "ImGui's DX11 backend initialises");
    Check(ImGui_ImplDX11_CreateDeviceObjects(), "ImGui's DX11 backend gets its shaders (else run tools/gen_shaders.py)");
    ImGui_ImplDX11_Shutdown();
    ImGui::DestroyContext();

    ID3DBlob* blob = nullptr;
    const char other[] = "float4 main() : SV_Target { return 0; }";
    Check(FAILED(D3DCompile(other, sizeof(other) - 1, nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &blob, nullptr)) &&
              blob == nullptr,
          "an unknown shader is refused");
    context->Release();
    device->Release();

    for (int i = 2; i < argc; ++i) {
        const std::string dll = ReadAll(argv[i]);
        Check(!dll.empty() && !ContainsNoCase(dll, "d3dcompiler"), std::string(argv[i]) + " does not name a d3dcompiler");
    }
    std::printf("%s\n", g_failed == 0 ? "shader test: all passed" : "shader test: FAILED");
    return g_failed == 0 ? 0 : 1;
}
