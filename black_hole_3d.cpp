#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
using namespace glm;
using std::vector;

double r_s = 1.0; // Schwarschild radius
double acc_r_in = 3*r_s;
double acc_r_out = 12*r_s;
dvec3 acc_color = dvec3(1, 0.6, 0.2);

double phi_step_size = 1e-2;
double fov = radians(30.0);

double du_dphi(double u, double v) {
    return v;
}

double dv_dphi(double u, double v) {
    return -u + 1.5 * r_s * u * u;
}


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

struct Ray {
    double u, v, u0, phi, u_init;     // computing coordinates (v = du/dphi)
    int result_flag = 0;
    dvec3 e1, e2, pos, prev_pos;
    double phi_cross, u_c, b;

    Ray(dvec3 pos_, dvec3 dir) {
        phi = 0;
        pos = pos_;
        u = 1/length(pos);
        u_init = u;
        v = -sqrt(1 - r_s*u)*u * dot(pos,dir) / length(cross(pos,dir));

        b = length(cross(pos, dir)) / sqrt(1 - r_s*u);
        e1 = normalize(pos);
        e2 = normalize( dir - dot(e1,dir)*e1 );

        phi_cross = atan2(-e1.z, e2.z);
        if (phi_cross < 0) phi_cross += M_PI;
    }

    dvec3 get_pos(double u, double phi) {
        return (1/u) * (cos(phi)*e1 + sin(phi)*e2);
    }

    void step(double dphi) {
        double k1[2], k2[2], k3[2], k4[2];

        k1[0] = du_dphi(u, v);
        k1[1] = dv_dphi(u, v);

        k2[0] = du_dphi(u + dphi*k1[0]/2, v + dphi*k1[1]/2);
        k2[1] = dv_dphi(u + dphi*k1[0]/2, v + dphi*k1[1]/2);

        k3[0] = du_dphi(u + dphi*k2[0]/2, v + dphi*k2[1]/2);
        k3[1] = dv_dphi(u + dphi*k2[0]/2, v + dphi*k2[1]/2);

        k4[0] = du_dphi(u + dphi*k3[0], v + dphi*k3[1]);
        k4[1] = dv_dphi(u + dphi*k3[0], v + dphi*k3[1]);

        u0 = u;
        u   += dphi*(k1[0] + 2*k2[0] + 2*k3[0] + k4[0])/6;
        v   += dphi*(k1[1] + 2*k2[1] + 2*k3[1] + k4[1])/6;
        phi += dphi;
        if (u > 1/r_s) result_flag = 1; // ray entered black hole
        if (phi - dphi < phi_cross && phi_cross <= phi) {
            u_c = u0 + (u - u0) * (phi_cross - (phi-dphi))/dphi;
            if (acc_r_in < 1/u_c && 1/u_c < acc_r_out) {
                result_flag = 2;  // ray hit accretion disk
            } else {
                phi_cross += M_PI;
            }
        }
    }

    int trace(int step_limit=100'000) {
        int n = 0;
        while (result_flag == 0 && !(v < 0 && u < u_init) && n < step_limit) {
            step(phi_step_size);
            n++;
        }
        return result_flag;
    }
};

double acc_brightness(double r) {
    double x = acc_r_in / r;

    double brightness = pow(7.0, 7) / pow(6.0, 6)
                      * pow(x, 3)
                      * (1.0 - sqrt(x));
    return brightness;
}

void render(const Camera& cam, int w, int h, vector<unsigned char>& img) {
    for (int j = 0; j < h; ++j) {  // rows, top to bottom
        for (int i = 0; i < w; ++i) {  // columns, left to right
            dvec2 st = map_to_camera(i,j,w,h);
            dvec3 dir = normalize(cam.forward + st.x*cam.right + st.y*cam.up);
            Ray ray(cam.pos, dir);

            unsigned char cr, cg, cb;
            int result = ray.trace();
            if (result == 1) {  // ray captured
                cr=0;  cg=0;  cb=0;
            }
            else if (result == 0){  // ray escaped
                // double phi_infty = ray.phi + atan2(ray.u,-ray.v);
                // dvec3 dir_out = cos(phi_infty)*ray.e1 + sin(phi_infty)*ray.e2;
                // double th = acos(dir_out.z);
                // double ph = atan2(dir_out.y, dir_out.x);
                // int cell = (int)floor(th / radians(10.0)) + (int)floor(ph/radians(10.0));
                // cr = (cell % 2 == 0) ? 150 : 80;
                // cg = cr;  cb = cr;
                cr=0; cg=0; cb=0;
                } else if (result == 2) {
                    double r     = 1/ray.u_c;
                    double Omega = sqrt(r_s / (2*r*r*r));            // Keplerian angular velocity
                    double n_z   = cross(ray.e1, ray.e2).z;          // z-part of the ray plane's normal
                    double g = sqrt(1 - 1.5*r_s/r)
                             / ( sqrt(1 - r_s*ray.u_init) * (1 + Omega*ray.b*n_z) );
                    dvec3 color = acc_color * acc_brightness(r) * pow(g, 4);
                    cr = (unsigned char)min(255.0, 255*color.x);
                    cg = (unsigned char)min(255.0, 255*color.y);
                    cb = (unsigned char)min(255.0, 255*color.z);
                }

            int k = (j*w + i)*3;
            img[k] = cr; img[k+1] = cg; img[k+2] = cb; // R,G,B
        }
    }
}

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
uniform sampler2D img;
void main() {
    color = texture(img, vec2(uv.x, 1.0 - uv.y));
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
    w = 800;  h = 600;
    Camera cam(50,0,7);
    vector<unsigned char> img( w * h * 3);
    render(cam, w, h, img);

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
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0,
             GL_RGB, GL_UNSIGNED_BYTE, img.data());   // the actual CPU -> GPU copy

    GLuint prog = glCreateProgram();
    glAttachShader(prog, compile(GL_VERTEX_SHADER, vsSrc));
    glAttachShader(prog, compile(GL_FRAGMENT_SHADER, fsSrc));
    glLinkProgram(prog);

    GLuint vao;
    glGenVertexArrays(1, &vao);   // required by core OpenGL even though we have no vertex data

    while (!glfwWindowShouldClose(win)) {
        glClearColor(0.2, 0.0, 0.3, 1.0);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(prog);
        glBindTexture(GL_TEXTURE_2D, tex);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);   // draw one triangle covering the window

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glfwTerminate();

    // std::ofstream f("out.ppm", std::ios::binary);
    // f << "P6\n" << w << " " << h << "\n255\n";
    // f.write((const char*)img.data(), img.size());
    
    return 0;
}
