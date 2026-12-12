#pragma once
#include <cmath>

// Nosso próprio Vec3 (substitui o glm::vec3)
struct Vec3 {
    float x, y, z;
    
    // Construtores
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float v) : x(v), y(v), z(v) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    // Operadores básicos
    Vec3 operator+(const Vec3& v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x - v.x, y - v.y, z - v.z); }
        
    // Operador de negação (inverte o vetor)
    Vec3 operator-() const { return Vec3(-x, -y, -z); }

    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    // Multiplicação componente por componente (usada para cores)
    Vec3 operator*(const Vec3& v) const { return Vec3(x * v.x, y * v.y, z * v.z); }
    Vec3 operator/(float s) const { return Vec3(x / s, y / s, z / s); }
    
    // Operações acumuladas (+=, -=, *=)
    Vec3& operator+=(const Vec3& v) { x += v.x; y += v.y; z += v.z; return *this; }
    Vec3& operator-=(const Vec3& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
};

// Produto escalar (dot)
inline float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Comprimento do vetor (length)
inline float length(const Vec3& v) {
    return std::sqrt(dot(v, v));
}

// Normalização (transforma o vetor em unitário)
inline Vec3 normalize(const Vec3& v) {
    float len = length(v);
    if (len > 1e-8f) {
        return v / len;
    }
    return Vec3(0, 0, 0); // Evita divisão por zero
}

// Produto vetorial (cross) - Vamos precisar para as normais e para o eixo de rotação
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

// Matriz 4x4 (column-major, igual ao OpenGL/GLM)
struct Mat4 {
    float m[4][4]; // m[coluna][linha]

    // Construtor padrão (matriz identidade)
    Mat4() {
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                m[i][j] = (i == j) ? 1.0f : 0.0f;
    }

    // Acessar elemento [coluna][linha]
    float& operator()(int col, int lin) { return m[col][lin]; }
    const float& operator()(int col, int lin) const { return m[col][lin]; }
};

inline Vec3 transformPoint(const Mat4& mat, const Vec3& v) {
    float x = mat.m[0][0] * v.x + mat.m[1][0] * v.y
            + mat.m[2][0] * v.z + mat.m[3][0];

    float y = mat.m[0][1] * v.x + mat.m[1][1] * v.y
            + mat.m[2][1] * v.z + mat.m[3][1];

    float z = mat.m[0][2] * v.x + mat.m[1][2] * v.y
            + mat.m[2][2] * v.z + mat.m[3][2];

    return Vec3(x, y, z);
}

inline Vec3 transformDirection(const Mat4& mat, const Vec3& v) {
    float x = mat.m[0][0] * v.x + mat.m[1][0] * v.y
            + mat.m[2][0] * v.z;

    float y = mat.m[0][1] * v.x + mat.m[1][1] * v.y
            + mat.m[2][1] * v.z;

    float z = mat.m[0][2] * v.x + mat.m[1][2] * v.y
            + mat.m[2][2] * v.z;

    return Vec3(x, y, z);
}

// Multiplicação de Matriz 4x4
inline Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 res;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            res.m[i][j] = 0;
            for (int k = 0; k < 4; ++k) {
                res.m[i][j] += a.m[k][j] * b.m[i][k];
            }
        }
    }
    return res;
}

// Multiplicação de Matriz por Vetor (para transformar pontos)
inline Vec3 operator*(const Mat4& mat, const Vec3& v) {
    // O Vec3 é tratado como (x, y, z, 1) para translação
    float x = mat.m[0][0] * v.x + mat.m[1][0] * v.y + mat.m[2][0] * v.z + mat.m[3][0];
    float y = mat.m[0][1] * v.x + mat.m[1][1] * v.y + mat.m[2][1] * v.z + mat.m[3][1];
    float z = mat.m[0][2] * v.x + mat.m[1][2] * v.y + mat.m[2][2] * v.z + mat.m[3][2];
    //float w = mat.m[0][3] * v.x + mat.m[1][3] * v.y + mat.m[2][3] * v.z + mat.m[3][3];
    
    /*
    // Evita divisão por zero (normalização de coordenadas homogêneas)
    if (w != 0.0f) {
        x /= w; y /= w; z /= w;
    }
    */
    return Vec3(x, y, z);
}

// --- MATRIZ DE TRANSLAÇÃO ---
inline Mat4 my_translate(float tx, float ty, float tz) {
    Mat4 res; // Começa como identidade
    res.m[3][0] = tx;
    res.m[3][1] = ty;
    res.m[3][2] = tz;
    return res;
}

// --- MATRIZ DE ESCALA ---
inline Mat4 my_scale(float sx, float sy, float sz) {
    Mat4 res; // Começa como identidade
    res.m[0][0] = sx;
    res.m[1][1] = sy;
    res.m[1][2] = sz;
    return res;
}

// --- MATRIZ DE ROTAÇÃO EM EIXO ARBITRÁRIO ---
// Usa a fórmula de Rodrigues para rotação em torno de um eixo qualquer
inline Mat4 my_rotate(float angle, float ax, float ay, float az) {
    // Normaliza o eixo (garante que ele tenha tamanho 1)
    float len = std::sqrt(ax*ax + ay*ay + az*az);
    if (len > 1e-8f) { ax /= len; ay /= len; az /= len; }

    float c = std::cos(angle);
    float s = std::sin(angle);
    float t = 1.0f - c;

    Mat4 res;
    res.m[0][0] = t*ax*ax + c;
    res.m[1][0] = t*ax*ay - s*az;
    res.m[2][0] = t*ax*az + s*ay;
    
    res.m[0][1] = t*ax*ay + s*az;
    res.m[1][1] = t*ay*ay + c;
    res.m[2][1] = t*ay*az - s*ax;
    
    res.m[0][2] = t*ax*az - s*ay;
    res.m[1][2] = t*ay*az + s*ax;
    res.m[2][2] = t*az*az + c;

    return res;
}

// --- MATRIZ DE CISALHAMENTO ---
// kxy: puxa X com base em Y, etc.
inline Mat4 my_shear(float kxy, float kxz, float kyx, float kyz, float kzx, float kzy) {
    Mat4 res;
    res.m[0][1] = kxy; // X depende de Y
    res.m[0][2] = kxz; // X depende de Z
    res.m[1][0] = kyx; // Y depende de X
    res.m[1][2] = kyz; // Y depende de Z
    res.m[2][0] = kzx; // Z depende de X
    res.m[2][1] = kzy; // Z depende de Y
    return res;
}

// --- TRANSPOSTA DE UMA MATRIZ 4X4 ---
inline Mat4 my_transpose(const Mat4& mat) {
    Mat4 res;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            res.m[i][j] = mat.m[j][i];
    return res;
}

// --- INVERSA DE UMA MATRIZ 4X4 ---
// Baseada no algoritmo clássico de inversão de matrizes (cofatores)
inline Mat4 my_inverse(const Mat4& mat) {
    const float* m = &mat.m[0][0];
    Mat4 inv;
    float* invOut = &inv.m[0][0];

    invOut[0] = m[5]  * m[10] * m[15] - m[5]  * m[11] * m[14] - m[9]  * m[6]  * m[15] + m[9]  * m[7]  * m[14] + m[13] * m[6]  * m[11] - m[13] * m[7]  * m[10];
    invOut[4] = -m[4]  * m[10] * m[15] + m[4]  * m[11] * m[14] + m[8]  * m[6]  * m[15] - m[8]  * m[7]  * m[14] - m[12] * m[6]  * m[11] + m[12] * m[7]  * m[10];
    invOut[8] = m[4]  * m[9]  * m[15] - m[4]  * m[11] * m[13] - m[8]  * m[5]  * m[15] + m[8]  * m[7]  * m[13] + m[12] * m[5]  * m[11] - m[12] * m[7]  * m[9];
    invOut[12] = -m[4]  * m[9]  * m[14] + m[4]  * m[10] * m[13] + m[8]  * m[5]  * m[14] - m[8]  * m[6]  * m[13] - m[12] * m[5]  * m[10] + m[12] * m[6]  * m[9];
    invOut[1] = -m[1]  * m[10] * m[15] + m[1]  * m[11] * m[14] + m[9]  * m[2]  * m[15] - m[9]  * m[3]  * m[14] - m[13] * m[2]  * m[11] + m[13] * m[3]  * m[10];
    invOut[5] = m[0]  * m[10] * m[15] - m[0]  * m[11] * m[14] - m[8]  * m[2]  * m[15] + m[8]  * m[3]  * m[14] + m[12] * m[2]  * m[11] - m[12] * m[3]  * m[10];
    invOut[9] = -m[0]  * m[9]  * m[15] + m[0]  * m[11] * m[13] + m[8]  * m[1]  * m[15] - m[8]  * m[3]  * m[13] - m[12] * m[1]  * m[11] + m[12] * m[3]  * m[9];
    invOut[13] = m[0]  * m[9]  * m[14] - m[0]  * m[10] * m[13] - m[8]  * m[1]  * m[14] + m[8]  * m[2]  * m[13] + m[12] * m[1]  * m[10] - m[12] * m[2]  * m[9];
    invOut[2] = m[1]  * m[6]  * m[15] - m[1]  * m[7]  * m[14] - m[5]  * m[2]  * m[15] + m[5]  * m[3]  * m[14] + m[13] * m[2]  * m[7]  - m[13] * m[3]  * m[6];
    invOut[6] = -m[0]  * m[6]  * m[15] + m[0]  * m[7]  * m[14] + m[4]  * m[2]  * m[15] - m[4]  * m[3]  * m[14] - m[12] * m[2]  * m[7]  + m[12] * m[3]  * m[6];
    invOut[10] = m[0]  * m[5]  * m[15] - m[0]  * m[7]  * m[13] - m[4]  * m[1]  * m[15] + m[4]  * m[3]  * m[13] + m[12] * m[1]  * m[7]  - m[12] * m[3]  * m[5];
    invOut[14] = -m[0]  * m[5]  * m[14] + m[0]  * m[6]  * m[13] + m[4]  * m[1]  * m[14] - m[4]  * m[2]  * m[13] - m[12] * m[1]  * m[6]  + m[12] * m[2]  * m[5];
    invOut[3] = -m[1]  * m[6]  * m[11] + m[1]  * m[7]  * m[10] + m[5]  * m[2]  * m[11] - m[5]  * m[3]  * m[10] - m[9]  * m[2]  * m[7]  + m[9]  * m[3]  * m[6];
    invOut[7] = m[0]  * m[6]  * m[11] - m[0]  * m[7]  * m[10] - m[4]  * m[2]  * m[11] + m[4]  * m[3]  * m[10] + m[8]  * m[2]  * m[7]  - m[8]  * m[3]  * m[6];
    invOut[11] = -m[0]  * m[5]  * m[11] + m[0]  * m[7]  * m[9]  + m[4]  * m[1]  * m[11] - m[4]  * m[3]  * m[9]  - m[8]  * m[1]  * m[7]  + m[8]  * m[3]  * m[5];
    invOut[15] = m[0]  * m[5]  * m[10] - m[0]  * m[6]  * m[9]  - m[4]  * m[1]  * m[10] + m[4]  * m[2]  * m[9]  + m[8]  * m[1]  * m[6]  - m[8]  * m[2]  * m[5];

    float det = m[0] * invOut[0] + m[1] * invOut[4] + m[2] * invOut[8] + m[3] * invOut[12];
    if (det == 0) return Mat4(); // Retorna identidade se não for invertível
    det = 1.0f / det;

    for (int i = 0; i < 16; i++)
        invOut[i] = invOut[i] * det;

    return inv;
}

// Adicione no my_math.h
inline float radians(float degrees) {
    return degrees * 3.14159265f / 180.0f;
}

// Reflexão de um vetor em relação a uma normal
// I = vetor incidente, N = normal
inline Vec3 reflect(const Vec3& I, const Vec3& N) {
    return I - N * (2.0f * dot(I, N));
}