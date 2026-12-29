"""GLSL-Minifier: Kommentare/Leerraum weg, Bezeichner nach Haeufigkeit kuerzen, als C-Array einbetten."""
import os, re, glob, collections
KEEP = set('''if else for while do return discard break continue in out inout uniform layout location binding std140 std430 buffer readonly const flat struct true false void
float int uint bool vec2 vec3 vec4 ivec2 ivec3 ivec4 uvec2 uvec3 bvec3 mat2 mat3 mat4 sampler2D sampler3D sampler2DShadow precision highp
sin cos tan asin acos atan pow exp log exp2 log2 sqrt inversesqrt abs sign floor ceil fract mod min max clamp mix step smoothstep length distance dot cross normalize reflect refract
texture textureLod texelFetch textureSize dFdx dFdy fwidth any all not lessThan greaterThan equal transpose inverse isnan isinf floatBitsToUint uintBitsToFloat round trunc
vertices triangles fractional_odd_spacing ccw cw gl_in gl_out gl_TessLevelOuter gl_TessLevelInner gl_TessCoord gl_InvocationID gl_Position gl_FragCoord gl_VertexID gl_InstanceID gl_FragDepth gl_PointSize gl_FrontFacing main define version core ifdef endif'''.split())
TOK = re.compile(r'(?P<pp>^[ \t]*\#[^\n]*)|(?P<id>[A-Za-z_]\w*)|(?P<num>(?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?[uf]?)|(?P<op>[^\sA-Za-z_0-9])', re.M)

def toks(src):
    src = re.sub(r'/\*.*?\*/', '', src, flags=re.S); src = re.sub(r'//[^\n]*', '', src)
    r = []; prev = ''
    for m in TOK.finditer(src):
        k = m.lastgroup; t = m.group().strip()
        if k == 'id' and prev == '.': k = 'sw'
        if k == 'num' and '.' in t and 'e' not in t.lower():
            a, b = t.split('.'); b = b.rstrip('0'); a = a.lstrip('0')
            t = (a or ('0' if not b else '')) + '.' + b
        r.append((k, t)); prev = t
    return r

def build(R, B):
    files = sorted(glob.glob(f'{R}/shaders/*.glsl')); T = {os.path.basename(f)[:-5]: toks(open(f, encoding='utf-8').read()) for f in files}
    cnt = collections.Counter(t for v in T.values() for k, t in v if k == 'id' and t not in KEEP)
    A = 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ'
    names = (x for x in list(A) + [a + b for a in A for b in A] if x not in KEEP); used = set(KEEP)
    mp = {t: next(names) for t, _ in cnt.most_common()}
    out = '// automatisch erzeugt von shaders.py\n'; total = 0
    for n, v in T.items():
        s = ''; last = ''
        for k, t in v:
            if k == 'pp':
                s += ('' if not s or s.endswith('\n') else '\n') + re.sub(r'[A-Za-z_]\w*', lambda m: mp.get(m.group(), m.group()), t) + '\n'; last = ''; continue
            if k == 'id': t = mp.get(t, t)
            if last and (last[-1].isalnum() or last[-1] == '_') and (t[0].isalnum() or t[0] == '_'): s += ' '
            s += t; last = t
        open(f'{B}/{n}.min.glsl', 'w').write(s); total += len(s)
        out += f'static const char sh_{n}[] = {{{",".join(str(c) for c in s.encode())},0}};\n'
    p = f'{B}/shaders.h'
    if not os.path.exists(p) or open(p).read() != out: open(p, 'w').write(out)
    print(f'Shader: {total} Byte minifiziert')
