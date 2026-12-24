# Шейдеры эффектов программы (WebGL, GLSL ES 3.0) → HLSL для Direct3D 11 настоящими компиляторами:
#   GLSL ES 3.0 → GLSL 4.5 (только объявления: текстуры и параметры в блоке) → glslang → SPIR-V → SPIRV-Cross → HLSL SM 5.0.
# Тела шейдеров не трогаем — одни и те же формулы в программе и в движке C++.
# Пишет core/fxgen.hpp. Запуск: python3 gen.py fxsrc.json glslang spirv-cross
import json, subprocess, sys, os, tempfile, re
src, GLS, SPC = sys.argv[1], sys.argv[2], sys.argv[3]
d = json.load(open(src))
HEAD = d['HEAD']
DECL_ES = "uniform sampler2D T;uniform sampler2D H;uniform sampler2DArray HA;uniform vec2 R;uniform float t,B,Bi,ri,KC;uniform float P[8];uniform vec4 C0,C1;in vec2 uv;out vec4 o;"
assert DECL_ES in HEAD, 'объявления в HEAD изменились — обнови gen.py'
DECL = ("layout(binding=0) uniform sampler2D T;layout(binding=1) uniform sampler2D H;layout(binding=2) uniform sampler2DArray HA;"
        "layout(std140,binding=0) uniform UB{vec2 R;float t,B,Bi,ri,KC;float P[8];vec4 C0,C1;};"
        "layout(location=0) in vec2 uv;layout(location=0) out vec4 o;")
# мип-уровней у текстур эффектов нет: texture() = textureLod(…, 0) — так Direct3D принимает выборку в циклах с ветвлением
H450 = HEAD.replace('#version 300 es', '#version 450\n#define texture(s, p) textureLod(s, p, 0.)\n').replace('precision highp float;precision highp sampler2DArray;', '').replace(DECL_ES, DECL)
tmp = tempfile.mkdtemp()
def compile_(name, body):
    g = os.path.join(tmp, name + '.frag'); sp = g + '.spv'
    open(g, 'w').write(H450 + body + '\n}\n')
    r = subprocess.run([GLS, '-V', '--target-env', 'vulkan1.0', '-S', 'frag', '-o', sp, g], capture_output=True, text=True)
    if r.returncode: return None, (r.stdout + r.stderr)[-800:]
    r = subprocess.run([SPC, sp, '--hlsl', '--shader-model', '50', '--entry', 'main'], capture_output=True, text=True)
    if r.returncode: return None, r.stderr[-800:]
    return r.stdout, None
out, errs = [], []
def add(key, body, kind):
    h, e = compile_(re.sub(r'[^A-Za-z0-9_]', lambda m: '_%x' % ord(m.group()), key), body)
    if e: errs.append((key, e)); return
    out.append((key, kind, h))
add('_copy', '', 'post')
for k, v in d['POSTB'].items(): add(k, v, 'post')
for k, v in d['fx'].items():
    add(k, v['gl'], 'fx')
    if v['sim']: add(k + '#sim', v['sim'], 'sim')
for k, v in d.get('eng', {}).items(): add('=' + k, v, 'eng')  # CSS- и canvas-эффекты: шейдеры движка (ENGFX)
for k, v in d.get('gen', {}).items(): add('g:' + k, v, 'gen')  # генераторы (ENGGEN)
for k, e in errs: print('ОШИБКА', k, e, file=sys.stderr)
def cstr(s): return 'R"FX(' + s + ')FX"'
meta = {k: {kk: v[kk] for kk in ('st', 'cat', 'diff', 'par', 'pre2')} for k, v in d['fx'].items()}
with open(os.path.join(os.path.dirname(__file__), '..', 'core', 'fxgen.hpp'), 'w') as f:
    f.write('// СОЗДАНО gen.py из шейдеров программы (index.html) — не править руками.\n#pragma once\nnamespace ms { namespace fxgen {\n')
    f.write('struct Src { const char* key; const char* kind; const char* hlsl; };\n')
    f.write('inline const Src kSrc[] = {\n')
    for k, kind, h in out: f.write('  {"%s", "%s", %s},\n' % (k, kind, cstr(h)))
    f.write('};\ninline const char* const kMeta = ' + cstr(json.dumps(meta, ensure_ascii=False)) + ';\n}}\n')
print(len(out), 'шейдеров переведено,', len(errs), 'ошибок')
sys.exit(1 if errs else 0)
