#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#define STB_IMAGE_IMPLEMENTATION      // put stb_image's code in this file (do this in exactly one .cpp)
#include "stb_image.h"
using namespace glm;
using std::vector;

double r_s = 1.0; // Schwarschild radius
double acc_r_in = 3*r_s;
double acc_r_out = 12*r_s;
// dvec3 acc_color = dvec3(1, 0.6, 0.2);

double phi_step_size = 1e-2;
double fov = radians(30.0);


struct Camera {
    dvec3 pos, forward, right, up;

    Camera(double x, double y, double z) {
        pos = dvec3(x,y,z);
        forward = - normalize(pos);
        right = normalize( cross(forward, dvec3(0,0,1)) );
        up = cross(right, forward);
    }
};

dvec2 map_to_camera(int i, int j, int w, int h) {
    double s =  2.0/w * tan(fov/2.0) * (i + 0.5 - w/2.0);
    double t = -2.0/w * tan(fov/2.0) * (j + 0.5 - h/2.0);
    return dvec2(s,t);
}


// double du_dphi(double u, double v) {
//     return v;
// }
// 
// double dv_dphi(double u, double v) {
//     return -u + 1.5 * r_s * u * u;
// }
// 
// 
// struct Ray {
//     double u, v, u0, phi, u_init;     // computing coordinates (v = du/dphi)
//     int result_flag = 0;
//     dvec3 e1, e2, pos, prev_pos;
//     double phi_cross, u_c, b;
// 
//     Ray(dvec3 pos_, dvec3 dir) {
//         phi = 0;
//         pos = pos_;
//         u = 1/length(pos);
//         u_init = u;
//         v = -sqrt(1 - r_s*u)*u * dot(pos,dir) / length(cross(pos,dir));
// 
//         b = length(cross(pos, dir)) / sqrt(1 - r_s*u);
//         e1 = normalize(pos);
//         e2 = normalize( dir - dot(e1,dir)*e1 );
// 
//         phi_cross = atan2(-e1.z, e2.z);
//         if (phi_cross < 0) phi_cross += M_PI;
//     }
// 
//     dvec3 get_pos(double u, double phi) {
//         return (1/u) * (cos(phi)*e1 + sin(phi)*e2);
//     }
// 
//     void step(double dphi) {
//         double k1[2], k2[2], k3[2], k4[2];
// 
//         k1[0] = du_dphi(u, v);
//         k1[1] = dv_dphi(u, v);
// 
//         k2[0] = du_dphi(u + dphi*k1[0]/2, v + dphi*k1[1]/2);
//         k2[1] = dv_dphi(u + dphi*k1[0]/2, v + dphi*k1[1]/2);
// 
//         k3[0] = du_dphi(u + dphi*k2[0]/2, v + dphi*k2[1]/2);
//         k3[1] = dv_dphi(u + dphi*k2[0]/2, v + dphi*k2[1]/2);
// 
//         k4[0] = du_dphi(u + dphi*k3[0], v + dphi*k3[1]);
//         k4[1] = dv_dphi(u + dphi*k3[0], v + dphi*k3[1]);
// 
//         u0 = u;
//         u   += dphi*(k1[0] + 2*k2[0] + 2*k3[0] + k4[0])/6;
//         v   += dphi*(k1[1] + 2*k2[1] + 2*k3[1] + k4[1])/6;
//         phi += dphi;
//         if (u > 1/r_s) result_flag = 1; // ray entered black hole
//         if (phi - dphi < phi_cross && phi_cross <= phi) {
//             u_c = u0 + (u - u0) * (phi_cross - (phi-dphi))/dphi;
//             if (acc_r_in < 1/u_c && 1/u_c < acc_r_out) {
//                 result_flag = 2;  // ray hit accretion disk
//             } else {
//                 phi_cross += M_PI;
//             }
//         }
//     }
// 
//     int trace(int step_limit=100'000) {
//         int n = 0;
//         while (result_flag == 0 && !(v < 0 && u < u_init) && n < step_limit) {
//             step(phi_step_size);
//             n++;
//         }
//         return result_flag;
//     }
// };
// 
// double acc_brightness(double r) {
//     double x = acc_r_in / r;
// 
//     double brightness = pow(7.0, 7) / pow(6.0, 6)
//                       * pow(x, 3)
//                       * (1.0 - sqrt(x));
//     return brightness;
// }
// 
// void render(const Camera& cam, int w, int h, vector<unsigned char>& img) {
//         for (int j = 0; j < h; ++j) {  // rows, top to bottom
//         for (int i = 0; i < w; ++i) {  // columns, left to right
//             dvec2 st = map_to_camera(i,j,w,h);
//             dvec3 dir = normalize(cam.forward + st.x*cam.right + st.y*cam.up);
//             Ray ray(cam.pos, dir);
// 
//             unsigned char cr, cg, cb;
//             int result = ray.trace();
//             if (result == 1) {  // ray captured
//                 cr=0;  cg=0;  cb=0;
//             }
//             else if (result == 0){  // ray escaped
//                 // double phi_infty = ray.phi + atan2(ray.u,-ray.v);
//                 // dvec3 dir_out = cos(phi_infty)*ray.e1 + sin(phi_infty)*ray.e2;
//                 // double th = acos(dir_out.z);
//                 // double ph = atan2(dir_out.y, dir_out.x);
//                 // int cell = (int)floor(th / radians(10.0)) + (int)floor(ph/radians(10.0));
//                 // cr = (cell % 2 == 0) ? 150 : 80;
//                 // cg = cr;  cb = cr;
//                 cr=0; cg=0; cb=0;
//                 } else if (result == 2) {
//                     double r     = 1/ray.u_c;
//                     double Omega = sqrt(r_s / (2*r*r*r));            // Keplerian angular velocity
//                     double n_z   = cross(ray.e1, ray.e2).z;          // z-part of the ray plane's normal
//                     double g = sqrt(1 - 1.5*r_s/r)
//                              / ( sqrt(1 - r_s*ray.u_init) * (1 + Omega*ray.b*n_z) );
//                     dvec3 color = acc_color * acc_brightness(r) * pow(g, 4);
//                     cr = (unsigned char)min(255.0, 255*color.x);
//                     cg = (unsigned char)min(255.0, 255*color.y);
//                     cb = (unsigned char)min(255.0, 255*color.z);
//                 }
// 
//             int k = (j*w + i)*3;
//             img[k] = cr; img[k+1] = cg; img[k+2] = cb; // R,G,B
//         }
//     }
// }

const char* vsSrc = R"(
#version 430 core
out vec2 uv;
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    uv = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
})";

const char* fsSrc = R"(
#version 430 core
in vec2 uv;
out vec4 color;
uniform sampler2D screen_img;
void main() {
    color = texture(screen_img, vec2(uv.x, 1.0 - uv.y));
})";

const char* csSrc = R"(
#version 430 core
layout(local_size_x = 16, local_size_y = 16) in;
layout(rgba8, binding = 0) uniform writeonly image2D outImg;

uniform vec3 camPos, camForward, camRight, camUp;  // set from the CPU
uniform float tanHalfFov;

uniform float r_s, acc_r_in, acc_r_out;
uniform float dphi;
const float PI = 3.14159265;
const vec3 acc_color = vec3(1.0, 0.6, 0.2);

// --- A second body: a striped planet, fixed in space behind the hole ---
const vec3  bodyPos = vec3(-40.0, 6.0, 0.00);
const float bodyR   = 3.0;
layout(binding = 1) uniform sampler2D earthTex;   // Earth map, on texture unit 1

struct Ray {
    float u, v, u0, phi, u_init, u_c, phi_cross, b;
    vec3 e1, e2;
    vec3 hitPos;      // where the ray hit the planet
    int result;
};

Ray makeRay(vec3 pos, vec3 dir) {
    Ray r;
    r.phi = 0;
    r.u = 1/length(pos);
    r.u_init = r.u;
    r.v = -sqrt(1 - r_s*r.u)*r.u * dot(pos,dir) / length(cross(pos,dir));

    r.b = length(cross(pos, dir)) / sqrt(1 - r_s*r.u);
    r.e1 = normalize(pos);
    r.e2 = normalize( dir - dot(r.e1,dir)*r.e1 );

    r.phi_cross = mod( atan(-r.e1.z, r.e2.z), PI);
    if (r.phi_cross < 1e-4) r.phi_cross += PI;

    r.u_c = 0;
    r.u0 = r.u;
    r.u_init = r.u;
    r.result = 0;
    return r;
}

vec2 d_dphi(vec2 s) { return vec2(s.y, -s.x + 1.5*r_s*s.x*s.x); }

void rkStep(inout Ray ray) {
    // Adaptive step. dr/dphi = -v/u^2, so a step h changes r by about |v| h / u^2.
    // Limit that to 2% of r (i.e. h <= 0.02 u/|v|). This matters for nearly radial
    // rays (small b): with a fixed dphi they jump across tens of r_s in one step
    // and skip straight over the planet, which caused the ring pattern.
    float h = min(dphi, 0.02 * ray.u / (abs(ray.v) + 1e-6));

    vec2 k1, k2, k3, k4;
    vec2 coords = vec2(ray.u, ray.v);
    k1 = d_dphi(coords);
    k2 = d_dphi(coords + h/2.0 * k1);
    k3 = d_dphi(coords + h/2.0 * k2);
    k4 = d_dphi(coords + h * k3);

    ray.u0 = ray.u;
    coords += h/6.0 * (k1 + 2*k2 + 2*k3 + k4);
    ray.u = coords.x;  ray.v = coords.y;
    ray.phi += h;

    if (ray.u > 1.0/r_s) ray.result = 1;  // ray entered black hole

    // Planet: cheap test on r first; only build the 3D position when the ray
    // is within the planet's range of distances from the hole.
    float rr = 1.0/ray.u;
    float bodyDist = length(bodyPos);
    if (ray.result == 0 && abs(rr - bodyDist) < bodyR) {
        vec3 p = rr * (cos(ray.phi)*ray.e1 + sin(ray.phi)*ray.e2);
        if (length(p - bodyPos) < bodyR) {
            ray.result = 3;   // ray hit the planet
            ray.hitPos = p;
        }
    }
    if (ray.phi - h < ray.phi_cross && ray.phi_cross <= ray.phi) {
        ray.u_c = ray.u0 + (ray.u - ray.u0) * (ray.phi_cross - (ray.phi-h))/h;
        if (acc_r_in < 1/ray.u_c && 1/ray.u_c < acc_r_out) {
            ray.result = 2;  // ray hit accretion disk
        } else {
            ray.phi_cross += PI;
        }
    }
}

int trace(inout Ray ray){
    // Escape only once the ray is moving outward beyond everything it could still hit:
    // the camera, the disk, and the far side of the planet.
    float u_escape = min(min(ray.u_init, 1.0/acc_r_out), 1.0/(length(bodyPos) + bodyR));
    int n = 0;
    while (ray.result == 0 && !(ray.v < 0.0 && ray.u < u_escape) && n < 5000) {
        rkStep(ray);
        n++;
    }
    return ray.result;
}

float acc_brightness(float r) {
    float x = acc_r_in / r;

    float brightness = 17.6514   // (7^7)/(6^6)
                      * x*x*x
                      * (1.0 - sqrt(x));
    return brightness;
}

void main() {
    ivec2 px   = ivec2(gl_GlobalInvocationID.xy);   // this thread's pixel (i, j)
    ivec2 size = imageSize(outImg);
    if (px.x >= size.x || px.y >= size.y) return;    // spare threads at the edges

    float s =  2.0/size.x * tanHalfFov * (px.x + 0.5 - size.x/2.0);
    float t = -2.0/size.x * tanHalfFov * (px.y + 0.5 - size.y/2.0);

    vec3 dir = normalize(camForward + s*camRight + t*camUp);
    Ray ray = makeRay(camPos, dir);
    int result = trace(ray);

    vec3 color = vec3(0.0);            // default: black (captured or escaped)
    if (result == 2) {
        float r     = 1.0/ray.u_c;
        float Omega = sqrt(r_s / (2.0*r*r*r));
        float n_z   = cross(ray.e1, ray.e2).z;
        float g = sqrt(1.0 - 1.5*r_s/r)
                / ( sqrt(1.0 - r_s*ray.u_init) * (1.0 + Omega*ray.b*n_z) );
        color = acc_color * acc_brightness(r) * g*g*g*g;
    } else if (result == 3) {
        vec3 n = normalize(ray.hitPos - bodyPos);       // surface normal = direction from Earth's centre
        float lat = asin(clamp(n.z, -1.0, 1.0));        // latitude,  -pi/2 .. pi/2  (z = north)
        float lon = atan(n.y, n.x);                     // longitude, -pi .. pi
        // Equirectangular map: x runs -180..180 deg left to right, rows run north (top) to south
        vec2 tc = vec2(0.5 + lon / (2.0*PI), 0.5 - lat / PI);
        float shade = 0.35 + 0.65 * max(dot(n, normalize(-bodyPos)), 0.0);  // lit from the hole's direction
        color = textureLod(earthTex, tc, 0.0).rgb * shade;
    }
    
    imageStore(outImg, px, vec4(color, 1.0));
})";

GLuint compile(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(s, 1024, nullptr, log); std::cerr << log; }
    return s;
}

int main() {
    int w, h;
    w = 1366;  h = 768;

    // --- Window + OpenGL context ---
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
    if (!glfwInit()) { std::cerr << "glfwInit failed\n"; return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    GLFWwindow* win = glfwCreateWindow(w,h, "Black Hole", nullptr, nullptr);
    if (!win) { std::cerr << "Window creation failed\n"; glfwTerminate(); return 1; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { std::cerr << "glewInit failed\n"; return 1; }
    std::cout << "OpenGL " << glGetString(GL_VERSION) << "\n";

    GLuint tex;
    glGenTextures(1, &tex);                       // get a handle (a number) for a new texture
    glBindTexture(GL_TEXTURE_2D, tex);            // "the texture we're configuring is tex"
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);        // our rows are tightly packed bytes
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0,
             GL_RGBA, GL_UNSIGNED_BYTE, nullptr); // empty texture
    glBindImageTexture(0, tex, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);

    // --- Earth map: load the image file and upload it as a second texture ---
    int ew, eh, ech;
    unsigned char* earthData = stbi_load("earth.jpg", &ew, &eh, &ech, 3);   // force 3 channels (RGB)
    if (!earthData) { std::cerr << "could not load earth.jpg: " << stbi_failure_reason() << "\n"; return 1; }
    GLuint earthTex;
    glGenTextures(1, &earthTex);
    glBindTexture(GL_TEXTURE_2D, earthTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);         // longitude wraps around
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);  // latitude doesn't
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, ew, eh, 0, GL_RGB, GL_UNSIGNED_BYTE, earthData);
    stbi_image_free(earthData);      // the GPU has its own copy now

    GLuint prog = glCreateProgram();
    glAttachShader(prog, compile(GL_VERTEX_SHADER, vsSrc));
    glAttachShader(prog, compile(GL_FRAGMENT_SHADER, fsSrc));
    glLinkProgram(prog);

    GLuint compProg = glCreateProgram();
    glAttachShader(compProg, compile(GL_COMPUTE_SHADER, csSrc));
    glLinkProgram(compProg);

    GLuint vao;
    glGenVertexArrays(1, &vao);   // required by core OpenGL even though we have no vertex data

    // --- Camera state: distance, azimuth (around z), elevation (above the disk) ---
    double camR = 50.0, camAz = 0.0, camEl = radians(0.0);
    bool dirty = true;            // true = camera changed, image must be recomputed

    double lastT = glfwGetTime();
    double t0 = lastT;            // for the ms/render printout
    int renders = 0;

    while (!glfwWindowShouldClose(win)) {
        // --- Keyboard input (polled every loop) ---
        double now = glfwGetTime();
        double dt  = now - lastT;          // seconds since the last loop
        lastT = now;

        double rot = 0.5 * dt;             // 1 radian per second
        if (glfwGetKey(win, GLFW_KEY_LEFT)  == GLFW_PRESS) { camAz -= rot; dirty = true; }
        if (glfwGetKey(win, GLFW_KEY_RIGHT) == GLFW_PRESS) { camAz += rot; dirty = true; }
        if (glfwGetKey(win, GLFW_KEY_UP)    == GLFW_PRESS) { camEl += rot; dirty = true; }
        if (glfwGetKey(win, GLFW_KEY_DOWN)  == GLFW_PRESS) { camEl -= rot; dirty = true; }
        if (glfwGetKey(win, GLFW_KEY_W)     == GLFW_PRESS) { camR *= pow(0.5, dt); dirty = true; }  // zoom in
        if (glfwGetKey(win, GLFW_KEY_O)     == GLFW_PRESS) { camR *= pow(2.0, dt); dirty = true; }  // zoom out
        if (glfwGetKey(win, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(win, true);

        camEl = clamp(camEl, radians(-89.0), radians(89.0));   // avoid the poles
        camR  = clamp(camR, 3.0, 500.0);

        // --- Recompute the image only when the camera changed ---
        if (dirty) {
            Camera cam(camR*cos(camEl)*cos(camAz),
                       camR*cos(camEl)*sin(camAz),
                       camR*sin(camEl));

            glUseProgram(compProg);
            glUniform3f(glGetUniformLocation(compProg, "camPos"),     cam.pos.x, cam.pos.y, cam.pos.z);
            glUniform3f(glGetUniformLocation(compProg, "camForward"), cam.forward.x, cam.forward.y, cam.forward.z);
            glUniform3f(glGetUniformLocation(compProg, "camRight"),   cam.right.x, cam.right.y, cam.right.z);
            glUniform3f(glGetUniformLocation(compProg, "camUp"),      cam.up.x, cam.up.y, cam.up.z);
            glUniform1f(glGetUniformLocation(compProg, "tanHalfFov"), tan(fov/2));
            glUniform1f(glGetUniformLocation(compProg, "r_s"), r_s);
            glUniform1f(glGetUniformLocation(compProg, "acc_r_in"), acc_r_in);
            glUniform1f(glGetUniformLocation(compProg, "acc_r_out"), acc_r_out);
            glUniform1f(glGetUniformLocation(compProg, "dphi"), phi_step_size);

            glActiveTexture(GL_TEXTURE1);              // Earth map on unit 1 (shader: binding = 1)
            glBindTexture(GL_TEXTURE_2D, earthTex);
            glActiveTexture(GL_TEXTURE0);              // back to unit 0 for the screen texture

            glDispatchCompute((w + 15) / 16, (h + 15) / 16, 1);   // number of 16x16 groups
            glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);

            dirty = false;
            renders++;
        }

        // --- Draw the texture every loop (cheap); swap waits for vsync ---
        glClearColor(0.2, 0.0, 0.3, 1.0);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(prog);
        glBindTexture(GL_TEXTURE_2D, tex);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);   // draw one triangle covering the window
        glfwSwapBuffers(win);

        // --- Report how long each ray-traced frame takes (while moving) ---
        double t = glfwGetTime();
        if (t - t0 >= 1.0) {
            if (renders > 0) std::cout << 1000.0 * (t - t0) / renders << " ms/render\n";
            renders = 0;  t0 = t;
        }
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
