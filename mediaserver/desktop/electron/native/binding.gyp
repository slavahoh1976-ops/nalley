{
  "targets": [{
    "target_name": "msout",
    "sources": ["msout.cc"],
    "include_dirs": ["<!@(node -p \"require('node-addon-api').include\")"],
    "defines": ["NAPI_DISABLE_CPP_EXCEPTIONS", "NAPI_VERSION=8", "UNICODE", "_UNICODE"],
    "conditions": [["OS=='win'", {
      "libraries": ["d3d11.lib", "dxgi.lib", "d3dcompiler.lib", "user32.lib", "gdi32.lib"],
      "msvs_settings": { "VCCLCompilerTool": { "AdditionalOptions": ["/std:c++17", "/utf-8"], "ExceptionHandling": 1 } }
    }]]
  }]
}
