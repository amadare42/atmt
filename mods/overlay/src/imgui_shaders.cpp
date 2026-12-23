// imgui_shaders.cpp - D3DCompile for ImGui's DX11 backend, answered from shaders compiled ahead of time.
//
// The backend calls D3DCompile at start, which made this dll import d3dcompiler_47.dll. Under Wine
// that dll can be missing or blocked by a dll override, and then LoadLibrary refused the overlay
// (error 126) and every mod that draws in it lost its UI. Defining the function here satisfies the
// backend's call at link time, with third_party/imgui left as it is.
//
// Only the backend's own two shaders are known. After an ImGui update that changes them this fails
// (tests/test_shaders.cpp catches it): run tools/gen_shaders.py.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3dcompiler.h>

#include <cstring>

#include "fnv1a.h"
#include "imgui_shaders.h"

namespace {

// A blob over static data: the backend only reads it and releases it.
class StaticBlob final : public ID3DBlob {
public:
    StaticBlob(const unsigned char* data, SIZE_T size) : data_(data), size_(size) {}
    virtual ~StaticBlob() = default;

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void** out) override {
        if (out != nullptr) *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&refs_)); }
    ULONG STDMETHODCALLTYPE Release() override {
        const LONG left = InterlockedDecrement(&refs_);
        if (left == 0) delete this;
        return static_cast<ULONG>(left);
    }
    LPVOID STDMETHODCALLTYPE GetBufferPointer() override { return const_cast<unsigned char*>(data_); }
    SIZE_T STDMETHODCALLTYPE GetBufferSize() override { return size_; }

private:
    const unsigned char* data_;
    SIZE_T size_;
    LONG refs_ = 1;
};

}  // namespace

extern "C" HRESULT WINAPI D3DCompile(LPCVOID source, SIZE_T size, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*,
                                     LPCSTR, LPCSTR target, UINT, UINT, ID3DBlob** code, ID3DBlob** errors) {
    if (errors != nullptr) *errors = nullptr;
    if (code == nullptr) return E_INVALIDARG;
    *code = nullptr;
    if (source == nullptr || target == nullptr) return E_INVALIDARG;
    const uint32_t hash = atmt::Fnv1a(source, size);
    if (hash == kImGuiVsSource && std::strcmp(target, "vs_4_0") == 0) {
        *code = new StaticBlob(kImGuiVs, sizeof(kImGuiVs));
    } else if (hash == kImGuiPsSource && std::strcmp(target, "ps_4_0") == 0) {
        *code = new StaticBlob(kImGuiPs, sizeof(kImGuiPs));
    } else {
        return E_FAIL;
    }
    return S_OK;
}
