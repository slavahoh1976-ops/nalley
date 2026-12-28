# Калькулятор в числовых полях ImGui (как в Resolume): правка imgui_widgets.cpp перед сборкой.
import sys
p = sys.argv[1]; s = open(p, encoding='utf-8').read()
if 'ImCalcEval' in s: sys.exit(0)
a = '''    while (ImCharIsBlankA(*buf))
        buf++;
    if (!buf[0])'''
assert s.count(a) == 1, 'DataTypeApplyFromText'
s = s.replace(a, '''    while (ImCharIsBlankA(*buf))
        buf++;
    char calc_buf[64];  // калькулятор: «128*8» → 1024
    { double cv; if (buf[0] && ::ImCalcEval(buf, &cv)) { ImFormatString(calc_buf, IM_ARRAYSIZE(calc_buf), "%.10g", cv); buf = calc_buf; } }
    if (!buf[0])''')
d = 'bool ImGui::DataTypeApplyFromText('
assert s.count(d) == 1
s = s.replace(d, 'bool ImCalcEval(const char* t, double* out);  // калькулятор — в main.cpp\n' + d)
for a in ["(c != c_decimal_point) && (c != '-') && (c != '+') && (c != '*') && (c != '/'))",
          "(c != c_decimal_point) && (c != '-') && (c != '+') && (c != '*') && (c != '/') && (c != 'e') && (c != 'E'))"]:
    assert s.count(a) == 1, a
    s = s.replace(a, a[:-1] + " && (c != '(') && (c != ')') && (c != ',') && (c != 'x') && (c != 'X') && (c != ' '))")
open(p, 'w', encoding='utf-8').write(s)
