{
  "targets": [
    {
      "target_name": "msout",
      "sources": [
        "msout.cc"
      ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")"
      ],
      "defines": [
        "NAPI_DISABLE_CPP_EXCEPTIONS",
        "NAPI_VERSION=8",
        "UNICODE",
        "_UNICODE"
      ],
      "conditions": [
        [
          "OS=='win'",
          {
            "libraries": [
              "d3d11.lib",
              "dxgi.lib",
              "d3dcompiler.lib",
              "user32.lib",
              "gdi32.lib",
              "winmm.lib",
              "windowscodecs.lib",
              "ole32.lib"
            ],
            "msvs_settings": {
              "VCCLCompilerTool": {
                "AdditionalOptions": [
                  "/utf-8",
                  "/std:c++17"
                ],
                "ExceptionHandling": 1
              }
            }
          }
        ]
      ]
    },
    {
      "target_name": "msdec",
      "sources": [
        "msdec.cc"
      ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")"
      ],
      "defines": [
        "NAPI_DISABLE_CPP_EXCEPTIONS",
        "NAPI_VERSION=8",
        "UNICODE",
        "_UNICODE"
      ],
      "cflags_cc!": [
        "-fno-exceptions"
      ],
      "cflags_cc": [
        "-std=c++17",
        "-O3"
      ],
      "xcode_settings": {
        "GCC_ENABLE_CPP_EXCEPTIONS": "YES",
        "CLANG_CXX_LANGUAGE_STANDARD": "c++17",
        "MACOSX_DEPLOYMENT_TARGET": "10.14"
      },
      "msvs_settings": {
        "VCCLCompilerTool": {
          "AdditionalOptions": [
            "/utf-8",
            "/std:c++17",
            "/O2"
          ],
          "ExceptionHandling": 1
        }
      }
    }
  ]
}