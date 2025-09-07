#version 330 core

/////////////// K.jpg's Re-oriented 8-Point BCC Noise (OpenSimplex2S) ////////////////
////////////////////// Output: vec4(dF/dx, dF/dy, dF/dz, value) //////////////////////

// Borrowed from Stefan Gustavson's noise code
vec4 permute(vec4 t) {
    return t * (t * 34.0 + 133.0);
}

// Gradient set is a normalized expanded rhombic dodecahedron
vec3 grad(float hash) {
    
    // Random vertex of a cube, +/- 1 each
    vec3 cube = mod(floor(hash / vec3(1.0, 2.0, 4.0)), 2.0) * 2.0 - 1.0;
    
    // Random edge of the three edges connected to that vertex
    // Also a cuboctahedral vertex
    // And corresponds to the face of its dual, the rhombic dodecahedron
    vec3 cuboct = cube;
    cuboct[int(hash / 16.0)] = 0.0;
    
    // In a funky way, pick one of the four points on the rhombic face
    float type = mod(floor(hash / 8.0), 2.0);
    vec3 rhomb = (1.0 - type) * cube + type * (cuboct + cross(cube, cuboct));
    
    // Expand it so that the new edges are the same length
    // as the existing ones
    vec3 grad = cuboct * 1.22474487139 + rhomb;
    
    // To make all gradients the same length, we only need to shorten the
    // second type of vector. We also put in the whole noise scale constant.
    // The compiler should reduce it into the existing floats. I think.
    grad *= (1.0 - 0.042942436724648037 * type) * 3.5946317686139184;
    
    return grad;
}

// BCC lattice split up into 2 cube lattices
vec4 openSimplex2SDerivativesPart(vec3 X) {
    vec3 b = floor(X);
    vec4 i4 = vec4(X - b, 2.5);
    
    // Pick between each pair of oppposite corners in the cube.
    vec3 v1 = b + floor(dot(i4, vec4(.25)));
    vec3 v2 = b + vec3(1, 0, 0) + vec3(-1, 1, 1) * floor(dot(i4, vec4(-.25, .25, .25, .35)));
    vec3 v3 = b + vec3(0, 1, 0) + vec3(1, -1, 1) * floor(dot(i4, vec4(.25, -.25, .25, .35)));
    vec3 v4 = b + vec3(0, 0, 1) + vec3(1, 1, -1) * floor(dot(i4, vec4(.25, .25, -.25, .35)));
    
    // Gradient hashes for the four vertices in this half-lattice.
    vec4 hashes = permute(mod(vec4(v1.x, v2.x, v3.x, v4.x), 289.0));
    hashes = permute(mod(hashes + vec4(v1.y, v2.y, v3.y, v4.y), 289.0));
    hashes = mod(permute(mod(hashes + vec4(v1.z, v2.z, v3.z, v4.z), 289.0)), 48.0);
    
    // Gradient extrapolations & kernel function
    vec3 d1 = X - v1; vec3 d2 = X - v2; vec3 d3 = X - v3; vec3 d4 = X - v4;
    vec4 a = max(0.75 - vec4(dot(d1, d1), dot(d2, d2), dot(d3, d3), dot(d4, d4)), 0.0);
    vec4 aa = a * a; vec4 aaaa = aa * aa;
    vec3 g1 = grad(hashes.x); vec3 g2 = grad(hashes.y);
    vec3 g3 = grad(hashes.z); vec3 g4 = grad(hashes.w);
    vec4 extrapolations = vec4(dot(d1, g1), dot(d2, g2), dot(d3, g3), dot(d4, g4));
    
    // Derivatives of the noise
    vec3 derivative = -8.0 * mat4x3(d1, d2, d3, d4) * (aa * a * extrapolations)
        + mat4x3(g1, g2, g3, g4) * aaaa;
    
    // Return it all as a vec4
    return vec4(derivative, dot(aaaa, extrapolations));
}

// Use this if you don't want Z to look different from X and Y
vec4 openSimplex2SDerivatives_Conventional(vec3 X) {
    X = dot(X, vec3(2.0/3.0)) - X;
    
    vec4 result = openSimplex2SDerivativesPart(X) + openSimplex2SDerivativesPart(X + 144.5);
    
    return vec4(dot(result.xyz, vec3(2.0/3.0)) - result.xyz, result.w);
}

// Use this if you want to show X and Y in a plane, then use Z for time, vertical, etc.
vec4 openSimplex2SDerivatives_ImproveXY(vec3 X) {
    
    // Not a skew transform.
    mat3 orthonormalMap = mat3(
        0.788675134594813, -0.211324865405187, -0.577350269189626,
        -0.211324865405187, 0.788675134594813, -0.577350269189626,
        0.577350269189626, 0.577350269189626, 0.577350269189626);
    
    X = orthonormalMap * X;
    vec4 result = openSimplex2SDerivativesPart(X) + openSimplex2SDerivativesPart(X + 144.5);
    
    return vec4(result.xyz * orthonormalMap, result.w);
}

//////////////////////////////// End noise code ////////////////////////////////

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 texPos;
out float n;
out float diff;
out vec2 texCoord;
        
uniform float radius;
uniform mat4 roM;
uniform float seed;

vec3 getNormal(vec3 pos) {
    float epsilon = 0.00001;

    vec3 t1 = normalize(cross(aPos, vec3(0.0, 1.0, 0.0)));
    if (length(t1) < 0.01) {
        t1 = normalize(cross(aPos, vec3(1.0, 0.0, 0.0)));
    }

    vec3 t2 = normalize(cross(aPos, t1));

    vec3 nearby1 = normalize(pos + t1 * epsilon);
    vec3 nearby2 = normalize(pos + t2 * epsilon);

    nearby1 *= radius + openSimplex2SDerivatives_ImproveXY(nearby1 * 2.0 + vec3(seed)).w;
    nearby2 *= radius + openSimplex2SDerivatives_ImproveXY(nearby2 * 2.0 + vec3(seed)).w;
    vec3 noiseCurr = aPos * (radius + openSimplex2SDerivatives_ImproveXY(pos * 2.0).w);

    nearby1 = nearby1 - noiseCurr;
    nearby2 = nearby2 - noiseCurr;

    return normalize(cross(nearby1, nearby2));
}

void main()
{
    n = openSimplex2SDerivatives_ImproveXY(aPos * 2.0 + vec3(seed)).w;
    n = sign(n) * pow(abs(n), 0.8);

    if (n > 0.7) {
        n = pow(n, 0.01);
    }

    if (n < -0.1) {
        n = -0.1;
    }

    float theta = acos(aPos.y / sqrt(aPos.x*aPos.x + aPos.y*aPos.y + aPos.z*aPos.z));
    float phi = atan(aPos.z, aPos.x);

    vec3 rotatedBack = mat3(roM) * aPos;
    float yNorm = rotatedBack.y / length(rotatedBack);
    float latitudeFactor = 1.0 - smoothstep(0.9, 1.0, abs(yNorm));


    vec3 nPos = vec3((radius+n/10 * latitudeFactor) * sin(theta) * cos(phi), (radius+n/10 * latitudeFactor) * cos(theta), (radius+n/10 * latitudeFactor) * sin(theta) * sin(phi)); 

    vec3 rotatedPos = mat3(roM) * nPos;
    gl_Position = vec4(rotatedPos, 1.0);
    vec3 normal = getNormal(aPos);
    mat3 normalMatrix = mat3(roM);
    normal = normalMatrix * normal;
    vec3 sToL = normalize(vec3(0,0,-2) - rotatedPos);

    diff = max(dot(normalize(rotatedPos), sToL), 0.0);

    texCoord = texPos;
}