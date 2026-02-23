// FROM SHADERTOY.COM: https://www.shadertoy.com/view/33GBzG
//
// ShaderToy -> SFML fragment shader
// - SFML's shader tutorial uses the legacy built-ins (gl_FragCoord, gl_Color, gl_FragColor)
//   and expects you to set the sampler uniform to sf::Shader::CurrentTexture.
// - iChannel0 is the rendered (background + logo) scene.

// altunenes, 2026 MIT Licence. src paper:
// Diffeomorphic Scrambling:
// Stojanoski, B., & Cusack, R. (2014). 
// Time to wave good-bye to phase scrambling: 
// Creating controlled scrambled images using diffeomorphic transformations. 
// Journal of Vision, 14(12):6, 1–16. doi:10.1167/14.12.6
// N: DCT components, D: Max distortion

// N: DCT components, D: Max distortion
const int   N = 6;
const float D = 0.006;

uniform sampler2D iChannel0;
uniform vec2      iResolution;
uniform float     iTime;

// Simple 2D -> 4D hash.
vec4 hash4(vec2 c, float s)
{
    // Matches: fract(sin(c.xyxy * vec4(...) + c.yxyx * vec4(...) + s) * 4e4)
    vec4 v = c.xyxy * vec4(13.0, 78.0, 39.0, 11.0) +
             c.yxyx * vec4(73.0, 52.0, 27.0, 83.0) +
             vec4(s);
    return fract(sin(v) * 40000.0);
}

void mainImage(out vec4 O, vec2 fragCoord)
{
    // ShaderToy convention: fragCoord is in pixels, origin bottom-left.
    vec2 U = fragCoord / iResolution.xy;

    vec2 o = vec2(0.0);

    for (int xi = 1; xi <= N; ++xi)
    for (int yi = 1; yi <= N; ++yi)
    {
        vec2 c = vec2(float(xi), float(yi));

        // p: phases (hash(0)) + time drift (hash(1))
        vec4 p = hash4(c, 0.0) * 6.28318530718 +
                 (iTime * 0.5) * (hash4(c, 1.0) - 0.5) * 5.0;

        vec2 f = c * U * 6.28318530718;

        // o += hash(2).xy * 2π * cos(f.x + p.xz) * cos(f.y + p.yw);
        vec2 termX = cos(vec2(f.x) + p.xz);
        vec2 termY = cos(vec2(f.y) + p.yw);

        o += hash4(c, 2.0).xy * 6.28318530718 * termX * termY;
    }

    vec2 uv = U + o * D / float(N * N);

    // Sample the scene.
    O = texture2D(iChannel0, uv);
}

void main()
{
    vec4 col;
    mainImage(col, gl_FragCoord.xy);

    // Multiply by SFML's per-vertex color so we can fade with sprite.setColor(alpha).
    gl_FragColor = col * gl_Color;
}
