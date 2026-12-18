// Compare the unmasked PSP alpha tests on an actual offscreen GLES2 surface.
// Each row selects one reference byte. Each column samples one alpha byte.
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "failed: %s\n", #x); exit(1); } } while (0)

static GLuint compile(GLenum stage, const char *source) {
    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "%s\n", log);
        exit(1);
    }
    return shader;
}

static int passes(int op, int a, int ref) {
    switch (op) {
    case 2: return a == ref;
    case 3: return a != ref;
    case 4: return a < ref;
    case 5: return a <= ref;
    case 6: return a > ref;
    case 7: return a >= ref;
    default: abort();
    }
}

int main(void) {
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    CHECK(eglInitialize(display, NULL, NULL));
    EGLConfig config;
    EGLint count;
    EGLint attrs[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE,
        EGL_OPENGL_ES2_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE };
    CHECK(eglChooseConfig(display, attrs, &config, 1, &count) && count);
    EGLint size[] = { EGL_WIDTH, 256, EGL_HEIGHT, 256, EGL_NONE };
    EGLint version[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    EGLSurface surface = eglCreatePbufferSurface(display, config, size);
    CHECK(surface != EGL_NO_SURFACE);
    EGLContext ctx = eglCreateContext(display, config, EGL_NO_CONTEXT, version);
    CHECK(ctx != EGL_NO_CONTEXT && eglMakeCurrent(display, surface, surface, ctx));
    printf("Renderer %s, %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
    CHECK(strstr((const char *)glGetString(GL_RENDERER), "Mali400"));
    const char *extensions = (const char *)glGetString(GL_EXTENSIONS);
    printf("EXT_disjoint_timer_query %d\n", !!strstr(extensions, "GL_EXT_disjoint_timer_query "));
    GLuint tex[2];
    glGenTextures(2, tex);
    for (int i = 0; i < 2; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, tex[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    }
    uint8_t alpha[256];
    for (int i = 0; i < 256; ++i) alpha[i] = i;
    glActiveTexture(GL_TEXTURE0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 256, 1, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha);
    const GLfloat pos[] = {-1, -1, 3, -1, -1, 3};
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, pos);
    glEnableVertexAttribArray(0);
    glDisable(GL_DITHER);
    glViewport(0, 0, 256, 256);
    GLuint vs = compile(GL_VERTEX_SHADER, "attribute vec2 p;void main(){gl_Position=vec4(p,0.,1.);}");
    const char *fail[] = {NULL, NULL, "!=", "==", ">=", ">", "<=", "<"};
    static uint8_t lut[256][256], result[256][256][4];
    int bad = 0;
    for (int op = 2; op <= 7; ++op) {
        for (int y = 0; y < 256; ++y)
            for (int x = 0; x < 256; ++x)
                lut[y][x] = passes(op, x, y) ? 255 : 0;
        glActiveTexture(GL_TEXTURE1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 256, 256, 0, GL_ALPHA, GL_UNSIGNED_BYTE, lut);
        char src[1024];
        snprintf(src, sizeof(src),
            "precision lowp float; uniform sampler2D tex, testtex; void main(){"
            "vec2 uv=gl_FragCoord.xy/256.0; float a=texture2D(tex,uv).a;"
            "float t=a*0.996094+0.001953;"
            "float old=texture2D(testtex,vec2(t,uv.y)).a;"
            "float b=clamp(floor(t*256.0),0.0,255.0);"
            "float v=(b %s floor(gl_FragCoord.y))?0.0:1.0;"
            "gl_FragColor=vec4(old,v,0.0,1.0);}", fail[op]);
        GLuint fs = compile(GL_FRAGMENT_SHADER, src);
        GLuint program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glBindAttribLocation(program, 0, "p");
        glLinkProgram(program);
        GLint ok;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        CHECK(ok);
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "tex"), 0);
        glUniform1i(glGetUniformLocation(program, "testtex"), 1);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glReadPixels(0, 0, 256, 256, GL_RGBA, GL_UNSIGNED_BYTE, result);
        CHECK(glGetError() == GL_NO_ERROR);
        for (int y = 0; y < 256; ++y)
            for (int x = 0; x < 256; ++x)
                bad += result[y][x][0] != lut[y][x] || result[y][x][1] != lut[y][x];
        glDeleteProgram(program);
        glDeleteShader(fs);
    }
    printf("393216 comparisons, %d failures\n", bad);
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(display, ctx);
    eglDestroySurface(display, surface);
    eglTerminate(display);
    return bad != 0;
}
